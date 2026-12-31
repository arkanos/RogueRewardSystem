// © at0mic Games


#include "RRS_RewardGenerator.h"

#include "GameplayTagContainer.h"
#include "RRS_RewardDefinition.h"
#include "Curves/CurveFloat.h"

FGameplayTag URRS_RewardGenerator::GetRewardTypeTag(const URRS_RewardDefinition* PowerUp)
{
	if (!IsValid(PowerUp) || !PowerUp->PowerUpTag.IsValid())
	{
		return FGameplayTag();
	}

	const FGameplayTag Parent = PowerUp->PowerUpTag.RequestDirectParent();
	return Parent.IsValid() ? Parent : PowerUp->PowerUpTag;
}

bool URRS_RewardGenerator::IsEligible(const URRS_RewardDefinition* PowerUp, const FRRS_OwnedRewardList& OwnedPowerUps) const
{
	if (!IsValid(PowerUp)) return false;
	if (!PowerUp->PowerUpTag.IsValid()) return false;

	if (const FRRS_OwnedReward* Existing = OwnedPowerUps.Find(PowerUp->PowerUpTag))
	{
		if (PowerUp->IsAtStackCap(Existing->CurrentStacks))
		{
			return false;
		}
	}
	
	const FGameplayTagContainer OwnedTags = OwnedPowerUps.BuildOwnedTagContainer();

	if (!OwnedTags.HasAll(PowerUp->RequiredTags))
	{
		return false;
	}
	
	if (OwnedTags.HasAny(PowerUp->ExcludedTags))
	{
		return false;
	}

	return true;
}

float URRS_RewardGenerator::CalculateSelectionWeight(const URRS_RewardDefinition* PowerUp, const FRRS_RewardGenerationContext& GenerationContext) const
{
	if (!IsValid(PowerUp))
	{
		return 0.f;
	}

	float Weight = FMath::Max(PowerUp->SelectionWeight, 0.f);

	if (PowerUp->SelectionWeightByFloor)
	{
		Weight *= FMath::Max(PowerUp->SelectionWeightByFloor->GetFloatValue(GenerationContext.CurrentFloor), 0.f);
	}

	if (const FRRS_RewardRarityWeightConfig* RarityConfig = GenerationContext.RarityWeights.FindByPredicate([PowerUp](const FRRS_RewardRarityWeightConfig& Config)
	{
		return Config.Rarity == PowerUp->Rarity;
	}))
	{
		Weight *= FMath::Max(RarityConfig->WeightMultiplier, 0.f);

		if (RarityConfig->PityAfterOffers > 0)
		{
			const FRRS_RewardRarityPityCounter* PityCounter = GenerationContext.RarityPityCounters.FindByPredicate([PowerUp](const FRRS_RewardRarityPityCounter& Counter)
			{
				return Counter.Rarity == PowerUp->Rarity;
			});

			if (PityCounter && PityCounter->OffersSinceSeen >= RarityConfig->PityAfterOffers)
			{
				Weight *= FMath::Max(RarityConfig->PityWeightMultiplier, 0.f);
			}
		}
	}

	Weight *= FMath::Max(GenerationContext.LuckModifier, 0.f);
	return Weight;
}

URRS_RewardDefinition* URRS_RewardGenerator::PickWeighted(const TArray<URRS_RewardDefinition*>& Pool, const FRRS_RewardGenerationContext& GenerationContext, FRandomStream& RandomStream) const
{
	if (Pool.IsEmpty())
	{
		return nullptr;
	}

	TArray<float> Weights;
	Weights.SetNum(Pool.Num());

	float TotalWeight = 0.f;
	for (int32 Index = 0; Index < Pool.Num(); ++Index)
	{
		const float Weight = IsValid(Pool[Index]) ? CalculateSelectionWeight(Pool[Index], GenerationContext) : 0.f;
		Weights[Index] = Weight;
		TotalWeight += Weight;
	}

	if (TotalWeight <= 0.f)
	{
		return nullptr;
	}

	const float Roll = RandomStream.FRandRange(0.f, TotalWeight);

	float RunningWeight = 0.f;
	for (int32 Index = 0; Index < Pool.Num(); ++Index)
	{
		RunningWeight += Weights[Index];
		if (Roll <= RunningWeight)
		{
			return Pool[Index];
		}
	}

	for (int32 Index = Pool.Num() - 1; Index >= 0; --Index)
	{
		if (Weights[Index] > 0.f)
		{
			return Pool[Index];
		}
	}

	return nullptr;
}

TArray<URRS_RewardDefinition*> URRS_RewardGenerator::GenerateChoices(
	const TArray<URRS_RewardDefinition*>& AllPowerUps,
	const FRRS_OwnedRewardList& OwnedPowerUps,
	const FRRS_RewardGenerationContext& GenerationContext,
	int32 NumChoices,
	FRandomStream& RandomStream,
	bool bRestrictOfferToSingleType)
{
	TArray<URRS_RewardDefinition*> CandidatePool;
	

	for (URRS_RewardDefinition* PowerUp : AllPowerUps)
	{
		if (!IsValid(PowerUp))
		{
			continue;
		}

		if (!IsEligible(PowerUp, OwnedPowerUps))
		{
			continue;
		}

		CandidatePool.Add(PowerUp);
	}

	TArray<URRS_RewardDefinition*> Result;

	if (CandidatePool.IsEmpty()) return Result;

	NumChoices = FMath::Clamp(NumChoices, 1, CandidatePool.Num());

	while (Result.Num() < NumChoices && CandidatePool.Num() > 0)
	{
		URRS_RewardDefinition* Chosen = PickWeighted(CandidatePool, GenerationContext, RandomStream);

		if (!Chosen) break;
		
		Result.Add(Chosen);
		CandidatePool.RemoveSingleSwap(Chosen, EAllowShrinking::No);

		if (bRestrictOfferToSingleType)
		{
			const FGameplayTag ChosenType = GetRewardTypeTag(Chosen);
			CandidatePool.RemoveAll([&ChosenType](const URRS_RewardDefinition* PowerUp)
			{
				return GetRewardTypeTag(PowerUp) == ChosenType;
			});
		}
	}

	return Result;
}