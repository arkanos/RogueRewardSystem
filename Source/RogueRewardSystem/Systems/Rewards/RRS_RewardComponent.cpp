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

	DOREPLIFETIME(URRS_RewardComponent, OwnedPowerUps);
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
	HandlePowerupOfferReplicated();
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

	if (!PowerUp || !ASC || !PowerUp->PowerUpTag.IsValid() || PowerUp->MaxStacks <= 0)
	{
		return false;
	}

	StackCount = FMath::Max(StackCount, 1);
	bool bAppliedAnyStack = false;
	int32 NewStacks = OwnedPowerUps.GetStacks(PowerUp->PowerUpTag);

	for (int32 StackIndex = 0; StackIndex < StackCount; ++StackIndex)
	{
		const int32 PreviousStacks = OwnedPowerUps.GetStacks(PowerUp->PowerUpTag);
		if (PreviousStacks >= PowerUp->MaxStacks)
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
		bAppliedAnyStack = true;
	}

	if (bAppliedAnyStack)
	{
		OnPowerupAcquired.Broadcast(PowerUp, NewStacks, StackCount);
		OnPowerupsChanged.Broadcast();
	}

	return bAppliedAnyStack;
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

	CurrentOfferId = NextOfferId++;
	if (NextOfferId == INDEX_NONE)
	{
		NextOfferId = 1;
	}

	CurrentOffer.SetChoices(ValidChoices);
	OnPowerupOfferChanged.Broadcast(CurrentOfferId);
	return CurrentOfferId;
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

bool URRS_RewardComponent::RequestPowerupChoice(int32 OfferId, int32 ChoiceIndex)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	if (Owner->HasAuthority())
	{
		return SelectOfferedPowerup(OfferId, ChoiceIndex);
	}

	ServerRequestPowerupChoice(OfferId, ChoiceIndex);

	return true;
}

void URRS_RewardComponent::ServerRequestPowerupChoice_Implementation(int32 OfferId, int32 ChoiceIndex)
{
	SelectOfferedPowerup(OfferId, ChoiceIndex);
}

bool URRS_RewardComponent::ServerRequestPowerupChoice_Validate(int32 OfferId, int32 ChoiceIndex)
{
	return OfferId == CurrentOfferId && ChoiceIndex >= 0 && CurrentOffer.GetChoiceAt(ChoiceIndex) != nullptr;
}

bool URRS_RewardComponent::SelectOfferedPowerup(int32 OfferId, int32 ChoiceIndex)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || OfferId != CurrentOfferId)
	{
		return false;
	}

	URRS_RewardDefinition* SelectedPowerUp = CurrentOffer.GetChoiceAt(ChoiceIndex);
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

	if (!ASC)
	{
		return;
	}

	for (FRRS_OwnedReward& OwnedPowerUp : OwnedPowerUps.Items)
	{
		RemoveGrantedEffectsAndAbilities(OwnedPowerUp);
	}

	OwnedPowerUps.Reset();
	ClearCurrentOffer();
	OnPowerupsChanged.Broadcast();
}

void URRS_RewardComponent::ApplyGrantedEffects(const URRS_RewardDefinition* PowerUp, FRRS_OwnedReward& OwnedPowerUp) const
{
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
			}
		}
	}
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


