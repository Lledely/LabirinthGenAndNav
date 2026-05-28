// ============================================================================
//  MazeTypes.h
//  Базовые типы и логическая модель сетки лабиринта для Unreal Engine.
//
//  Используется генератором (UMazeGenerator) и алгоритмом поиска пути
//  (UMazePathfinder). Логическая модель полностью отделена от визуализации:
//  это двумерная сетка ячеек, каждая хранит координаты и тип (стена/проход).
//
//  Автор: Владимир Немцов
//  Вариант генерации: Binary Tree Algorithm
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "MazeTypes.generated.h"

// ----------------------------------------------------------------------------
//  Тип ячейки логической сетки.
// ----------------------------------------------------------------------------
UENUM(BlueprintType)
enum class ECellType : uint8
{
    Wall  UMETA(DisplayName = "Wall"),   // Стена (непроходимо)
    Floor UMETA(DisplayName = "Floor")   // Проход (проходимо)
};

// ----------------------------------------------------------------------------
//  Координата ячейки в сетке (целочисленная).
//  Доступна в Blueprints для отладки и настройки старта/цели на сцене.
// ----------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct FCellCoord
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze")
    int32 X = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze")
    int32 Y = 0;

    FCellCoord() = default;
    FCellCoord(int32 InX, int32 InY) : X(InX), Y(InY) {}

    bool operator==(const FCellCoord& Other) const
    {
        return X == Other.X && Y == Other.Y;
    }
};

FORCEINLINE uint32 GetTypeHash(const FCellCoord& Coord)
{
    return HashCombine(GetTypeHash(Coord.X), GetTypeHash(Coord.Y));
}

// ----------------------------------------------------------------------------
//  Логическая модель лабиринта: двумерная сетка ячеек.
//  Это НЕ UObject это лёгкая структура данных, хранимая внутри генератора.
//  Хранит тип каждой ячейки и флаг посещения (для алгоритма генерации).
// ----------------------------------------------------------------------------
struct FMazeGrid
{
    FMazeGrid() = default;

    FMazeGrid(int32 InWidth, int32 InHeight)
    {
        Init(InWidth, InHeight);
    }

    void Init(int32 InWidth, int32 InHeight)
    {
        Width = FMath::Max(InWidth, 1);
        Height = FMath::Max(InHeight, 1);
        Cells.Init(ECellType::Wall, Width * Height);   // по умолчанию всё стены
        Visited.Init(false, Width * Height);
    }

    int32 GetWidth() const { return Width; }
    int32 GetHeight() const { return Height; }

    bool InBounds(int32 X, int32 Y) const
    {
        return X >= 0 && X < Width && Y >= 0 && Y < Height;
    }

    ECellType GetCell(int32 X, int32 Y) const
    {
        return Cells[Index(X, Y)];
    }

    void SetCell(int32 X, int32 Y, ECellType Type)
    {
        Cells[Index(X, Y)] = Type;
    }

    bool IsWalkable(int32 X, int32 Y) const
    {
        return InBounds(X, Y) && Cells[Index(X, Y)] == ECellType::Floor;
    }

    void SetVisited(int32 X, int32 Y, bool bValue) { Visited[Index(X, Y)] = bValue; }
    bool IsVisited(int32 X, int32 Y) const { return Visited[Index(X, Y)]; }

private:
    int32 Index(int32 X, int32 Y) const { return Y * Width + X; }

    int32 Width = 0;
    int32 Height = 0;
    TArray<ECellType> Cells;
    TArray<bool> Visited;
};
