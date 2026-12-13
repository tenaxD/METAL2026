#include "TD_EnemyAIController.h"

#include "Components/StateTreeAIComponent.h"
#include "StateTree.h"

ATD_EnemyAIController::ATD_EnemyAIController()
{
	StateTreeAI = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeAI"));
	StateTreeAI->SetStartLogicAutomatically(false);

	// Lets AAIController stop the tree when it unpossesses the enemy.
	BrainComponent = StateTreeAI;

	StateTree = TSoftObjectPtr<UStateTree>(FSoftObjectPath(TEXT("/Game/TowerDefense/AI/ST_TD_Enemy.ST_TD_Enemy")));
}

void ATD_EnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	UStateTree* Tree = StateTree.LoadSynchronous();
	if (!Tree)
	{
		UE_LOG(LogTemp, Error, TEXT("%s: StateTree %s not found, the enemy will stand still."), *GetName(), *StateTree.ToString());
		return;
	}

	StateTreeAI->SetStateTree(Tree);
	StateTreeAI->StartLogic();
}
