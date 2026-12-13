#include "TD_EnemyBase.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "TD_Core.h"
#include "TD_EnemyAIController.h"
#include "TD_LevelManager.h"
#include "TD_PathFollowerComponent.h"
#include "UObject/ConstructorHelpers.h"

ATD_EnemyBase::ATD_EnemyBase()
{
	// The StateTree on the AI controller decides what the enemy does, so the enemy itself never ticks.
	PrimaryActorTick.bCanEverTick = false;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = ATD_EnemyAIController::StaticClass();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Enemies pass through each other physically: PathFollower keeps them apart instead,
	// which is what stops them jittering when they bunch up.
	GetCapsuleComponent()->SetCollisionObjectType(ECC_TD_Enemy);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_TD_Enemy, ECR_Ignore);

	// Block visibility traces so the player's hitscan weapon can hit us.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Face the walking direction.
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(GetCapsuleComponent());
	VisualMesh->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
	VisualMesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.75f));
	VisualMesh->SetStaticMesh(CylinderMesh.Object);

	// The capsule is the body. The mesh only needs to be hittable by the hitscan weapon.
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	VisualMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	VisualMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	PathFollower = CreateDefaultSubobject<UTD_PathFollowerComponent>(TEXT("PathFollower"));

	TD::LoadDefaultElementMaterials(ElementMaterials);
}

void ATD_EnemyBase::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	SetupElementVisual();
}

void ATD_EnemyBase::SetPath(ATD_EnemyPath* NewPath, float NewLaneOffset)
{
	Path = NewPath;
	LaneOffset = NewLaneOffset;
}

ATD_Core* ATD_EnemyBase::GetTargetCore()
{
	// The StateTree starts on possession, which comes before BeginPlay, so look it up on demand.
	if (!IsValid(TargetCore))
	{
		TargetCore = Cast<ATD_Core>(UGameplayStatics::GetActorOfClass(this, ATD_Core::StaticClass()));
	}

	return TargetCore;
}

void ATD_EnemyBase::HandleReachedCore()
{
	if (bIsDead)
	{
		return;
	}

	if (ATD_Core* Core = GetTargetCore())
	{
		Core->TakeCoreDamage(AttackDamage);
	}

	bIsDead = true;

	// Count it like a kill (with no bounty) so the wave can finish.
	if (ATD_LevelManager* LevelManager = ATD_LevelManager::Get(this))
	{
		LevelManager->OnEnemyDefeated(0);
	}

	Destroy();
}

void ATD_EnemyBase::TakeElementalDamage(float DamageAmount, ETD_Element DamageElement)
{
	if (bIsDead)
	{
		return;
	}

	const float Multiplier = TD::GetElementMultiplier(DamageElement, ElementType);
	if (Multiplier <= 0.f)
	{
		const FString ElementName = UEnum::GetDisplayValueAsText(ElementType).ToString();
		UKismetSystemLibrary::PrintString(this, FString::Printf(TEXT("%s Enemy IMMUNE to %s!"), *ElementName, *ElementName));
		return;
	}

	ApplyCalculatedDamage(DamageAmount * Multiplier);
}

void ATD_EnemyBase::ApplyCalculatedDamage(float DamageAmount)
{
	if (bIsDead)
	{
		return;
	}

	CurrentHealth -= DamageAmount;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow,
			FString::Printf(TEXT("Obrazenia zadane: %.1f"), DamageAmount));
	}
	if (CurrentHealth > 0.f)
	{
		return;
	}

	bIsDead = true;

	if (ATD_LevelManager* LevelManager = ATD_LevelManager::Get(this))
	{
		LevelManager->OnEnemyDefeated(CoinReward);
	}

	Destroy();
}

void ATD_EnemyBase::SetElementType(ETD_Element NewElement)
{
	ElementType = NewElement;

	if (HasActorBegunPlay())
	{
		SetupElementVisual();
	}
}

void ATD_EnemyBase::SetupElementVisual_Implementation()
{
	if (const TObjectPtr<UMaterialInterface>* Material = ElementMaterials.Find(ElementType))
	{
		VisualMesh->SetMaterial(0, *Material);
	}
}
