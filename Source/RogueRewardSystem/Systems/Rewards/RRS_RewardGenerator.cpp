// © at0mic Games


#include "RRS_RewardGenerator.h"

#include "GameplayTagContainer.h"
#include "RRS_RewardDefinition.h"
#include "Curves/CurveFloat.h"

bool URRS_RewardGenerator::IsEligible(const URRS_RewardDefinition* PowerUp, const FRRS_OwnedRewardList& OwnedPowerUps) const
{
	if (!IsValid(PowerUp)) return false;
	if (!PowerUp->PowerUpTag.IsValid() || PowerUp->MaxStacks <= 0) return false;

	if (const FRRS_OwnedReward* Existing = OwnedPowerUps.Find(PowerUp->PowerUpTag))
	{
		if (Existing->CurrentStacks >= PowerUp->MaxStacks)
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

	float TotalWeight = 0.f;

	for (const URRS_RewardDefinition* PowerUp : Pool)
	{
		if (!IsValid(PowerUp))
		{
			continue;
		}

		TotalWeight += CalculateSelectionWeight(PowerUp, GenerationContext);
	}

	if (TotalWeight <= 0.f)
	{
		return nullptr;
	}

	const float Roll = RandomStream.FRandRange(0.f, TotalWeight);

	float RunningWeight = 0.f;

	for (URRS_RewardDefinition* PowerUp : Pool)
	{
		if (!IsValid(PowerUp))
		{
			continue;
		}

		RunningWeight += CalculateSelectionWeight(PowerUp, GenerationContext);

		if (Roll <= RunningWeight)
		{
			return PowerUp;
		}
	}

	return Pool.Last();
}

TArray<URRS_RewardDefinition*> URRS_RewardGenerator::GenerateChoices(
	const TArray<URRS_RewardDefinition*>& AllPowerUps,
	const FRRS_OwnedRewardList& OwnedPowerUps,
	const FRRS_RewardGenerationContext& GenerationContext,
	int32 NumChoices,
	FRandomStream& RandomStream)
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
	}

	return Result;
}