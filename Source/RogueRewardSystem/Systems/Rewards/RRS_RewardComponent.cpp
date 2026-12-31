// © at0mic Games


#include "RRS_RewardComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffect.h"
#include "RRS_RewardDefinition.h"
#include "Net/UnrealNetwork.h"

URRS_RewardComponent::URRS_RewardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	OwnedPowerUps.SetOwner(this);
	CurrentOffer.SetOwner(this);
}

void URRS_RewardComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnedPowerUps.SetOwner(this);
	CurrentOffer.SetOwner(this);
	ResolveAbilitySystemComponent();
}

void URRS_RewardComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(URRS_RewardComponent, OwnedPowerUps, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(URRS_RewardComponent, CurrentOfferId, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(URRS_RewardComponent, CurrentOffer, COND_OwnerOnly);
}

void URRS_RewardComponent::HandleOwnedPowerUpsReplicated()
{
	OnPowerupsChanged.Broadcast();
}

void URRS_RewardComponent::HandlePowerupOfferReplicated()
{
	OnPowerupOfferChanged.Broadcast(CurrentOfferId);
}

void URRS_RewardComponent::OnRep_CurrentOfferId()
{
	// The offer list is a separate property. Wait for its items unless this id is a clear.
	if (CurrentOfferId == INDEX_NONE || CurrentOffer.Items.Num() > 0)
	{
		HandlePowerupOfferReplicated();
	}
}

void URRS_RewardComponent::ResolveAbilitySystemComponent()
{
	if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner()))
	{
		ASC = ASI->GetAbilitySystemComponent();
	}
}

bool URRS_RewardComponent::AcquirePowerUp(URRS_RewardDefinition* PowerUp)
{
	return AcquirePowerUpStacks(PowerUp, 1);
}

bool URRS_RewardComponent::AcquirePowerUpStacks(URRS_RewardDefinition* PowerUp, int32 StackCount)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	if (!ASC)
	{
		ResolveAbilitySystemComponent();
	}

	if (!PowerUp || !ASC || !PowerUp->PowerUpTag.IsValid())
	{
		return false;
	}

	StackCount = FMath::Max(StackCount, 1);
	int32 AppliedStacks = 0;
	int32 NewStacks = OwnedPowerUps.GetStacks(PowerUp->PowerUpTag);

	for (int32 StackIndex = 0; StackIndex < StackCount; ++StackIndex)
	{
		const int32 PreviousStacks = OwnedPowerUps.GetStacks(PowerUp->PowerUpTag);
		if (PowerUp->IsAtStackCap(PreviousStacks))
		{
			break;
		}

		FRRS_OwnedReward* OwnedPowerUp = OwnedPowerUps.AddStacks(PowerUp->PowerUpTag);
		if (!OwnedPowerUp)
		{
			break;
		}

		ApplyGrantedEffects(PowerUp, *OwnedPowerUp);

		if (PreviousStacks == 0)
		{
			GrantAbilities(PowerUp, *OwnedPowerUp);
		}

		NewStacks = OwnedPowerUp->CurrentStacks;
		++AppliedStacks;
	}

	if (AppliedStacks > 0)
	{
		OnPowerupAcquired.Broadcast(PowerUp, NewStacks, AppliedStacks);
		OnPowerupsChanged.Broadcast();
	}

	return AppliedStacks > 0;
}

bool URRS_RewardComponent::RemovePowerUpStacks(URRS_RewardDefinition* PowerUp, int32 StackCount)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !PowerUp || !PowerUp->PowerUpTag.IsValid() || StackCount <= 0)
	{
		return false;
	}

	FRRS_OwnedReward* OwnedPowerUp = OwnedPowerUps.Find(PowerUp->PowerUpTag);
	if (!OwnedPowerUp || OwnedPowerUp->CurrentStacks <= 0)
	{
		return false;
	}

	if (!ASC)
	{
		ResolveAbilitySystemComponent();
	}

	const int32 StacksToRemove = FMath::Min(StackCount, OwnedPowerUp->CurrentStacks);
	const bool bRemovesAll = StacksToRemove >= OwnedPowerUp->CurrentStacks;

	if (ASC)
	{
		if (bRemovesAll)
		{
			RemoveGrantedEffectsAndAbilities(*OwnedPowerUp);
		}
		else
		{
			for (int32 StackIndex = 0; StackIndex < StacksToRemove; ++StackIndex)
			{
				RemoveLatestEffectStack(*OwnedPowerUp);
			}
		}
	}

	OwnedPowerUps.RemoveStacks(PowerUp->PowerUpTag, StacksToRemove);
	OnPowerupsChanged.Broadcast();
	return true;
}

