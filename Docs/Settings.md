# Settings

Source: `Source/RogueRewardSystem/Settings/RRS_Settings.*`.

## `URRS_Settings`

A `UDeveloperSettings` (`Config = Game`, `DefaultConfig`) shown in **Project Settings → Rogue Reward System**. Values
are written to the project's `Config/DefaultGame.ini` under `[/Script/RogueRewardSystem.RRS_Settings]`.

| Property | Type | Default | Purpose |
|---|---|---|---|
| `PrimaryAssetType` | `FName` | `PowerUp` | Primary asset type name used by `URRS_RewardDefinition::GetPrimaryAssetId()` and by the catalog lookup. Discovery itself is the Asset Manager scan rule, not a folder list on this settings object |
| `bRestrictOfferToSingleType` | `bool` | `false` | When true, an offer contains at most one card of each type. See [Generation.md](Generation.md#single-type-offers) |

`static const URRS_Settings& Get()` returns the singleton via `GetDefault<URRS_Settings>()`.
`GetPrimaryAssetType()` wraps `PrimaryAssetType` in an `FPrimaryAssetType`.

### Relationship to the Asset Manager

`URRS_RewardDefinition` derives from `UPrimaryDataAsset` and returns
`FPrimaryAssetId(URRS_Settings::Get().GetPrimaryAssetType(), PackagePath)`. The package path is the id name, so two
rewards with the same asset name in different folders do not collide. For the plugin's catalog to find anything,
the project must declare a matching primary asset rule in the Asset Manager scan configuration — in `DefaultGame.ini`,
under `[/Script/Engine.AssetManagerSettings]`, for example:

```ini
+PrimaryAssetTypesToScan=(PrimaryAssetType="PowerUp",AssetBaseClass="/Script/RogueRewardSystem.RRS_RewardDefinition",bHasBlueprintClasses=False,bIsEditorOnly=False,Directories=((Path="/Game/Content/Rewards")),SpecificAssets=,Rules=(Priority=10,ChunkId=-1,bApplyRecursively=True,CookRule=AlwaysCook))
```

The `PrimaryAssetType` in that rule must equal the project's `PrimaryAssetType`. If it does not,
`URRS_RewardSubsystem::RefreshPowerupCatalog()` finds no ids and the catalog stays empty. There is no separate folder
list on `URRS_Settings`; the Asset Manager rule is the only discovery path.

### Reading settings in code

```cpp
const URRS_Settings& Settings = URRS_Settings::Get();
const FPrimaryAssetType Type = Settings.GetPrimaryAssetType();
```

## Where state is stored

| Kind of setting | Lives in |
|---|---|
| Asset type and `bRestrictOfferToSingleType` | Project Settings → `URRS_Settings` (`Config/DefaultGame.ini`) |
| Asset discovery rules | Asset Manager scan config (`Config/DefaultGame.ini`) |
| Rarity weights and pity thresholds | `URRS_RewardSubsystem::RarityWeights` (runtime, seeded to defaults in code) |
| Per-reward weights, rarity, caps, grants | The `URRS_RewardDefinition` asset itself |

The plugin ships no `Config/` folder of its own; all configuration is project-side.

Next: [Review.md](Review.md) lists the defects found while writing these docs.
