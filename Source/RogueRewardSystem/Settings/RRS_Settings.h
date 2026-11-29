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
	URRS_Settings();

	static const URRS_Settings& Get();

	/** Primary asset type used by URRS_RewardDefinition (must match Asset Manager scan config). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Catalog")
	FName PrimaryAssetType = TEXT("PowerUp");

	/** Default content paths scanned for reward definitions when using the subsystem catalog. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Catalog")
	TArray<FDirectoryPath> RewardDefinitionContentPaths;

	FPrimaryAssetType GetPrimaryAssetType() const;
};
