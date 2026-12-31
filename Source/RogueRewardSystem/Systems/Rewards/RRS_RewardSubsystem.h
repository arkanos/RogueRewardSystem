// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "RRS_RewardTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RRS_RewardSubsystem.generated.h"

class URRS_RewardDefinition;
class URRS_RewardComponent;
class URRS_RewardGenerator;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRRS_OnRewardCatalogReady);

UCLASS()
class ROGUEREWARDSYSTEM_API URRS_RewardSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	void StartRun(int32 Seed);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	void StartRunFromRandomSeed();

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	void SetCurrentFloor(int32 Floor);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	void SetCurrentZone(int32 Zone);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	void SetLuckModifier(float LuckModifier);

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	int32 GetCurrentFloor() const { return CurrentFloor; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	int32 GetCurrentZone() const { return CurrentZone; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	float GetLuckModifier() const { return LuckModifier; }

	UPROPERTY(BlueprintAssignable, Category = "Powerups|Catalog")
	FRRS_OnRewardCatalogReady OnPowerupCatalogReady;

	/** Starts an asynchronous catalog load. Does not block. Broadcasts OnPowerupCatalogReady when finished. */
	UFUNCTION(BlueprintCallable, Category = "Powerups|Catalog")
	void RefreshPowerupCatalog();

	UFUNCTION(BlueprintPure, Category = "Powerups|Catalog")
	TArray<URRS_RewardDefinition*> GetAllPowerUps() const;

	UFUNCTION(BlueprintPure, Category = "Powerups|Catalog")
	bool HasLoadedPowerups() const { return !AllPowerUps.IsEmpty(); }

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	TArray<URRS_RewardDefinition*> GenerateChoices(
		const TArray<URRS_RewardDefinition*>& PowerupPool,
		URRS_RewardComponent* PowerupComponent,
		int32 NumChoices);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	TArray<URRS_RewardDefinition*> GenerateChoicesFromCatalog(
		URRS_RewardComponent* PowerupComponent,
		int32 NumChoices);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	int32 GenerateOffer(
		const TArray<URRS_RewardDefinition*>& PowerupPool,
		URRS_RewardComponent* PowerupComponent,
		int32 NumChoices);

	UFUNCTION(BlueprintCallable, Category = "Powerups|Run")
	int32 GenerateOfferFromCatalog(
		URRS_RewardComponent* PowerupComponent,
		int32 NumChoices);


	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	bool IsRunInitialized() const { return bRunInitialized; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	int32 GetRunSeed() const { return RunSeed; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	int32 GetRunRollCount() const { return RunRollCount; }

	UFUNCTION(BlueprintPure, Category = "Powerups|Run")
	const TArray<FRRS_RewardRarityPityCounter>& GetRarityPityCounters() const { return RarityPityCounters; }

	FRandomStream& GetRunRandomStream() { return RunRandomStream; }

private:
	void EnsureRunInitialized();
	void EnsureGenerator();
	void EnsureCatalogReady();

	UFUNCTION()
	void HandleCatalogLoaded();
	int32 MakeRandomSeed() const;
	FRRS_RewardGenerationContext BuildGenerationContext(const URRS_RewardComponent* PowerupComponent) const;
	void UpdatePityCounters(const TArray<URRS_RewardDefinition*>& OfferedChoices);
	FRRS_RewardRarityPityCounter& FindOrAddPityCounter(ERRS_RewardRarity Rarity);
	void InitializeDefaultRarityWeights();
	void InitializeDefaultPityCounters();

	UPROPERTY(EditAnywhere, Category = "Powerups|Generation")
	TArray<FRRS_RewardRarityWeightConfig> RarityWeights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URRS_RewardDefinition>> AllPowerUps;

	UPROPERTY(Transient)
	TArray<FRRS_RewardRarityPityCounter> RarityPityCounters;

	UPROPERTY(Transient)
	TObjectPtr<URRS_RewardGenerator> Generator;

	FRandomStream RunRandomStream;

	UPROPERTY(Transient)
	int32 RunSeed = 0;

	UPROPERTY(Transient)
	int32 RunRollCount = 0;

	UPROPERTY(Transient)
	int32 CurrentFloor = 1;

	UPROPERTY(Transient)
	int32 CurrentZone = 1;

	UPROPERTY(Transient)
	float LuckModifier = 1.f;

	UPROPERTY(Transient)
	bool bRunInitialized = false;

	TArray<FPrimaryAssetId> PendingCatalogIds;
	TSharedPtr<struct FStreamableHandle> CatalogLoadHandle;
	bool bCatalogLoadInProgress = false;
};
