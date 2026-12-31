// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpec.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Templates/SubclassOf.h"
#include "UObject/Class.h"
#include "RRS_RewardTypes.generated.h"

class UGameplayEffect;
class URRS_RewardDefinition;
class URRS_RewardComponent;

UENUM(BlueprintType)
enum class ERRS_RewardRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic,
	Legendary
};

USTRUCT(BlueprintType)
struct FRRS_RewardEffectGrantConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RRS|Rewards")
	TSubclassOf<UGameplayEffect> EffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RRS|Rewards", meta = (ClampMin = "0.0"))
	float Level = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RRS|Rewards")
	TMap<FGameplayTag, float> SetByCallerMagnitudes;
};

USTRUCT(BlueprintType)
struct FRRS_RewardRarityWeightConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards")
	ERRS_RewardRarity Rarity = ERRS_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards", meta = (ClampMin = "0.0"))
	float WeightMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards", meta = (ClampMin = "0"))
	int32 PityAfterOffers = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards", meta = (ClampMin = "0.0"))
	float PityWeightMultiplier = 1.f;
};

USTRUCT(BlueprintType)
struct FRRS_RewardRarityPityCounter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards")
	ERRS_RewardRarity Rarity = ERRS_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RRS|Rewards", meta = (ClampMin = "0"))
	int32 OffersSinceSeen = 0;
};

USTRUCT(BlueprintType)
struct FRRS_OwnedReward : public FFastArraySerializerItem
{
	GENERATED_BODY()

	void PostReplicatedAdd(const struct FRRS_OwnedRewardList& InArraySerializer);
	void PostReplicatedChange(const struct FRRS_OwnedRewardList& InArraySerializer);
	void PreReplicatedRemove(const struct FRRS_OwnedRewardList& InArraySerializer);

	UPROPERTY(BlueprintReadOnly)
	FGameplayTag PowerUpTag;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentStacks = 0;

	UPROPERTY(NotReplicated)
	TArray<FActiveGameplayEffectHandle> ActiveEffectHandles;

	/** How many entries in ActiveEffectHandles belong to each applied stack, oldest first. */
	UPROPERTY(NotReplicated)
	TArray<int32> ActiveEffectHandlesPerStack;

	UPROPERTY(NotReplicated)
	TArray<FGameplayAbilitySpecHandle> GrantedAbilityHandles;
};

USTRUCT(BlueprintType)
struct FRRS_OwnedRewardList : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY(NotReplicated)
	TObjectPtr<URRS_RewardComponent> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TArray<FRRS_OwnedReward> Items;

	void SetOwner(URRS_RewardComponent* InOwner) { Owner = InOwner; }
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);

	FRRS_OwnedReward* Find(FGameplayTag PowerUpTag);
	const FRRS_OwnedReward* Find(FGameplayTag PowerUpTag) const;
	FRRS_OwnedReward* AddStacks(FGameplayTag PowerUpTag, int32 StackDelta = 1);
	int32 RemoveStacks(FGameplayTag PowerUpTag, int32 StackDelta = 1);
	void Reset();
	int32 GetStacks(FGameplayTag PowerUpTag) const;
	FGameplayTagContainer BuildOwnedTagContainer() const;
};

template<>
struct TStructOpsTypeTraits<FRRS_OwnedRewardList> : public TStructOpsTypeTraitsBase2<FRRS_OwnedRewardList>
{
	enum
	{
		WithNetDeltaSerializer = true
	};
};

USTRUCT(BlueprintType)
struct FRRS_RewardOfferItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	void PostReplicatedAdd(const struct FRRS_RewardOfferList& InArraySerializer);
	void PostReplicatedChange(const struct FRRS_RewardOfferList& InArraySerializer);
	void PreReplicatedRemove(const struct FRRS_RewardOfferList& InArraySerializer);

	UPROPERTY(BlueprintReadOnly)
	int32 ChoiceIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<URRS_RewardDefinition> PowerUp = nullptr;

	UPROPERTY(BlueprintReadOnly)
	FGameplayTag PowerUpTag;
};

USTRUCT(BlueprintType)
struct FRRS_RewardOfferList : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY(NotReplicated)
	TObjectPtr<URRS_RewardComponent> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TArray<FRRS_RewardOfferItem> Items;

	void SetOwner(URRS_RewardComponent* InOwner) { Owner = InOwner; }
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
	void SetChoices(const TArray<URRS_RewardDefinition*>& Choices);
	void Reset();
	URRS_RewardDefinition* GetChoiceAt(int32 ChoiceIndex) const;
	TArray<URRS_RewardDefinition*> GetChoices() const;
};

template<>
struct TStructOpsTypeTraits<FRRS_RewardOfferList> : public TStructOpsTypeTraitsBase2<FRRS_RewardOfferList>
{
	enum
	{
		WithNetDeltaSerializer = true
	};
};


USTRUCT(BlueprintType)
struct FRRS_RewardGenerationContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 CurrentFloor = 1;

	UPROPERTY(BlueprintReadWrite)
	int32 CurrentZone = 1;

	UPROPERTY(BlueprintReadWrite)
	float LuckModifier = 1.f;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTagContainer OwnedTags;

	UPROPERTY(BlueprintReadWrite)
	int32 RunSeed = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 RunRollCount = 0;

	UPROPERTY(BlueprintReadWrite)
	TArray<FRRS_RewardRarityWeightConfig> RarityWeights;

	UPROPERTY(BlueprintReadWrite)
	TArray<FRRS_RewardRarityPityCounter> RarityPityCounters;
};
