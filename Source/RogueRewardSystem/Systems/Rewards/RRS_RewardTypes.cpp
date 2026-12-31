// © at0mic Games

#include "RRS_RewardTypes.h"

#include "RRS_RewardDefinition.h"
#include "RRS_RewardComponent.h"

void FRRS_OwnedReward::PostReplicatedAdd(const FRRS_OwnedRewardList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandleOwnedPowerUpsReplicated();
	}
}

void FRRS_OwnedReward::PostReplicatedChange(const FRRS_OwnedRewardList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandleOwnedPowerUpsReplicated();
	}
}

void FRRS_OwnedReward::PreReplicatedRemove(const FRRS_OwnedRewardList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandleOwnedPowerUpsReplicated();
	}
}

bool FRRS_OwnedRewardList::NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
{
	return FFastArraySerializer::FastArrayDeltaSerialize<FRRS_OwnedReward, FRRS_OwnedRewardList>(Items, DeltaParms, *this);
}

FRRS_OwnedReward* FRRS_OwnedRewardList::Find(FGameplayTag PowerUpTag)
{
	return Items.FindByPredicate([PowerUpTag](const FRRS_OwnedReward& Item)
	{
		return Item.PowerUpTag.MatchesTagExact(PowerUpTag);
	});
}

const FRRS_OwnedReward* FRRS_OwnedRewardList::Find(FGameplayTag PowerUpTag) const
{
	return Items.FindByPredicate([PowerUpTag](const FRRS_OwnedReward& Item)
	{
		return Item.PowerUpTag.MatchesTagExact(PowerUpTag);
	});
}

FRRS_OwnedReward* FRRS_OwnedRewardList::AddStacks(FGameplayTag PowerUpTag, int32 StackDelta)
{
	if (!PowerUpTag.IsValid() || StackDelta <= 0)
	{
		return nullptr;
	}

	if (FRRS_OwnedReward* Existing = Find(PowerUpTag))
	{
		Existing->CurrentStacks += StackDelta;
		MarkItemDirty(*Existing);
		return Existing;
	}

	const int32 NewIndex = Items.AddDefaulted();
	FRRS_OwnedReward& NewItem = Items[NewIndex];
	NewItem.PowerUpTag = PowerUpTag;
	NewItem.CurrentStacks = StackDelta;
	MarkItemDirty(NewItem);
	return &NewItem;
}

int32 FRRS_OwnedRewardList::RemoveStacks(FGameplayTag PowerUpTag, int32 StackDelta)
{
	if (!PowerUpTag.IsValid() || StackDelta <= 0)
	{
		return 0;
	}

	const int32 ItemIndex = Items.IndexOfByPredicate([PowerUpTag](const FRRS_OwnedReward& Item)
	{
		return Item.PowerUpTag.MatchesTagExact(PowerUpTag);
	});
	if (ItemIndex == INDEX_NONE)
	{
		return 0;
	}

	const int32 Removed = FMath::Min(StackDelta, Items[ItemIndex].CurrentStacks);
	Items[ItemIndex].CurrentStacks -= Removed;
	if (Items[ItemIndex].CurrentStacks <= 0)
	{
		Items.RemoveAt(ItemIndex);
		MarkArrayDirty();
	}
	else
	{
		MarkItemDirty(Items[ItemIndex]);
	}

	return Removed;
}

void FRRS_OwnedRewardList::Reset()
{
	Items.Reset();
	MarkArrayDirty();
}

int32 FRRS_OwnedRewardList::GetStacks(FGameplayTag PowerUpTag) const
{
	if (const FRRS_OwnedReward* Found = Find(PowerUpTag))
	{
		return Found->CurrentStacks;
	}

	return 0;
}

FGameplayTagContainer FRRS_OwnedRewardList::BuildOwnedTagContainer() const
{
	FGameplayTagContainer OwnedTags;

	for (const FRRS_OwnedReward& Item : Items)
	{
		if (Item.PowerUpTag.IsValid() && Item.CurrentStacks > 0)
		{
			OwnedTags.AddTag(Item.PowerUpTag);
		}
	}

	return OwnedTags;
}

void FRRS_RewardOfferItem::PostReplicatedAdd(const FRRS_RewardOfferList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandlePowerupOfferReplicated();
	}
}

void FRRS_RewardOfferItem::PostReplicatedChange(const FRRS_RewardOfferList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandlePowerupOfferReplicated();
	}
}

void FRRS_RewardOfferItem::PreReplicatedRemove(const FRRS_RewardOfferList& InArraySerializer)
{
	if (InArraySerializer.Owner)
	{
		InArraySerializer.Owner->HandlePowerupOfferReplicated();
	}
}

bool FRRS_RewardOfferList::NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
{
	return FFastArraySerializer::FastArrayDeltaSerialize<FRRS_RewardOfferItem, FRRS_RewardOfferList>(Items, DeltaParms, *this);
}

void FRRS_RewardOfferList::SetChoices(const TArray<URRS_RewardDefinition*>& Choices)
{
	Items.Reset();
	Items.Reserve(Choices.Num());

	for (int32 ChoiceIndex = 0; ChoiceIndex < Choices.Num(); ++ChoiceIndex)
	{
		URRS_RewardDefinition* PowerUp = Choices[ChoiceIndex];
		if (!IsValid(PowerUp) || !PowerUp->PowerUpTag.IsValid())
		{
			continue;
		}

		FRRS_RewardOfferItem& NewItem = Items.AddDefaulted_GetRef();
		NewItem.ChoiceIndex = ChoiceIndex;
		NewItem.PowerUp = PowerUp;
		NewItem.PowerUpTag = PowerUp->PowerUpTag;
		MarkItemDirty(NewItem);
	}

	MarkArrayDirty();
}

void FRRS_RewardOfferList::Reset()
{
	Items.Reset();
	MarkArrayDirty();
}

URRS_RewardDefinition* FRRS_RewardOfferList::GetChoiceAt(int32 ChoiceIndex) const
{
	const FRRS_RewardOfferItem* Found = Items.FindByPredicate([ChoiceIndex](const FRRS_RewardOfferItem& Item)
	{
		return Item.ChoiceIndex == ChoiceIndex;
	});

	return Found ? Found->PowerUp : nullptr;
}

TArray<URRS_RewardDefinition*> FRRS_RewardOfferList::GetChoices() const
{
	TArray<URRS_RewardDefinition*> Choices;
	Choices.Reserve(Items.Num());

	for (const FRRS_RewardOfferItem& Item : Items)
	{
		if (IsValid(Item.PowerUp))
		{
			Choices.Add(Item.PowerUp);
		}
	}

	return Choices;
}

