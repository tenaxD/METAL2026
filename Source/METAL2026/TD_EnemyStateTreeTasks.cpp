#include "TD_EnemyStateTreeTasks.h"

#include "AIController.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "StateTreeExecutionContext.h"
#include "TD_Core.h"
#include "TD_EnemyBase.h"
#include "TD_EnemyPath.h"
#include "TD_PathFollowerComponent.h"

namespace
{
	ATD_EnemyBase* GetEnemy(const FStateTreeExecutionContext& Context)
	{
		// The tree runs on the AI controller, so the owner is the controller, not the enemy.
		const AController* Controller = Cast<AController>(Context.GetOwner());
		return Controller ? Cast<ATD_EnemyBase>(Controller->GetPawn()) : nullptr;
	}
}

EStateTreeRunStatus FTD_FollowPathTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	ATD_EnemyBase* Enemy = GetEnemy(Context);
	if (!Enemy || !IsValid(Enemy->GetPath()))
	{
		return EStateTreeRunStatus::Failed;
	}

	Enemy->GetPathFollower()->StartFollowing(Enemy->GetPath(), Enemy->GetLaneOffset());
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FTD_FollowPathTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const ATD_EnemyBase* Enemy = GetEnemy(Context);
	if (!Enemy)
	{
		return EStateTreeRunStatus::Failed;
	}

	return Enemy->GetPathFollower()->HasReachedPathEnd() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

void FTD_FollowPathTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (ATD_EnemyBase* Enemy = GetEnemy(Context))
	{
		Enemy->GetPathFollower()->StopFollowing();
	}
}

EStateTreeRunStatus FTD_MoveToCoreTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	ATD_EnemyBase* Enemy = GetEnemy(Context);
	if (!Enemy || !Enemy->GetTargetCore())
	{
		return EStateTreeRunStatus::Failed;
	}

	// Request a route on the first tick.
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.TimeSinceRepath = InstanceData.RepathInterval;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FTD_MoveToCoreTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	ATD_EnemyBase* Enemy = GetEnemy(Context);
	const ATD_Core* Core = Enemy ? Enemy->GetTargetCore() : nullptr;
	if (!Core)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (FVector::Dist(Enemy->GetActorLocation(), Core->GetActorLocation()) <= Enemy->GetCoreReachDistance())
	{
		return EStateTreeRunStatus::Succeeded;
	}

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.TimeSinceRepath += DeltaTime;
	if (InstanceData.TimeSinceRepath >= InstanceData.RepathInterval)
	{
		InstanceData.TimeSinceRepath = 0.f;
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(Enemy->GetController(), Core->GetActorLocation());
	}

	return EStateTreeRunStatus::Running;
}

void FTD_MoveToCoreTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (const ATD_EnemyBase* Enemy = GetEnemy(Context))
	{
		if (AController* Controller = Enemy->GetController())
		{
			Controller->StopMovement();
		}
	}
}

FTD_AttackCoreTask::FTD_AttackCoreTask()
{
	bShouldCallTick = false;
}

EStateTreeRunStatus FTD_AttackCoreTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	ATD_EnemyBase* Enemy = GetEnemy(Context);
	if (!Enemy)
	{
		return EStateTreeRunStatus::Failed;
	}

	// This destroys the enemy, so nothing may touch it afterwards.
	Enemy->HandleReachedCore();
	return EStateTreeRunStatus::Succeeded;
}
