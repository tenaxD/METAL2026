#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "TD_EnemyStateTreeTasks.generated.h"

/**
 * StateTree tasks for ATD_EnemyBase. They run on ATD_EnemyAIController's StateTree
 * and act on the pawn it controls.
 */

/** StateTree needs every task to have instance data, even when it keeps none. */
USTRUCT()
struct METAL2026_API FTD_EmptyTaskInstanceData
{
	GENERATED_BODY()
};

/** Walks the enemy's path. Succeeds at the end of the path, fails at once if the enemy has no path. */
USTRUCT(meta = (DisplayName = "TD Follow Path", Category = "TD"))
struct METAL2026_API FTD_FollowPathTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTD_EmptyTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct METAL2026_API FTD_MoveToCoreTaskInstanceData
{
	GENERATED_BODY()

	/** How often a new route to the core is requested, in seconds. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.05"))
	float RepathInterval = 0.5f;

	float TimeSinceRepath = 0.f;
};

/** Walks straight to the core on the navmesh. For enemies without a path. Succeeds when the core is in reach. */
USTRUCT(meta = (DisplayName = "TD Move To Core", Category = "TD"))
struct METAL2026_API FTD_MoveToCoreTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTD_MoveToCoreTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

/** Damages the core and removes the enemy. */
USTRUCT(meta = (DisplayName = "TD Attack Core", Category = "TD"))
struct METAL2026_API FTD_AttackCoreTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FTD_EmptyTaskInstanceData;

	FTD_AttackCoreTask();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
