# RogueRewardSystem

Roguelike reward plumbing for Unreal Engine **5.8**: data-driven reward definitions, weighted offer generation with
rarity pity, GAS-backed acquisition and stacking, and a CommonUI selection screen ready for mouse and gamepad.

Internal plugin by `at0mic Games`. Not a marketplace product.

## Contents

| Area | Runtime types | Doc |
|---|---|---|
| **Rewards and ownership** | `URRS_RewardDefinition`, `URRS_RewardComponent`, `FRRS_OwnedReward(List)`, `FRRS_RewardOffer(List)` | [Docs/Rewards.md](Docs/Rewards.md) |
| **Generation** | `URRS_RewardSubsystem`, `URRS_RewardGenerator`, `FRRS_RewardGenerationContext`, `ERRS_RewardRarity` | [Docs/Generation.md](Docs/Generation.md) |
| **Selection UI** | `URRS_RewardSelectionWidget`, `URRS_RewardCardWidget`, `URRS_RewardChoiceListItem`, `URRS_InputAware*` | [Docs/UI.md](Docs/UI.md) |
| **Settings** | `URRS_Settings` | [Docs/Settings.md](Docs/Settings.md) |

Known defects and improvement ideas are tracked in [Docs/Review.md](Docs/Review.md).

## Module layout

```
Plugins/RogueRewardSystem/
├── RogueRewardSystem.uplugin
├── README.md
├── Docs/
└── Source/
    └── RogueRewardSystem/                        Runtime module
        ├── RogueRewardSystem.Build.cs
        ├── RogueRewardSystem.cpp / .h            FDefaultModuleImpl (no startup work)
        ├── Settings/
        │   └── RRS_Settings.*                    URRS_Settings (Project Settings, Config=Game)
        ├── Systems/Rewards/
        │   ├── RRS_RewardTypes.*                 Enums, grant config, fast-array lists, generation context
        │   ├── RRS_RewardDefinition.*            UPrimaryDataAsset that describes one reward
        │   ├── RRS_RewardGenerator.*             Pure weight/eligibility picking logic
        │   ├── RRS_RewardSubsystem.*             Run seed, catalog, rarity weights, pity, offer factory
        │   └── RRS_RewardComponent.*             Per-pawn ownership, acquisition, GAS grants, offer + choice RPC
        └── UI/
            ├── Common/
            │   ├── RRS_InputAwareActivatableWidget.*   Input-mode-aware activatable widget base
            │   └── RRS_InputAwareButtonWidget.*        CommonButtonBase with input-aware highlight
            └── Rewards/
                ├── RRS_RewardSelectionWidget.*   Choice screen (CommonListView of cards)
                └── RRS_RewardCardWidget.*        Single reward card + URRS_RewardChoiceListItem payload
```

## Requirements

- Unreal Engine **5.8**.
- Plugin dependencies, auto-enabled by `RogueRewardSystem.uplugin`: `GameplayAbilities`, `CommonUI`.
- Module dependencies declared in `RogueRewardSystem.Build.cs`: `Core`, `CoreUObject`, `Engine`, `InputCore`,
  `GameplayTags`, `GameplayAbilities`, `GameplayTasks`, `NetCore`, `UMG`, `Slate`, `SlateCore`, `CommonUI`,
  `CommonInput`, `DeveloperSettings`.
- An Asset Manager rule for the reward definition primary asset type, or `RefreshPowerupCatalog()` finds nothing.
  See [Docs/Settings.md](Docs/Settings.md).
- The owner of a `URRS_RewardComponent` must implement `IAbilitySystemInterface` for effects and abilities to be
  granted; ownership data itself works without an ASC.
- To use it from game code, add the module to your build file:

```csharp
PrivateDependencyModuleNames.AddRange(new string[] { "RogueRewardSystem", /* ... */ });
```

## Quick start

### 1. Author a reward

