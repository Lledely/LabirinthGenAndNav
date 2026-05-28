// ============================================================================
//  MazePathfinder.h
//  Собственная реализация поиска кратчайшего пути алгоритмом A* (A-star)
//  на логической модели лабиринта. НЕ использует встроенную навигацию
//  Unreal Engine.
//
//  A* на невзвешенной сетке (4-связность, единичная стоимость шага) с
//  допустимой эвристикой Манхэттена гарантирует кратчайший путь по числу
//  клеток, при этом исследует меньше вершин, чем BFS (направленный поиск).
//
//  Автор: Владимир Немцов
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MazeTypes.h"
#include "MazePathfinder.generated.h"

class AMazeGenerator;

UCLASS()
class UMazePathfinder : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // Поиск кратчайшего пути по сетке генератора алгоритмом A*.
    // Возвращает массив ячеек от Start до Goal (включительно).
    // Пустой массив означает, что путь не найден.
    UFUNCTION(BlueprintCallable, Category = "Maze|Pathfinding")
    static TArray<FCellCoord> FindPath(const AMazeGenerator* Maze,
                                       const FCellCoord& Start,
                                       const FCellCoord& Goal);

    // Перегрузка для прямой работы с логической моделью (без UE-обёртки).
    static TArray<FCellCoord> FindPathOnGrid(const FMazeGrid& Grid,
                                             const FCellCoord& Start,
                                             const FCellCoord& Goal);
};
