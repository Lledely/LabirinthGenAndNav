// ============================================================================
//  MazePathfinder.cpp
//  Собственная реализация алгоритма A* (A-star) для поиска кратчайшего пути
//  на логической модели лабиринта.
//
//  Алгоритм A*:
//   - g(n)  фактическая стоимость пути от старта до клетки n (число шагов).
//   - h(n)  эвристическая оценка оставшегося пути до цели. Используем
//           манхэттенское расстояние |dx| + |dy| оно допустимо (не
//           переоценивает) на 4-связной сетке с единичными шагами, поэтому
//           A* гарантирует кратчайший путь.
//   - f(n) = g(n) + h(n)  приоритет в очереди (меньше = раньше).
//
//  Открытый список реализован как двоичная мин-куча (TArray + ручные
//  операции просеивания), без сторонних библиотек и без навигации движка.
//
//  Автор: Владимир Немцов
// ============================================================================

#include "MazePathfinder.h"
#include "MazeGenerator.h"
#include "Algo/Reverse.h"

namespace
{
    // Узел открытого списка: индекс клетки и её приоритет f.
    struct FAStarNode
    {
        int32 CellIndex = -1;
        int32 F = 0;
    };

    // Манхэттенская эвристика для 4-связной сетки.
    FORCEINLINE int32 Heuristic(int32 X0, int32 Y0, int32 X1, int32 Y1)
    {
        return FMath::Abs(X0 - X1) + FMath::Abs(Y0 - Y1);
    }

    // --- Операции двоичной мин-кучи по полю F ---

    void HeapPush(TArray<FAStarNode>& Heap, const FAStarNode& Node)
    {
        Heap.Add(Node);
        int32 i = Heap.Num() - 1;
        while (i > 0)
        {
            const int32 Parent = (i - 1) / 2;
            if (Heap[Parent].F <= Heap[i].F)
            {
                break;
            }
            Heap.Swap(Parent, i);
            i = Parent;
        }
    }

    FAStarNode HeapPop(TArray<FAStarNode>& Heap)
    {
        const FAStarNode Top = Heap[0];
        const int32 Last = Heap.Num() - 1;
        Heap[0] = Heap[Last];
        Heap.RemoveAt(Last, 1, false); // не сжимать память (быстрее)

        int32 i = 0;
        const int32 N = Heap.Num();
        while (true)
        {
            const int32 L = 2 * i + 1;
            const int32 R = 2 * i + 2;
            int32 Smallest = i;
            if (L < N && Heap[L].F < Heap[Smallest].F) { Smallest = L; }
            if (R < N && Heap[R].F < Heap[Smallest].F) { Smallest = R; }
            if (Smallest == i) { break; }
            Heap.Swap(i, Smallest);
            i = Smallest;
        }
        return Top;
    }
}

TArray<FCellCoord> UMazePathfinder::FindPath(const AMazeGenerator* Maze,
                                             const FCellCoord& Start,
                                             const FCellCoord& Goal)
{
    if (!Maze)
    {
        return TArray<FCellCoord>();
    }
    return FindPathOnGrid(Maze->GetGrid(), Start, Goal);
}

TArray<FCellCoord> UMazePathfinder::FindPathOnGrid(const FMazeGrid& Grid,
                                                   const FCellCoord& Start,
                                                   const FCellCoord& Goal)
{
    TArray<FCellCoord> Path;

    if (!Grid.IsWalkable(Start.X, Start.Y) || !Grid.IsWalkable(Goal.X, Goal.Y))
    {
        return Path; // старт или цель непроходимы
    }

    const int32 W = Grid.GetWidth();
    const int32 H = Grid.GetHeight();
    const int32 Total = W * H;

    auto Idx = [W](int32 X, int32 Y) { return Y * W + X; };

    const int32 StartIdx = Idx(Start.X, Start.Y);
    const int32 GoalIdx  = Idx(Goal.X, Goal.Y);

    // g(n)  лучшая известная стоимость от старта; MAX = ещё не достигнут.
    TArray<int32> GScore;
    GScore.Init(MAX_int32, Total);

    TArray<int32> CameFrom;
    CameFrom.Init(-1, Total);

    // Флаг окончательной обработки клетки (вынута из кучи с минимальным f).
    TArray<bool> Closed;
    Closed.Init(false, Total);

    GScore[StartIdx] = 0;

    TArray<FAStarNode> Open;
    Open.Reserve(Total);
    HeapPush(Open, FAStarNode{ StartIdx, Heuristic(Start.X, Start.Y, Goal.X, Goal.Y) });

    const int32 DX[4] = { 0, 0, -1, 1 };
    const int32 DY[4] = { -1, 1, 0, 0 };

    bool bFound = false;
    while (Open.Num() > 0)
    {
        const FAStarNode Current = HeapPop(Open);
        const int32 CurIdx = Current.CellIndex;

        if (Closed[CurIdx])
        {
            continue; // устаревшая запись в куче пропускаем
        }
        Closed[CurIdx] = true;

        if (CurIdx == GoalIdx)
        {
            bFound = true;
            break;
        }

        const int32 CX = CurIdx % W;
        const int32 CY = CurIdx / W;

        for (int32 D = 0; D < 4; ++D)
        {
            const int32 NX = CX + DX[D];
            const int32 NY = CY + DY[D];
            if (!Grid.IsWalkable(NX, NY))
            {
                continue;
            }

            const int32 NIdx = Idx(NX, NY);
            if (Closed[NIdx])
            {
                continue;
            }

            const int32 TentativeG = GScore[CurIdx] + 1; // стоимость шага = 1
            if (TentativeG < GScore[NIdx])
            {
                GScore[NIdx]  = TentativeG;
                CameFrom[NIdx] = CurIdx;
                const int32 F = TentativeG + Heuristic(NX, NY, Goal.X, Goal.Y);
                HeapPush(Open, FAStarNode{ NIdx, F });
            }
        }
    }

    if (!bFound)
    {
        return Path; // путь не существует
    }

    // Восстановление пути от цели к старту и разворот.
    int32 CurIdx = GoalIdx;
    while (CurIdx != -1)
    {
        Path.Add(FCellCoord(CurIdx % W, CurIdx / W));
        CurIdx = CameFrom[CurIdx];
    }
    Algo::Reverse(Path);
    return Path;
}
