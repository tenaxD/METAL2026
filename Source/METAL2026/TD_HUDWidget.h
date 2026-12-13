#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TD_HUDWidget.generated.h"

class UTextBlock;

/**
 * C++ base for WBP_TD_HUD. The layout stays in the widget Blueprint; the text
 * blocks below are bound by name (BindWidget), so the WBP must contain
 * TextBlocks with exactly these names.
 */
UCLASS(Abstract)
class METAL2026_API UTD_HUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "TD|HUD")
	void UpdateWaveDisplay(const FString& StatusText, const FString& SubtitleText);

	UFUNCTION(BlueprintCallable, Category = "TD|HUD")
	void UpdateCoreHealth(float CurrentHP, float MaxHP);

	UFUNCTION(BlueprintCallable, Category = "TD|HUD")
	void UpdateCoins(int32 Coins);

	UFUNCTION(BlueprintCallable, Category = "TD|HUD")
	void UpdateWeapon(const FString& WeaponName);

	UFUNCTION(BlueprintCallable, Category = "TD|HUD")
	void ShowAlert(const FString& Message);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> WaveInfo;

	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> UpcomingInfo;

	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> CoreHPText;

	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> CoinsText;

	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> WeaponInfo;

	UPROPERTY(BlueprintReadOnly, Category = "TD|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> AlertBanner;
};
