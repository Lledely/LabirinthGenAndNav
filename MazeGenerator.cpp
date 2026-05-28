// ============================================================================
//  MazeGenerator.cpp
//  Реализация генерации лабиринта алгоритмом бинарного дерева (Binary Tree)
//  и спавна визуальных мешей в Unreal Engine.
//
//  Алгоритм Binary Tree:
//   1. Ячейки на чётных координатах (0,2,4,...) это проходы (Floor).
//   2. Для каждой такой ячейки случайно прорубаем стену на СЕВЕР или ВОСТОК.
//   3. Если доступно только одно направление (верхняя строка / правый столбец),
//      выбираем единственное возможное.
//   Результат: связный совершенный (ацикличный) лабиринт.
//
//  Автор: Владимир Немцов
// ============================================================================

#include "MazeGenerator.h"
#include "Components/StaticMeshComponent.h"

AMazeGenerator::AMazeGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AMazeGenerator::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    // Предпросмотр в редакторе: используем фиксированный seed для стабильности.
    // Полная генерация со случайным seed произойдёт в BeginPlay.
}

void AMazeGenerator::BeginPlay()
{
    Super::BeginPlay();
    RebuildMaze(); // лабиринт пересоздаётся при каждом запуске уровня
}

void AMazeGenerator::RebuildMaze()
{
    // Делаем размеры нечётными это требование корректной работы алгоритма.
    if (Width % 2 == 0)  { Width += 1; }
    if (Height % 2 == 0) { Height += 1; }

    const int32 EffectiveSeed = (Seed != 0) ? Seed : FMath::Rand();

    GenerateLogical(EffectiveSeed);
    ClearVisuals();
    SpawnVisuals();
}

void AMazeGenerator::GenerateLogical(int32 EffectiveSeed)
{
    Grid.Init(Width, Height);

    FRandomStream Rng(EffectiveSeed);

    const int32 W = Grid.GetWidth();
    const int32 H = Grid.GetHeight();

    // Шаг 1: помечаем ячейки-проходы (чётные координаты) как Floor.
    for (int32 Y = 0; Y < H; Y += 2)
    {
        for (int32 X = 0; X < W; X += 2)
        {
            Grid.SetCell(X, Y, ECellType::Floor);
        }
    }

    // Шаг 2: для каждой ячейки-прохода прорубаем стену на СЕВЕР или ВОСТОК.
    for (int32 Y = 0; Y < H; Y += 2)
    {
        for (int32 X = 0; X < W; X += 2)
        {
            const bool bCanNorth = (Y - 2 >= 0);
            const bool bCanEast  = (X + 2 < W);

            if (!bCanNorth && !bCanEast)
            {
                continue; // северо-восточный угол соединять не с кем
            }

            bool bCarveNorth;
            if (bCanNorth && bCanEast)
            {
                bCarveNorth = (Rng.RandRange(0, 1) == 0);
            }
            else
            {
                bCarveNorth = bCanNorth;
            }

            if (bCarveNorth)
            {
                Grid.SetCell(X, Y - 1, ECellType::Floor); // убрать стену севернее
            }
            else
            {
                Grid.SetCell(X + 1, Y, ECellType::Floor); // убрать стену восточнее
            }
        }
    }
}

void AMazeGenerator::SpawnVisuals()
{
    const int32 W = Grid.GetWidth();
    const int32 H = Grid.GetHeight();

    for (int32 Y = 0; Y < H; ++Y)
    {
        for (int32 X = 0; X < W; ++X)
        {
            const ECellType Type = Grid.GetCell(X, Y);

            // Пол под каждой ячейкой.
            if (FloorMesh)
            {
                UStaticMeshComponent* FloorComp = NewObject<UStaticMeshComponent>(this);
                FloorComp->SetStaticMesh(FloorMesh);
                FloorComp->SetupAttachment(RootComponent);
                FloorComp->RegisterComponent();
                FVector Pos = CellToWorld(FCellCoord(X, Y));
                Pos.Z -= CellSize * 0.5f;
                FloorComp->SetWorldLocation(Pos);
                SpawnedMeshes.Add(FloorComp);
            }

            // Стена там, где ячейка типа Wall.
            if (Type == ECellType::Wall && WallMesh)
            {
                UStaticMeshComponent* WallComp = NewObject<UStaticMeshComponent>(this);
                WallComp->SetStaticMesh(WallMesh);
                WallComp->SetupAttachment(RootComponent);
                WallComp->RegisterComponent();
                WallComp->SetWorldLocation(CellToWorld(FCellCoord(X, Y)));
                SpawnedMeshes.Add(WallComp);
            }
        }
    }
}

void AMazeGenerator::ClearVisuals()
{
    for (UStaticMeshComponent* Comp : SpawnedMeshes)
    {
        if (Comp)
        {
            Comp->DestroyComponent();
        }
    }
    SpawnedMeshes.Empty();
}

FVector AMazeGenerator::CellToWorld(const FCellCoord& Cell) const
{
    const FVector Origin = GetActorLocation();
    return Origin + FVector(Cell.X * CellSize, Cell.Y * CellSize, 0.f);
}

FCellCoord AMazeGenerator::WorldToCell(const FVector& WorldPos) const
{
    const FVector Local = WorldPos - GetActorLocation();
    const int32 X = FMath::RoundToInt(Local.X / CellSize);
    const int32 Y = FMath::RoundToInt(Local.Y / CellSize);
    return FCellCoord(X, Y);
}

bool AMazeGenerator::IsCellWalkable(const FCellCoord& Cell) const
{
    return Grid.IsWalkable(Cell.X, Cell.Y);
}
