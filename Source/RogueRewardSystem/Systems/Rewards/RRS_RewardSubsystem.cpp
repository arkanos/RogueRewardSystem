// © at0mic Games

#include "RRS_RewardSubsystem.h"

#include "RRS_RewardDefinition.h"
#include "RRS_RewardComponent.h"
#include "RRS_RewardGenerator.h"
#include "RRS_Settings.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Misc/DateTime.h"

void URRS_RewardSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	InitializeDefaultRarityWeights();
	InitializeDefaultPityCounters();
	EnsureGenerator();
	RefreshPowerupCatalog();
}

void URRS_RewardSubsystem::Deinitialize()
{
	if (CatalogLoadHandle.IsValid())
	{
		CatalogLoadHandle->CancelHandle();
		CatalogLoadHandle.Reset();
	}

	AllPowerUps.Reset();
	Generator = nullptr;
	Super::Deinitialize();
}

void URRS_RewardSubsystem::StartRun(int32 Seed)
{
	RunSeed = Seed;
	RunRollCount = 0;
	CurrentFloor = 1;
	CurrentZone = 1;
	LuckModifier = 1.f;
	bRunInitialized = true;
	RunRandomStream.Initialize(RunSeed);
	InitializeDefaultPityCounters();
}

void URRS_RewardSubsystem::StartRunFromRandomSeed()
{
	StartRun(MakeRandomSeed());
}

void URRS_RewardSubsystem::SetCurrentFloor(int32 Floor)
{
	CurrentFloor = FMath::Max(Floor, 1);
}

void URRS_RewardSubsystem::SetCurrentZone(int32 Zone)
{
	CurrentZone = FMath::Max(Zone, 1);
}

void URRS_RewardSubsystem::SetLuckModifier(float InLuckModifier)
{
	LuckModifier = FMath::Max(InLuckModifier, 0.f);
}

void URRS_RewardSubsystem::RefreshPowerupCatalog()
{
	if (bCatalogLoadInProgress)
	{
		return;
	}

	AllPowerUps.Reset();
	PendingCatalogIds.Reset();

	UAssetManager& AssetManager = UAssetManager::Get();
	AssetManager.GetPrimaryAssetIdList(URRS_Settings::Get().GetPrimaryAssetType(), PendingCatalogIds);

	if (PendingCatalogIds.IsEmpty())
	{
		OnPowerupCatalogReady.Broadcast();
		return;
	}

	bCatalogLoadInProgress = true;
	CatalogLoadHandle = AssetManager.LoadPrimaryAssets(
		PendingCatalogIds,
		TArray<FName>(),
		FStreamableDelegate::CreateUObject(this, &ThisClass::HandleCatalogLoaded));

	if (!CatalogLoadHandle.IsValid() || CatalogLoadHandle->HasLoadCompleted())
	{
		HandleCatalogLoaded();
	}
}

void URRS_RewardSubsystem::HandleCatalogLoaded()
{
	if (!bCatalogLoadInProgress && !AllPowerUps.IsEmpty())
	{
		return;
	}

	UAssetManager& AssetManager = UAssetManager::Get();
	AllPowerUps.Reset();
	for (const FPrimaryAssetId& PowerupId : PendingCatalogIds)
	{
		URRS_RewardDefinition* Powerup = AssetManager.GetPrimaryAssetObject<URRS_RewardDefinition>(PowerupId);
		if (IsValid(Powerup) && Powerup->PowerUpTag.IsValid())
		{
			AllPowerUps.Add(Powerup);
		}
	}

	bCatalogLoadInProgress = false;
	CatalogLoadHandle.Reset();
	PendingCatalogIds.Reset();
	OnPowerupCatalogReady.Broadcast();
}

void URRS_RewardSubsystem::EnsureCatalogReady()
{
	if (!AllPowerUps.IsEmpty())
	{
		return;
	}

	if (!bCatalogLoadInProgress)
	{
		RefreshPowerupCatalog();
	}

	if (CatalogLoadHandle.IsValid())
	{
		CatalogLoadHandle->WaitUntilComplete();
	}
}

TArray<URRS_RewardDefinition*> URRS_RewardSubsystem::GetAllPowerUps() const
{
	TArray<URRS_RewardDefinition*> Result;
	Result.Reserve(AllPowerUps.Num());

	for (URRS_RewardDefinition* Powerup : AllPowerUps)
	{
		if (IsValid(Powerup))
		{
			Result.Add(Powerup);
		}
	}

	return Result;
}

TArray<URRS_RewardDefinition*> URRS_RewardSubsystem::GenerateChoices(
	const TArray<URRS_RewardDefinition*>& PowerupPool,
	URRS_RewardComponent* PowerupComponent,
	int32 NumChoices)
{
	EnsureRunInitialized();
	EnsureGenerator();

	AActor* Owner = PowerupComponent ? PowerupComponent->GetOwner() : nullptr;
	if (!Generator || !Owner || !Owner->HasAuthority())
	{
		return TArray<URRS_RewardDefinition*>();
	}

	TArray<URRS_RewardDefinition*> Choices = Generator->GenerateChoices(
		PowerupPool,
		PowerupComponent->GetOwnedPowerUps(),
		BuildGenerationContext(PowerupComponent),
		NumChoices,
		RunRandomStream,
		URRS_Settings::Get().bRestrictOfferToSingleType);

	if (Choices.IsEmpty())
	{
		return Choices;
	}

	++RunRollCount;
	UpdatePityCounters(Choices);
	return Choices;
}

