// ============================================================================
//  MazeDemoDirector.h
//  Режиссёр демонстрации: связывает генератор лабиринта и агента, а также
//  периодически меняет цель агента в рантайме это наглядно показывает
//  динамическую смену точки поиска пути (на 10 баллов).
//
//  Разместите один такой актор на уровне и назначьте ссылки в деталях.
//
//  Автор: Владимир Немцов
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MazeTypes.h"
#include "MazeDemoDirector.generated.h"

class AMazeGenerator;
class AMazeAgent;

UCLASS()
class AMazeDemoDirector : public AActor
{
    GENERATED_BODY()

public:
    AMazeDemoDirector();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo")
    TObjectPtr<AMazeGenerator> Maze = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo")
    TObjectPtr<AMazeAgent> Agent = nullptr;

    // Каждые N секунд цель агента меняется на случайный проход
    // демонстрация динамического пересчёта пути в рантайме.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo")
    float RetargetInterval = 6.f;

    // Если выключено, цель меняться не будет (агент просто идёт к одной цели).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo")
    bool bEnableDynamicRetarget = true;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    // Выбрать случайную проходимую клетку лабиринта.
    FCellCoord PickRandomWalkableCell() const;

    float TimeSinceRetarget = 0.f;
};
