// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "RRS_RewardTypes.h"
#include "Components/ActorComponent.h"
#include "RRS_RewardComponent.generated.h"


class UAbilitySystemComponent;
class URRS_RewardDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FRRS_OnRewardAcquired, URRS_RewardDefinition*, PowerUp, int32, NewStacks, int32, AddedStacks);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRRS_OnRewardsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRRS_OnRewardOfferChanged, int32, OfferId);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ROGUEREWARDSYSTEM_API URRS_RewardComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	URRS_RewardComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category = "Powerups|Events")
	FRRS_OnRewardAcquired OnPowerupAcquired;

	UPROPERTY(BlueprintAssignable, Category = "Powerups|Events")
	FRRS_OnRewardsChanged OnPowerupsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Powerups|Events")
	FRRS_OnRewardOfferChanged OnPowerupOfferChanged;

	UFUNCTION(BlueprintCallable)
	bool AcquirePowerUp(URRS_RewardDefinition* PowerUp);

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	bool AcquirePowerUpStacks(URRS_RewardDefinition* PowerUp, int32 StackCount);

	/** Removes up to StackCount stacks. Abilities are cleared only when the count reaches zero. */
	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	bool RemovePowerUpStacks(URRS_RewardDefinition* PowerUp, int32 StackCount = 1);

	UFUNCTION(BlueprintCallable)
	void ClearPowerUps();

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	int32 GetStacks(FGameplayTag PowerUpTag) const;

	UFUNCTION(BlueprintCallable, Category = "Powerups|Offers")
	int32 CreatePowerupOffer(const TArray<URRS_RewardDefinition*>& Choices);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Offers")
	void ClearCurrentOffer();

	/** Authority: true if the choice was applied. Client: always false; the request is only dispatched. */
	UFUNCTION(BlueprintCallable, Category = "Powerups|Offers")
	bool RequestPowerupChoice(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRequestPowerupChoice(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag);

	UFUNCTION(BlueprintPure, Category = "Powerups|Offers")
	bool HasActiveOffer() const { return CurrentOfferId != INDEX_NONE && CurrentOffer.Items.Num() > 0; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Offers")
	int32 GetCurrentOfferId() const { return CurrentOfferId; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Offers")
	TArray<URRS_RewardDefinition*> GetCurrentOfferChoices() const;


	const FRRS_OwnedRewardList& GetOwnedPowerUps() const { return OwnedPowerUps; }

	void HandleOwnedPowerUpsReplicated();
	void HandlePowerupOfferReplicated();

private:
	UFUNCTION()
	void OnRep_CurrentOfferId();

	int32 MakeOfferId() const;
	void ResolveAbilitySystemComponent();
	bool SelectOfferedPowerup(int32 OfferId, int32 ChoiceIndex, FGameplayTag PowerUpTag);
	URRS_RewardDefinition* FindOfferedPowerUp(int32 ChoiceIndex, FGameplayTag PowerUpTag) const;
	void ApplyGrantedEffects(const URRS_RewardDefinition* PowerUp, FRRS_OwnedReward& OwnedPowerUp) const;
	void GrantAbilities(const URRS_RewardDefinition* PowerUp, FRRS_OwnedReward& OwnedPowerUp) const;
	void RemoveLatestEffectStack(FRRS_OwnedReward& OwnedPowerUp) const;
	void RemoveGrantedEffectsAndAbilities(FRRS_OwnedReward& OwnedPowerUp) const;

	UPROPERTY(Replicated)
	FRRS_OwnedRewardList OwnedPowerUps;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentOfferId)
	int32 CurrentOfferId = INDEX_NONE;

	UPROPERTY(Replicated)
	FRRS_RewardOfferList CurrentOffer;

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> ASC;
};
