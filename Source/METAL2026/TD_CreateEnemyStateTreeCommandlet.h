#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "TD_CreateEnemyStateTreeCommandlet.generated.h"

/**
 * Creates /Game/TowerDefense/AI/ST_TD_Enemy, the StateTree run by ATD_EnemyAIController:
 *
 *   Root
 *   +- FollowPath  (TD Follow Path)    succeeded -> AttackCore, failed -> WalkToCore
 *   +- WalkToCore  (TD Move To Core)   succeeded -> AttackCore
 *   +- AttackCore  (TD Attack Core)
 *
 * Never overwrites the asset: delete it first to regenerate it. With the editor closed, run:
 *   UnrealEditor-Cmd.exe METAL2026.uproject -run=TD_CreateEnemyStateTree
 */
UCLASS()
class METAL2026_API UTD_CreateEnemyStateTreeCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UTD_CreateEnemyStateTreeCommandlet();

	virtual int32 Main(const FString& Params) override;
};
