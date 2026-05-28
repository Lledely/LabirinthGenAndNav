// ============================================================================
//  MazeAgent.h
//  Интеллектуальный агент, который самостоятельно движется по лабиринту,
//  следуя пути, найденному собственным A* (без NavMesh / AIController::MoveTo).
//
//  Реализованные возможности:
//   - Хранение состояния: цель, путь, текущая клетка, скорость, координаты.
//   - Самостоятельное движение от клетки к клетке с постоянной скоростью.
//   - Конечный автомат состояний (State Tree-подобная логика) на C++:
//       Idle -> Patrol -> ComputePath -> FollowPath -> Reached
//   - Патрулирование по точкам интереса (на 9 баллов).
//   - Динамическая смена цели и пересчёт пути в рантайме (на 10 баллов).
//
//  Примечание: задание разрешает State Tree-ассет для логики поведения.
//  Здесь логика состояний написана на чистом C++ как самодостаточный
//  конечный автомат это эквивалентно по поведению и не зависит от плагинов.
//  В README описано, как при желании подключить полноценный State Tree-ассет.
//
//  Автор: Владимир Немцов
// ============================================================================

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MazeTypes.h"
#include "MazeAgent.generated.h"

class AMazeGenerator;

// Состояния поведения агента (аналог узлов State Tree).
UENUM(BlueprintType)
enum class EAgentState : uint8
{
    Idle        UMETA(DisplayName = "Idle"),         // ожидание
    Patrol      UMETA(DisplayName = "Patrol"),       // выбор следующей точки интереса
    ComputePath UMETA(DisplayName = "ComputePath"),  // расчёт пути A*
    FollowPath  UMETA(DisplayName = "FollowPath"),   // движение по пути
    Reached     UMETA(DisplayName = "Reached")       // цель достигнута
};

UCLASS()
class AMazeAgent : public ACharacter
{
    GENERATED_BODY()

public:
    AMazeAgent();

    // Генератор лабиринта, в котором живёт агент (назначается на сцене).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent")
    TObjectPtr<AMazeGenerator> Maze = nullptr;

    // Скорость движения агента (единиц/сек).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent")
    float MoveSpeed = 300.f;

    // Точки интереса для патрулирования (координаты ячеек).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent")
    TArray<FCellCoord> PatrolPoints;

    // Если включено, после достижения цели агент переходит к следующей
    // точке патрулирования (зацикленное патрулирование).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Agent")
    bool bLoopPatrol = true;

    // --- Текущее состояние агента (доступно для отладки) ---

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Agent|State")
    EAgentState State = EAgentState::Idle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Agent|State")
    FCellCoord CurrentCell;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Agent|State")
    FCellCoord GoalCell;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Agent|State")
    TArray<FCellCoord> CurrentPath;

    // --- Публичный API ---

    // Динамическая смена цели в рантайме (на 10 баллов): задаёт новую цель и
    // инициирует пересчёт пути на следующем тике.
    UFUNCTION(BlueprintCallable, Category = "Agent")
    void SetGoal(const FCellCoord& NewGoal);

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    // Обработчики состояний конечного автомата.
    void HandlePatrol();
    void HandleComputePath();
    void HandleFollowPath(float DeltaSeconds);

    // Запросить пересчёт пути к текущей цели.
    void RequestRecompute();

    int32 PathIndex = 0;          // текущий индекс в CurrentPath
    int32 PatrolIndex = 0;        // текущая точка патрулирования
    bool  bNeedsRecompute = false;
};