int32 URRS_RewardComponent::CreatePowerupOffer(const TArray<URRS_RewardDefinition*>& Choices)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return INDEX_NONE;
	}

	TArray<URRS_RewardDefinition*> ValidChoices;
	for (URRS_RewardDefinition* Choice : Choices)
	{
		if (IsValid(Choice) && Choice->PowerUpTag.IsValid())
		{
			ValidChoices.Add(Choice);
		}
	}

	if (ValidChoices.IsEmpty())
	{
		ClearCurrentOffer();
		return INDEX_NONE;
	}

	CurrentOfferId = MakeOfferId();

	CurrentOffer.SetChoices(ValidChoices);
	OnPowerupOfferChanged.Broadcast(CurrentOfferId);
	return CurrentOfferId;
}

int32 URRS_RewardComponent::MakeOfferId() const
{
	int32 OfferId = INDEX_NONE;
	do
	{
		OfferId = FMath::RandRange(1, MAX_int32);
	}
	while (OfferId == INDEX_NONE || OfferId == CurrentOfferId);

	return OfferId;
}

void URRS_RewardComponent::ClearCurrentOffer()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	CurrentOfferId = INDEX_NONE;
	CurrentOffer.Reset();
	OnPowerupOfferChanged.Broadcast(CurrentOfferId);
}

bool URRS_RewardComponent::RequestPowerupChoice(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	if (Owner->HasAuthority())
	{
		return SelectOfferedPowerup(OfferId, ChoiceIndex, PowerUpTag);
	}

	ServerRequestPowerupChoice(OfferId, ChoiceIndex, PowerUpTag);
	return false;
}

void URRS_RewardComponent::ServerRequestPowerupChoice_Implementation(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag)
{
	SelectOfferedPowerup(OfferId, ChoiceIndex, PowerUpTag);
}

bool URRS_RewardComponent::ServerRequestPowerupChoice_Validate(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag)
{
	if (ChoiceIndex < 0 && !PowerUpTag.IsValid())
	{
		return false;
	}

	// A stale id is a normal race, not a bad client. SelectOfferedPowerup ignores it.
	if (OfferId != CurrentOfferId)
	{
		return true;
	}

	return FindOfferedPowerUp(ChoiceIndex, PowerUpTag) != nullptr;
}

URRS_RewardDefinition* URRS_RewardComponent::FindOfferedPowerUp(int32 ChoiceIndex, FGameplayTag PowerUpTag) const
{
	if (PowerUpTag.IsValid())
	{
		for (const FRRS_RewardOfferItem& Item : CurrentOffer.Items)
		{
			if (Item.PowerUpTag.MatchesTagExact(PowerUpTag) && IsValid(Item.PowerUp))
			{
				return Item.PowerUp;
			}
		}
	}

	return CurrentOffer.GetChoiceAt(ChoiceIndex);
}

bool URRS_RewardComponent::SelectOfferedPowerup(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || OfferId != CurrentOfferId)
	{
		return false;
	}

	URRS_RewardDefinition* SelectedPowerUp = FindOfferedPowerUp(ChoiceIndex, PowerUpTag);
	if (!SelectedPowerUp)
	{
		return false;
	}

	const bool bAcquired = AcquirePowerUp(SelectedPowerUp);
	if (bAcquired)
	{
		ClearCurrentOffer();
	}

	return bAcquired;
}

