#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDied, AActor*, DeadActor);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METAL2026_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MaxHealth{ 100.0f };

	UPROPERTY(BlueprintAssignable)
	FOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable)
	FOnDied OnDied;

	UFUNCTION(BlueprintCallable)
	void ApplyDamage(float Amount);

	UFUNCTION(BlueprintPure)
	bool IsDead() const { return Health <= 0.0f; }

	UFUNCTION(BlueprintPure)
	float GetHealth() const { return Health; }

protected:
	virtual void BeginPlay() override;

private:
	float Health{};
};
