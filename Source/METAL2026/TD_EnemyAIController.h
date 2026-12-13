#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "TD_EnemyAIController.generated.h"

class UStateTree;
class UStateTreeAIComponent;

/** Runs the enemy StateTree (ST_TD_Enemy) on the enemy it possesses. */
UCLASS()
class METAL2026_API ATD_EnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ATD_EnemyAIController();

protected:
	/** Starts the tree here rather than on BeginPlay, so the enemy is always there when it starts. */
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStateTreeAIComponent> StateTreeAI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|AI")
	TSoftObjectPtr<UStateTree> StateTree;
};
