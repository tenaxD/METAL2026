#include "TD_TurretBase.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInterface.h"
#include "TD_EnemyBase.h"
#include "UObject/ConstructorHelpers.h"

ATD_TurretBase::ATD_TurretBase()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalMat(TEXT("/Game/TowerDefense/Materials/M_TD_Metal.M_TD_Metal"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(Root);
	BaseMesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 0.3f));
	BaseMesh->SetStaticMesh(CylinderMesh.Object);
	BaseMesh->SetMaterial(0, MetalMat.Object);

	SwivelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwivelMesh"));
	SwivelMesh->SetupAttachment(Root);
	SwivelMesh->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	SwivelMesh->SetRelativeScale3D(FVector(0.8f));
	SwivelMesh->SetStaticMesh(SphereMesh.Object);
	SwivelMesh->SetMaterial(0, MetalMat.Object);

	BarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelMesh"));
	BarrelMesh->SetupAttachment(SwivelMesh);
	BarrelMesh->SetRelativeLocation(FVector(35.f, 0.f, 0.f));
	BarrelMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	BarrelMesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.8f));
	BarrelMesh->SetStaticMesh(CylinderMesh.Object);

	// Enemies have to walk around a turret. Standing on its rotating parts throws them off the path.
	BaseMesh->CanCharacterStepUpOn = ECB_No;
	SwivelMesh->CanCharacterStepUpOn = ECB_No;
	BarrelMesh->CanCharacterStepUpOn = ECB_No;

	DetectionSphere =CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->SetupAttachment(Root);
	DetectionSphere->SetSphereRadius(FireRange);
	DetectionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	// Custom channels aren't part of the profile, and this one blocks by default.
	DetectionSphere->SetCollisionResponseToChannel(ECC_TD_Enemy, ECR_Overlap);

	TD::LoadDefaultElementMaterials(ElementMaterials);
}

void ATD_TurretBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	DetectionSphere->SetSphereRadius(FireRange);
}

void ATD_TurretBase::BeginPlay()
{
	Super::BeginPlay();

	DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &ATD_TurretBase::OnDetectionBeginOverlap);
	DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &ATD_TurretBase::OnDetectionEndOverlap);

	SetupTurretVisual();
	AcquireTarget();
}

void ATD_TurretBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TimeSinceLastShot += DeltaSeconds;

	if (!IsValid(CurrentTarget) || CurrentTarget->IsDead())
	{
		// Target died or left: switch to another enemy that is still in range.
		CurrentTarget = nullptr;
		AcquireTarget();
		if (!CurrentTarget)
		{
			return;
		}
	}

	const FRotator LookAt = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), CurrentTarget->GetActorLocation());
	SwivelMesh->SetWorldRotation(FRotator(0.f, LookAt.Yaw, 0.f));

	if (TimeSinceLastShot >= FireInterval)
	{
		TimeSinceLastShot = 0.f;
		FireAtTarget();
	}
}

void ATD_TurretBase::FireAtTarget()
{
	if (IsValid(CurrentTarget))
	{
		CurrentTarget->TakeElementalDamage(DamagePerShot, TurretElement);
	}
}

void ATD_TurretBase::SetTurretElement(ETD_Element NewElement)
{
	TurretElement = NewElement;

	if (HasActorBegunPlay())
	{
		SetupTurretVisual();
	}
}

void ATD_TurretBase::SetupTurretVisual_Implementation()
{
	if (const TObjectPtr<UMaterialInterface>* Material = ElementMaterials.Find(TurretElement))
	{
		BarrelMesh->SetMaterial(0, *Material);
	}
}

void ATD_TurretBase::OnDetectionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ATD_EnemyBase* Enemy = Cast<ATD_EnemyBase>(OtherActor);
	if (Enemy && !Enemy->IsDead() && !IsValid(CurrentTarget))
	{
		CurrentTarget = Enemy;
	}
}

void ATD_TurretBase::OnDetectionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor == CurrentTarget)
	{
		CurrentTarget = nullptr;
	}
}

void ATD_TurretBase::AcquireTarget()
{
	TArray<AActor*> Overlapping;
	DetectionSphere->GetOverlappingActors(Overlapping, ATD_EnemyBase::StaticClass());

	for (AActor* Actor : Overlapping)
	{
		ATD_EnemyBase* Enemy = Cast<ATD_EnemyBase>(Actor);
		if (IsValid(Enemy) && !Enemy->IsDead())
		{
			CurrentTarget = Enemy;
			return;
		}
	}
}
