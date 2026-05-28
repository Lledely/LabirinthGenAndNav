// ============================================================================
//  MazeDemoDirector.cpp
//  Реализация режиссёра демонстрации.
//
//  Автор: Владимир Немцов
// ============================================================================

#include "MazeDemoDirector.h"
#include "MazeGenerator.h"
#include "MazeAgent.h"

AMazeDemoDirector::AMazeDemoDirector()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AMazeDemoDirector::BeginPlay()
{
    Super::BeginPlay();

    // Если агенту не задана ссылка на лабиринт, проставим её.
    if (Agent && Maze && !Agent->Maze)
    {
        Agent->Maze = Maze;
    }
}

void AMazeDemoDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!bEnableDynamicRetarget || !Agent || !Maze)
    {
        return;
    }

    TimeSinceRetarget += DeltaSeconds;
    if (TimeSinceRetarget >= RetargetInterval)
    {
        TimeSinceRetarget = 0.f;

        // Динамическая смена цели: выбираем случайный проход и приказываем
        // агенту пересчитать путь к нему в рантайме.
        const FCellCoord NewGoal = PickRandomWalkableCell();
        Agent->SetGoal(NewGoal);

        UE_LOG(LogTemp, Log, TEXT("MazeDemoDirector: новая цель агента (%d, %d)"),
               NewGoal.X, NewGoal.Y);
    }
}

FCellCoord AMazeDemoDirector::PickRandomWalkableCell() const
{
    const int32 W = Maze->GetWidth();
    const int32 H = Maze->GetHeight();

    // Перебираем случайные проходные ячейки (чётные координаты).
    for (int32 Attempt = 0; Attempt < 64; ++Attempt)
    {
        const int32 X = FMath::RandRange(0, (W - 1) / 2) * 2;
        const int32 Y = FMath::RandRange(0, (H - 1) / 2) * 2;
        const FCellCoord C(X, Y);
        if (Maze->IsCellWalkable(C))
        {
            return C;
        }
    }
    return FCellCoord(0, 0); // запасной вариант
}
