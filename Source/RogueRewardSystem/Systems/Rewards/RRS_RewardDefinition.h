// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "RRS_RewardTypes.h"
#include "Engine/DataAsset.h"
#include "RRS_RewardDefinition.generated.h"


class UGameplayAbility;
class UCurveFloat;
class UTexture2D;

UCLASS()
class ROGUEREWARDSYSTEM_API URRS_RewardDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag PowerUpTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Name;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	ERRS_RewardRarity Rarity;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float SelectionWeight = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RRS|Generation")
	TObjectPtr<UCurveFloat> SelectionWeightByFloor;

	/** Maximum owned stacks. `<= 0` means unlimited. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 MaxStacks = 1;

	bool IsAtStackCap(int32 CurrentStacks) const
	{
		return MaxStacks > 0 && CurrentStacks >= MaxStacks;
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RRS|Effects")
	TArray<FRRS_RewardEffectGrantConfig> GrantedEffects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TSubclassOf<UGameplayAbility>> GrantedAbilities;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTagContainer RequiredTags;

	UPROPERTY(EditDefaultsOnly)
	FGameplayTagContainer ExcludedTags;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
