// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RRS_Settings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Rogue Reward System"))
class ROGUEREWARDSYSTEM_API URRS_Settings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const URRS_Settings& Get();

	/** Primary asset type used by URRS_RewardDefinition (must match Asset Manager scan config). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Catalog")
	FName PrimaryAssetType = TEXT("PowerUp");

	/**
	 * Limits each power-up type to one card per offer.
	 * Type is the direct parent of PowerUpTag (Powerup.Attack.5 and Powerup.Attack.10 are both Powerup.Attack).
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Generation")
	bool bRestrictOfferToSingleType = false;

	FPrimaryAssetType GetPrimaryAssetType() const;
};