void URRS_RewardComponent::ClearPowerUps()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return;
	}

	if (!ASC)
	{
		ResolveAbilitySystemComponent();
	}

	if (ASC)
	{
		for (FRRS_OwnedReward& OwnedPowerUp : OwnedPowerUps.Items)
		{
			RemoveGrantedEffectsAndAbilities(OwnedPowerUp);
		}
	}

	OwnedPowerUps.Reset();
	ClearCurrentOffer();
	OnPowerupsChanged.Broadcast();
}

void URRS_RewardComponent::ApplyGrantedEffects(const URRS_RewardDefinition* PowerUp, FRRS_OwnedReward& OwnedPowerUp) const
{
	int32 HandlesAdded = 0;
	for (const FRRS_RewardEffectGrantConfig& EffectConfig : PowerUp->GrantedEffects)
	{
		if (!EffectConfig.EffectClass)
		{
			continue;
		}

		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		Context.AddSourceObject(PowerUp);

		FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(EffectConfig.EffectClass, EffectConfig.Level, Context);

		if (Spec.IsValid())
		{
			for (const TPair<FGameplayTag, float>& Pair : EffectConfig.SetByCallerMagnitudes)
			{
				if (Pair.Key.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(Pair.Key, Pair.Value);
				}
			}

			const FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			if (ActiveHandle.IsValid())
			{
				OwnedPowerUp.ActiveEffectHandles.Add(ActiveHandle);
				++HandlesAdded;
			}
		}
	}

	OwnedPowerUp.ActiveEffectHandlesPerStack.Add(HandlesAdded);
}

void URRS_RewardComponent::GrantAbilities(const URRS_RewardDefinition* PowerUp, FRRS_OwnedReward& OwnedPowerUp) const
{
	for (auto AbilityClass : PowerUp->GrantedAbilities)
	{
		if (!AbilityClass) continue;

		const FGameplayAbilitySpecHandle AbilityHandle = ASC->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1));
		if (AbilityHandle.IsValid())
		{
			OwnedPowerUp.GrantedAbilityHandles.Add(AbilityHandle);
		}
	}
}

void URRS_RewardComponent::RemoveLatestEffectStack(FRRS_OwnedReward& OwnedPowerUp) const
{
	if (!ASC)
	{
		return;
	}

	int32 HandlesToRemove = 0;
	if (!OwnedPowerUp.ActiveEffectHandlesPerStack.IsEmpty())
	{
		HandlesToRemove = OwnedPowerUp.ActiveEffectHandlesPerStack.Pop(EAllowShrinking::No);
	}

	HandlesToRemove = FMath::Min(HandlesToRemove, OwnedPowerUp.ActiveEffectHandles.Num());
	for (int32 Index = 0; Index < HandlesToRemove; ++Index)
	{
		const FActiveGameplayEffectHandle Handle = OwnedPowerUp.ActiveEffectHandles.Pop(EAllowShrinking::No);
		if (Handle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(Handle);
		}
	}
}

void URRS_RewardComponent::RemoveGrantedEffectsAndAbilities(FRRS_OwnedReward& OwnedPowerUp) const
{
	for (const FActiveGameplayEffectHandle& ActiveHandle : OwnedPowerUp.ActiveEffectHandles)
	{
		if (ActiveHandle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(ActiveHandle);
		}
	}

	OwnedPowerUp.ActiveEffectHandles.Empty();
	OwnedPowerUp.ActiveEffectHandlesPerStack.Empty();

	for (const FGameplayAbilitySpecHandle& AbilityHandle : OwnedPowerUp.GrantedAbilityHandles)
	{
		if (AbilityHandle.IsValid())
		{
			ASC->ClearAbility(AbilityHandle);
		}
	}

	OwnedPowerUp.GrantedAbilityHandles.Empty();
}

int32 URRS_RewardComponent::GetStacks(FGameplayTag PowerUpTag) const
{
	return OwnedPowerUps.GetStacks(PowerUpTag);
}

TArray<URRS_RewardDefinition*> URRS_RewardComponent::GetCurrentOfferChoices() const
{
	return CurrentOffer.GetChoices();
}


