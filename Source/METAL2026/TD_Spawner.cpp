#include "TD_Spawner.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "TD_EnemyBase.h"
#include "TD_EnemyPath.h"
#include "UObject/ConstructorHelpers.h"

ATD_Spawner::ATD_Spawner()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalMat(TEXT("/Game/TowerDefense/Materials/M_TD_Metal.M_TD_Metal"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BasePad = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BasePad"));
	BasePad->SetupAttachment(Root);
	BasePad->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.2f));
	BasePad->SetStaticMesh(CylinderMesh.Object);
	BasePad->SetMaterial(0, MetalMat.Object);
	BasePad->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	BeaconPillar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconPillar"));
	BeaconPillar->SetupAttachment(Root);
	BeaconPillar->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	BeaconPillar->SetRelativeScale3D(FVector(0.4f, 0.4f, 1.6f));
	BeaconPillar->SetStaticMesh(CylinderMesh.Object);
	BeaconPillar->SetMaterial(0, MetalMat.Object);
	BeaconPillar->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	BeaconOrb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconOrb"));
	BeaconOrb->SetupAttachment(BeaconPillar);
	BeaconOrb->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
	BeaconOrb->SetRelativeScale3D(FVector(1.5f, 1.5f, 0.8f));
	BeaconOrb->SetStaticMesh(SphereMesh.Object);
	BeaconOrb->SetMaterial(0, MetalMat.Object);
	BeaconOrb->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	InactiveMaterial = MetalMat.Object;
	TD::LoadDefaultElementMaterials(ElementMaterials);

	EnemyClass = ATD_EnemyBase::StaticClass();
}

void ATD_Spawner::BeginPlay()
{
	Super::BeginPlay();

	UpdateIndicatorVisual();
}

void ATD_Spawner::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bIsActiveThisWave || EnemiesRemainingInSpawner <= 0)
	{
		return;
	}

	TimeSinceLastSpawn += DeltaSeconds;
	if (TimeSinceLastSpawn >= SpawnInterval)
	{
		TimeSinceLastSpawn = 0.f;
		SpawnOneEnemy();
	}
}

void ATD_Spawner::ConfigureForWave(ETD_Element Element, int32 Count, bool bActive)
{
	NextWaveElement = Element;
	EnemiesRemainingInSpawner = Count;
	bIsActiveThisWave = bActive;

	// Spawn the first enemy right away.
	if (bActive && Count > 0)
	{
		TimeSinceLastSpawn = SpawnInterval;
	}

	UpdateIndicatorVisual();
}

void ATD_Spawner::SpawnOneEnemy()
{
	SpawnEnemyInLane(FMath::FRandRange(-MaxLaneOffset, MaxLaneOffset));
}

void ATD_Spawner::SpawnEnemyInLane(float LaneOffset)
{
	UWorld* World = GetWorld();
	if (EnemiesRemainingInSpawner <= 0 || !EnemyClass || !World)
	{
		return;
	}

	FTransform SpawnTransform;

	if (IsValid(Path))
	{
		// The spline marks the road surface, so put the capsule's feet just above it.
		static constexpr float SurfaceClearance = 5.f;
		const float HalfHeight = EnemyClass->GetDefaultObject<ACharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

		const FTD_PathFrame Frame = Path->GetFrameAt(0.f);
		const FVector Up(0.f, 0.f, HalfHeight + SurfaceClearance);
		SpawnTransform = FTransform(Frame.Forward.Rotation(), Frame.Location + Frame.Right * LaneOffset + Up);
	}
	else
	{
		const FVector Up(0.f, 0.f, SpawnHeightOffset);
		const FVector Forward = GetActorForwardVector() * SpawnForwardOffset;
		SpawnTransform = FTransform(GetActorRotation(), GetActorLocation() + Forward + GetActorRightVector() * LaneOffset + Up);
	}

	// Deferred so the element and path are set before the enemy's BeginPlay uses them.
	ATD_EnemyBase* Enemy = World->SpawnActorDeferred<ATD_EnemyBase>(
		EnemyClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Enemy)
	{
		return;
	}

	Enemy->SetElementType(NextWaveElement);
	Enemy->SetPath(Path, LaneOffset);
	Enemy->FinishSpawning(SpawnTransform);

	--EnemiesRemainingInSpawner;
}

void ATD_Spawner::UpdateIndicatorVisual_Implementation()
{
	UMaterialInterface* Material = InactiveMaterial;

	if (bIsActiveThisWave)
	{
		if (const TObjectPtr<UMaterialInterface>* ElementMaterial = ElementMaterials.Find(NextWaveElement))
		{
			Material = *ElementMaterial;
		}
	}

	BeaconOrb->SetMaterial(0, Material);
}