TArray<URRS_RewardDefinition*> URRS_RewardSubsystem::GenerateChoicesFromCatalog(URRS_RewardComponent* PowerupComponent, int32 NumChoices)
{
	EnsureCatalogReady();

	return GenerateChoices(GetAllPowerUps(), PowerupComponent, NumChoices);
}

int32 URRS_RewardSubsystem::GenerateOffer(const TArray<URRS_RewardDefinition*>& PowerupPool, URRS_RewardComponent* PowerupComponent, int32 NumChoices)
{
	if (!PowerupComponent)
	{
		return INDEX_NONE;
	}

	TArray<URRS_RewardDefinition*> Choices = GenerateChoices(PowerupPool, PowerupComponent, NumChoices);
	return PowerupComponent->CreatePowerupOffer(Choices);
}

int32 URRS_RewardSubsystem::GenerateOfferFromCatalog(URRS_RewardComponent* PowerupComponent, int32 NumChoices)
{
	if (!PowerupComponent)
	{
		return INDEX_NONE;
	}

	TArray<URRS_RewardDefinition*> Choices = GenerateChoicesFromCatalog(PowerupComponent, NumChoices);
	return PowerupComponent->CreatePowerupOffer(Choices);
}


void URRS_RewardSubsystem::EnsureRunInitialized()
{
	if (!bRunInitialized)
	{
		StartRunFromRandomSeed();
	}
}

void URRS_RewardSubsystem::EnsureGenerator()
{
	if (!Generator)
	{
		Generator = NewObject<URRS_RewardGenerator>(this);
	}
}

int32 URRS_RewardSubsystem::MakeRandomSeed() const
{
	const int64 Timestamp = FDateTime::UtcNow().GetTicks();
	return HashCombineFast(GetTypeHash(Timestamp), FMath::Rand());
}

FRRS_RewardGenerationContext URRS_RewardSubsystem::BuildGenerationContext(const URRS_RewardComponent* PowerupComponent) const
{
	FRRS_RewardGenerationContext Context;
	Context.CurrentFloor = CurrentFloor;
	Context.CurrentZone = CurrentZone;
	Context.LuckModifier = LuckModifier;
	Context.RunSeed = RunSeed;
	Context.RunRollCount = RunRollCount;
	Context.RarityWeights = RarityWeights;
	Context.RarityPityCounters = RarityPityCounters;

	if (PowerupComponent)
	{
		Context.OwnedTags = PowerupComponent->GetOwnedPowerUps().BuildOwnedTagContainer();
	}

	return Context;
}

void URRS_RewardSubsystem::UpdatePityCounters(const TArray<URRS_RewardDefinition*>& OfferedChoices)
{
	TSet<ERRS_RewardRarity> SeenRarities;
	for (const URRS_RewardDefinition* Choice : OfferedChoices)
	{
		if (IsValid(Choice))
		{
			SeenRarities.Add(Choice->Rarity);
		}
	}

	for (FRRS_RewardRarityPityCounter& Counter : RarityPityCounters)
	{
		if (SeenRarities.Contains(Counter.Rarity))
		{
			Counter.OffersSinceSeen = 0;
		}
		else
		{
			++Counter.OffersSinceSeen;
		}
	}
}

FRRS_RewardRarityPityCounter& URRS_RewardSubsystem::FindOrAddPityCounter(ERRS_RewardRarity Rarity)
{
	if (FRRS_RewardRarityPityCounter* Found = RarityPityCounters.FindByPredicate([Rarity](const FRRS_RewardRarityPityCounter& Counter)
	{
		return Counter.Rarity == Rarity;
	}))
	{
		return *Found;
	}

	FRRS_RewardRarityPityCounter& NewCounter = RarityPityCounters.AddDefaulted_GetRef();
	NewCounter.Rarity = Rarity;
	return NewCounter;
}

void URRS_RewardSubsystem::InitializeDefaultRarityWeights()
{
	if (!RarityWeights.IsEmpty())
	{
		return;
	}

	auto AddRarityConfig = [this](ERRS_RewardRarity Rarity, float WeightMultiplier, int32 PityAfterOffers, float PityWeightMultiplier)
	{
		FRRS_RewardRarityWeightConfig& Config = RarityWeights.AddDefaulted_GetRef();
		Config.Rarity = Rarity;
		Config.WeightMultiplier = WeightMultiplier;
		Config.PityAfterOffers = PityAfterOffers;
		Config.PityWeightMultiplier = PityWeightMultiplier;
	};

	AddRarityConfig(ERRS_RewardRarity::Common, 1.f, 0, 1.f);
	AddRarityConfig(ERRS_RewardRarity::Uncommon, 0.75f, 0, 1.f);
	AddRarityConfig(ERRS_RewardRarity::Rare, 0.35f, 4, 2.f);
	AddRarityConfig(ERRS_RewardRarity::Epic, 0.12f, 8, 3.f);
	AddRarityConfig(ERRS_RewardRarity::Legendary, 0.04f, 12, 5.f);
}

void URRS_RewardSubsystem::InitializeDefaultPityCounters()
{
	FindOrAddPityCounter(ERRS_RewardRarity::Common);
	FindOrAddPityCounter(ERRS_RewardRarity::Uncommon);
	FindOrAddPityCounter(ERRS_RewardRarity::Rare);
	FindOrAddPityCounter(ERRS_RewardRarity::Epic);
	FindOrAddPityCounter(ERRS_RewardRarity::Legendary);
}


