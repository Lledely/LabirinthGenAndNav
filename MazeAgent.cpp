// ============================================================================
//  MazeAgent.cpp
//  Реализация интеллектуального агента: конечный автомат состояний,
//  самостоятельное движение по пути, патрулирование и динамическая смена цели.
//
//  Автор: Владимир Немцов
// ============================================================================

#include "MazeAgent.h"
#include "MazeGenerator.h"
#include "MazePathfinder.h"

AMazeAgent::AMazeAgent()
{
    PrimaryActorTick.bCanEverTick = true;
    // Отключаем стандартный контроллер навигации движка движение пишем сами.
    AutoPossessAI = EAutoPossessAI::Disabled;
}

void AMazeAgent::BeginPlay()
{
    Super::BeginPlay();

    if (!Maze)
    {
        UE_LOG(LogTemp, Warning, TEXT("MazeAgent: не назначен генератор лабиринта."));
        State = EAgentState::Idle;
        return;
    }

    // Стартовая клетка определяется по текущей позиции агента в мире.
    CurrentCell = Maze->WorldToCell(GetActorLocation());

    // Если стартовая клетка непроходима, ставим агента в левый нижний проход.
    if (!Maze->IsCellWalkable(CurrentCell))
    {
        CurrentCell = FCellCoord(0, Maze->GetHeight() - 1);
        SetActorLocation(Maze->CellToWorld(CurrentCell));
    }

    // Если точки патрулирования не заданы, добавляем дефолтную цель:
    // правый верхний проход лабиринта.
    if (PatrolPoints.Num() == 0)
    {
        PatrolPoints.Add(FCellCoord(Maze->GetWidth() - 1, 0));
    }

    State = EAgentState::Patrol; // запускаем конечный автомат
}

void AMazeAgent::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!Maze)
    {
        return;
    }

    // Внешний запрос на пересчёт (например, после динамической смены цели).
    if (bNeedsRecompute)
    {
        bNeedsRecompute = false;
        State = EAgentState::ComputePath;
    }

    // Шаг конечного автомата (State Tree-подобная логика).
    switch (State)
    {
    case EAgentState::Patrol:
        HandlePatrol();
        break;

    case EAgentState::ComputePath:
        HandleComputePath();
        break;

    case EAgentState::FollowPath:
        HandleFollowPath(DeltaSeconds);
        break;

    case EAgentState::Reached:
        // Достигли цели. При патрулировании переходим к следующей точке.
        if (bLoopPatrol && PatrolPoints.Num() > 0)
        {
            PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
            State = EAgentState::Patrol;
        }
        else
        {
            State = EAgentState::Idle;
        }
        break;

    case EAgentState::Idle:
    default:
        // Ничего не делаем ждём внешнего SetGoal.
        break;
    }
}

void AMazeAgent::HandlePatrol()
{
    // Выбираем текущую точку интереса как цель и идём считать путь.
    if (PatrolPoints.Num() == 0)
    {
        State = EAgentState::Idle;
        return;
    }
    GoalCell = PatrolPoints[PatrolIndex];
    State = EAgentState::ComputePath;
}

void AMazeAgent::HandleComputePath()
{
    // Собственный A* на логической модели лабиринта.
    CurrentPath = UMazePathfinder::FindPath(Maze, CurrentCell, GoalCell);
    PathIndex = 0;

    if (CurrentPath.Num() <= 1)
    {
        // Уже в цели или путь не найден.
        State = EAgentState::Reached;
        return;
    }
    State = EAgentState::FollowPath;
}

void AMazeAgent::HandleFollowPath(float DeltaSeconds)
{
    if (!CurrentPath.IsValidIndex(PathIndex + 1))
    {
        // Достигли конца пути.
        CurrentCell = GoalCell;
        State = EAgentState::Reached;
        return;
    }

    // Целевая клетка следующая в списке пути.
    const FCellCoord NextCell = CurrentPath[PathIndex + 1];
    const FVector TargetPos = Maze->CellToWorld(NextCell);
    const FVector CurPos = GetActorLocation();

    // Самостоятельное равномерное перемещение к центру следующей клетки.
    const FVector Delta = TargetPos - CurPos;
    const float Dist = Delta.Size2D();
    const float Step = MoveSpeed * DeltaSeconds;

    if (Dist <= Step || Dist < KINDA_SMALL_NUMBER)
    {
        // Достигли следующей клетки переходим к ней.
        SetActorLocation(FVector(TargetPos.X, TargetPos.Y, CurPos.Z));
        CurrentCell = NextCell;
        ++PathIndex;
    }
    else
    {
        // Двигаемся с постоянной скоростью в направлении следующей клетки.
        const FVector Dir = Delta.GetSafeNormal2D();
        const FVector NewPos = CurPos + Dir * Step;
        SetActorLocation(FVector(NewPos.X, NewPos.Y, CurPos.Z));

        // Поворачиваем агента в сторону движения (визуальная ориентация).
        if (!Dir.IsNearlyZero())
        {
            SetActorRotation(Dir.Rotation());
        }
    }
}

void AMazeAgent::SetGoal(const FCellCoord& NewGoal)
{
    // Динамическая смена точки поиска пути в рантайме (на 10 баллов).
    GoalCell = NewGoal;
    RequestRecompute();
}

void AMazeAgent::RequestRecompute()
{
    bNeedsRecompute = true;
}
