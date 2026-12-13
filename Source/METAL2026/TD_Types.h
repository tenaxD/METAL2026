#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "TD_Types.generated.h"

class UMaterialInterface;

/** Object type of enemy capsules (defined in DefaultEngine.ini). Enemies ignore each other on it. */
inline constexpr ECollisionChannel ECC_TD_Enemy = ECC_GameTraceChannel12;

/** Element of an enemy, turret or weapon. Replaces the E_TD_Element Blueprint enum (same order). */
UENUM(BlueprintType)
enum class ETD_Element : uint8
{
	Physical,
	Fire,
	Water,
	Stone
};

namespace TD
{
	/**
	 * Damage multiplier for an attack of AttackElement hitting a target of TargetElement.
	 * 0 means the target is immune.
	 */
	METAL2026_API float GetElementMultiplier(ETD_Element AttackElement, ETD_Element TargetElement);

	/** Element used by a given wave number: 1 -> Fire, 2 -> Water, 3 -> Stone, repeating. */
	METAL2026_API ETD_Element GetElementForWave(int32 WaveNumber);

	/** HUD text for the equipped weapon, empty for Physical. */
	METAL2026_API FString GetWeaponDisplayName(ETD_Element Element);

	/**
	 * Fills Map with the default M_TD_Fire / M_TD_Water / M_TD_Stone materials.
	 * Only call this from a UObject constructor (it uses ConstructorHelpers).
	 */
	METAL2026_API void LoadDefaultElementMaterials(TMap<ETD_Element, TObjectPtr<UMaterialInterface>>& Map);
}
