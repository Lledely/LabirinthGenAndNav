// ============================================================================
//  MazeGenerator.h
//  Actor процедурной генерации лабиринта по алгоритму бинарного дерева
//  (Binary Tree Algorithm) и спавн стен/пола в мире Unreal Engine.
//
//  - Логика генерации полностью на C++ (без NavMesh и встроенной навигации).
//  - Лабиринт пересоздаётся при каждом запуске уровня (BeginPlay).
//  - Предоставляет доступ к логической модели (FMazeGrid) для поиска пути.
//
//  Автор: Владимир Немцов
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MazeTypes.h"
#include "MazeGenerator.generated.h"

UCLASS()
class AMazeGenerator : public AActor
{
    GENERATED_BODY()

public:
    AMazeGenerator();

    // --- Параметры лабиринта (настраиваются в редакторе/Blueprint) ---

    // Ширина сетки. Рекомендуется нечётное значение (например, 21).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Params")
    int32 Width = 21;

    // Высота сетки. Рекомендуется нечётное значение (например, 21).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Params")
    int32 Height = 21;

    // Размер одной ячейки в мировых единицах (см). 200 = 2 метра.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Params")
    float CellSize = 200.f;

    // Зерно генератора. 0 = случайное при каждом запуске.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Params")
    int32 Seed = 0;

    // Меш для стен (куб). Назначается в Blueprint.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Visual")
    TObjectPtr<UStaticMesh> WallMesh = nullptr;

    // Меш для пола (плоскость/куб). Назначается в Blueprint.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze|Visual")
    TObjectPtr<UStaticMesh> FloorMesh = nullptr;

    // --- API для других систем (агент, поиск пути) ---

    // Преобразование координаты ячейки в мировую позицию (центр ячейки).
    UFUNCTION(BlueprintCallable, Category = "Maze")
    FVector CellToWorld(const FCellCoord& Cell) const;

    // Преобразование мировой позиции в координату ближайшей ячейки.
    UFUNCTION(BlueprintCallable, Category = "Maze")
    FCellCoord WorldToCell(const FVector& WorldPos) const;

    // Проходима ли ячейка (используется агентом и поиском пути).
    UFUNCTION(BlueprintCallable, Category = "Maze")
    bool IsCellWalkable(const FCellCoord& Cell) const;

    int32 GetWidth() const { return Grid.GetWidth(); }
    int32 GetHeight() const { return Grid.GetHeight(); }

    // Доступ к логической модели (для UMazePathfinder).
    const FMazeGrid& GetGrid() const { return Grid; }

    // Полная перегенерация лабиринта (логика + визуализация).
    UFUNCTION(BlueprintCallable, Category = "Maze")
    void RebuildMaze();

protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    // Генерация логической модели по алгоритму Binary Tree.
    void GenerateLogical(int32 EffectiveSeed);

    // Спавн визуальных мешей по логической модели.
    void SpawnVisuals();

    // Очистка ранее заспавненных компонентов.
    void ClearVisuals();

    FMazeGrid Grid;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> SpawnedMeshes;
};
