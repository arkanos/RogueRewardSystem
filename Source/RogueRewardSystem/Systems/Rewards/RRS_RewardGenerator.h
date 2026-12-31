// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "RRS_RewardTypes.h"
#include "UObject/Object.h"
#include "RRS_RewardGenerator.generated.h"

class URRS_RewardDefinition;
struct FGameplayTag;

UCLASS()
class ROGUEREWARDSYSTEM_API URRS_RewardGenerator : public UObject
{
	GENERATED_BODY()
public:

	TArray<URRS_RewardDefinition*> GenerateChoices(
		const TArray<URRS_RewardDefinition*>& AllPowerUps,
		const FRRS_OwnedRewardList& OwnedPowerUps,
		const FRRS_RewardGenerationContext& GenerationContext,
		int32 NumChoices,
		FRandomStream& RandomStream,
		bool bRestrictOfferToSingleType
	);
	
private:

	bool IsEligible(
		const URRS_RewardDefinition* PowerUp,
		const FRRS_OwnedRewardList& OwnedPowerUps) const;

	URRS_RewardDefinition* PickWeighted(
		const TArray<URRS_RewardDefinition*>& Pool,
		const FRRS_RewardGenerationContext& GenerationContext,
		FRandomStream& RandomStream) const;

	float CalculateSelectionWeight(
		const URRS_RewardDefinition* PowerUp,
		const FRRS_RewardGenerationContext& GenerationContext) const;

	static FGameplayTag GetRewardTypeTag(const URRS_RewardDefinition* PowerUp);
};
