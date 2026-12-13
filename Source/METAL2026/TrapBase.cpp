#include "TrapBase.h"

#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TD_EnemyBase.h"
#include "TD_EnemyPath.h"
#include "TD_Types.h"

ATrapBase::ATrapBase()
{
	// Traps react to overlaps. Subclasses that need per-frame logic can turn ticking on.
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TriggerArea = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerArea"));
	TriggerArea->SetupAttachment(Root);
	TriggerArea->SetBoxExtent(FVector(100.f, 100.f, 50.f));
	TriggerArea->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	// Only enemies matter: ignore everything else so the trap doesn't block or catch projectiles.
	TriggerArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerArea->SetCollisionResponseToChannel(ECC_TD_Enemy, ECR_Overlap);
	TriggerArea->SetGenerateOverlapEvents(true);
}

void ATrapBase::BeginPlay()
{
	Super::BeginPlay();

	TriggerArea->OnComponentBeginOverlap.AddDynamic(this, &ATrapBase::OnTriggerBeginOverlap);
	TriggerArea->OnComponentEndOverlap.AddDynamic(this, &ATrapBase::OnTriggerEndOverlap);

	// Enemies already standing in the area when the trap is placed don't send a begin overlap.
	TArray<AActor*> AlreadyInside;
	TriggerArea->GetOverlappingActors(AlreadyInside, ATD_EnemyBase::StaticClass());
	for (AActor* Actor : AlreadyInside)
	{
		HandleEnemyEntered(Actor);
	}
}

void ATrapBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!bSpanPathWidth)
	{
		return;
	}

	// Runs for traps placed in the editor and for traps built in game (during FinishSpawning).
	for (TActorIterator<ATD_EnemyPath> It(GetWorld()); It; ++It)
	{
		if (It->OverlapsCorridor(GetActorLocation(), 0.f))
		{
			FitToPathWidth(It->GetHalfWidthAt(It->FindClosestDistance(GetActorLocation())));
			return;
		}
	}
}

void ATrapBase::FitToPathWidth(float PathHalfWidth)
{
	FVector Extent = TriggerArea->GetUnscaledBoxExtent();
	Extent.Y = PathHalfWidth;
	TriggerArea->SetBoxExtent(Extent);
}

bool ATrapBase::CanAffect(const ATD_EnemyBase* Enemy) const
{
	if (!IsValid(Enemy) || Enemy->IsDead())
	{
		return false;
	}

	const UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();
	const bool bIsFlying = Movement && Movement->IsFlying();
	return bIsFlying ? bAffectsFlyingEnemies : bAffectsGroundEnemies;
}

TArray<ATD_EnemyBase*> ATrapBase::GetEnemiesInside() const
{
	TArray<ATD_EnemyBase*> Result;
	for (const TWeakObjectPtr<ATD_EnemyBase>& Enemy : TrackedEnemies)
	{
		if (CanAffect(Enemy.Get()))
		{
			Result.Add(Enemy.Get());
		}
	}
	return Result;
}

void ATrapBase::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	HandleEnemyEntered(OtherActor);
}

void ATrapBase::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ATD_EnemyBase* Enemy = Cast<ATD_EnemyBase>(OtherActor);
	if (Enemy && TrackedEnemies.Remove(Enemy) > 0)
	{
		OnEnemyExited(Enemy);
	}
}

void ATrapBase::HandleEnemyEntered(AActor* OtherActor)
{
	ATD_EnemyBase* Enemy = Cast<ATD_EnemyBase>(OtherActor);
	if (!CanAffect(Enemy) || TrackedEnemies.Contains(Enemy))
	{
		return;
	}

	TrackedEnemies.Add(Enemy);
	OnEnemyEntered(Enemy);
}