Create a `URRS_RewardDefinition` data asset (its `PowerUpTag` is mandatory) and set the display fields, rarity,
`MaxStacks`, `SelectionWeight`, and optionally `SelectionWeightByFloor`, `RequiredTags` / `ExcludedTags`, plus the
`GrantedEffects` and `GrantedAbilities` lists.

### 2. Give the pawn a component

```cpp
PowerupComponent = CreateDefaultSubobject<URRS_RewardComponent>(TEXT("PowerupComponent"));
PowerupComponent->OnPowerupAcquired.AddDynamic(this, &ThisClass::HandlePowerupAcquired);
PowerupComponent->OnPowerupOfferChanged.AddDynamic(this, &ThisClass::HandleOfferChanged);
```

### 3. Start a run and roll an offer (authority only)

```cpp
URRS_RewardSubsystem* Rewards = GetGameInstance()->GetSubsystem<URRS_RewardSubsystem>();
Rewards->StartRunFromRandomSeed();                 // or StartRun(Seed) for a reproducible run

const int32 OfferId = Rewards->GenerateOfferFromCatalog(PowerupComponent, 3); // 3 cards
```

`GenerateOfferFromCatalog` selects eligible rewards, rolls them with the run RNG, updates pity counters, and pushes
the offer into the component. The component replicates the offer to its owner.

### 4. Show and resolve the offer

```cpp
// Listening to OnPowerupOfferChanged(OfferId):
if (OfferId != INDEX_NONE && PowerupComponent->HasActiveOffer())
{
    RewardSelectionWidget->ShowCurrentOffer(PowerupComponent);
}
```

The widget calls `RequestPowerupChoice(OfferId, ChoiceIndex)` when a card is clicked. On a client that routes through
`ServerRequestPowerupChoice`, which re-validates the offer id and index before applying.

### 5. Direct grants

```cpp
PowerupComponent->AcquirePowerUp(SomeDefinition);          // one stack
PowerupComponent->AcquirePowerUpStacks(SomeDefinition, 3); // up to MaxStacks
PowerupComponent->ClearPowerUps();                         // removes granted effects + abilities
```

## Typical integration patterns

| Concern | Where it usually plugs in |
|---|---|
| Reward catalog | An Asset Manager primary asset rule covering the folder(s) that hold `URRS_RewardDefinition` assets; set the type name in Project Settings to match |
| Run lifecycle | The owner of run state (game mode, run subsystem, save system) calls `StartRun(Seed)` on run start and persists `GetRunSeed()` / `GetRunRollCount()` if runs must be reproducible |
| Offer trigger | Level-up, chest, floor clear, shop — anything with authority calls `GenerateOffer*` and lets `OnPowerupOfferChanged` open the UI |
| Selection UI | A HUD / menu widget that owns a `URRS_RewardSelectionWidget`, fed by `ShowCurrentOffer` or `ShowChoices` |
| Effects / abilities | The component grants into the owner's `UAbilitySystemComponent` (via `IAbilitySystemInterface`) and removes them on `ClearPowerUps` |

See [Docs/Generation.md](Docs/Generation.md) for the roll algorithm and [Docs/UI.md](Docs/UI.md) for the widget wiring.

## Conventions

- Every `.h` / `.cpp` starts with `// © at0mic Games`; comments and docs in English.
- `RRS_` prefixes every type; the type name is also the file name.
- One folder per concern under `Source/RogueRewardSystem/{Systems,UI}/<Area>/`.
- Assets carry the gameplay truth (`URRS_RewardDefinition`); runtime state is kept in fast-array serializers on the
  component so it replicates cheaply.
- Generation is authoritative: the subsystem owns the RNG and pity counters, the component owns ownership and grants.
- UI is data-in / delegate-out: widgets never mutate ownership directly, they call the component.

## Maintenance notes

- The `.uplugin` declares a single runtime module at `Default` loading phase; there is no editor module.
- `CanContainContent` is `true`, but the plugin ships no `Content/` folder — all assets are project-side.
- `Intermediate/` and `Binaries/` are build output and can be deleted at any time; a project clean script handles
  this project-wide.

---

© at0mic Games
