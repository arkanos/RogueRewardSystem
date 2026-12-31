# Rewards — definitions, ownership and grants

Source: `Source/RogueRewardSystem/Systems/Rewards/`.
Header: `RRS_RewardTypes.h`, `RRS_RewardDefinition.h`, `RRS_RewardComponent.h`.

This document covers what a reward *is* (the data asset), how ownership and offers are stored so they replicate
cheaply, and how `URRS_RewardComponent` turns a definition into effects and abilities on the owning pawn.

## `URRS_RewardDefinition` (data asset)

A `UPrimaryDataAsset`, so it participates in the Asset Manager catalog. Its identity for the catalog is
`FPrimaryAssetId(PrimaryAssetType, GetFName())`, where the type comes from [Settings](Settings.md).

| Property | Type | Purpose |
|---|---|---|
| `PowerUpTag` | `FGameplayTag` | **Required.** Identity of the reward. Ownership is keyed on this tag, and it must be unique per definition. Its direct parent is the type used by `bRestrictOfferToSingleType`, which allows at most one card of that type per offer (see [Generation.md](Generation.md#single-type-offers)) |
| `Name` | `FText` | Card title |
| `Description` | `FText` | Card body |
| `Icon` | `UTexture2D*` | Card icon (optional) |
| `Rarity` | `ERRS_RewardRarity` | Drives the card style and the rarity weight multiplier |
| `SelectionWeight` | `float` | Base weight in the roll (default `1`) |
| `SelectionWeightByFloor` | `UCurveFloat*` | Optional curve multiplied by the base weight, evaluated at the context's `CurrentFloor` |
| `MaxStacks` | `int32` | How many times the reward can be owned. `<= 0` means unlimited |
| `GrantedEffects` | `TArray<FRRS_RewardEffectGrantConfig>` | Gameplay effects applied per acquired stack |
| `GrantedAbilities` | `TArray<TSubclassOf<UGameplayAbility>>` | Abilities granted on the first stack |
| `RequiredTags` | `FGameplayTagContainer` | The owner must already own all of these |
| `ExcludedTags` | `FGameplayTagContainer` | The owner must own none of these |

Rarity enum: `Common`, `Uncommon`, `Rare`, `Epic`, `Legendary`.

### `FRRS_RewardEffectGrantConfig`

| Field | Purpose |
|---|---|
| `EffectClass` | The `UGameplayEffect` to apply |
| `Level` | Effect level passed to `MakeOutgoingSpec` (default `1`) |
| `SetByCallerMagnitudes` | `FGameplayTag → float` values written onto the spec with `SetSetByCallerMagnitude` |

The effect is applied with `AddSourceObject(PowerUp)` so executions and UI can resolve the granting definition.

## Replicated state on the component

Ownership and the current offer live in two fast-array serializers. Replication is delta-based and per-item, so only
changed entries travel.

### `FRRS_OwnedRewardList` / `FRRS_OwnedReward`

| Field | Replicated | Purpose |
|---|---|---|
| `PowerUpTag` | yes | Which reward this entry represents |
| `CurrentStacks` | yes | How many stacks the owner has |
| `ActiveEffectHandles` | no (`NotReplicated`) | Handles of applied effects, kept locally on the authority so they can be removed later |
| `GrantedAbilityHandles` | no (`NotReplicated`) | Same for granted abilities |

Helpers: `Find(Tag)`, `GetStacks(Tag)`, `AddStacks(Tag, Delta)`, `BuildOwnedTagContainer()`, `Reset()`.
`BuildOwnedTagContainer()` returns the set of owned tags with `CurrentStacks > 0` and feeds `RequiredTags` /
`ExcludedTags` eligibility checks.

Any replicated add/change/remove calls `URRS_RewardComponent::HandleOwnedPowerUpsReplicated()`, which broadcasts
`OnPowerupsChanged`.

### `FRRS_RewardOfferList` / `FRRS_RewardOfferItem`

| Field | Replicated | Purpose |
|---|---|---|
| `ChoiceIndex` | yes | Index the client sends back when choosing |
| `PowerUp` | yes (`TObjectPtr`) | The offered definition |
| `PowerUpTag` | yes | Convenience tag |

Helpers: `SetChoices(Choices)`, `GetChoiceAt(Index)`, `GetChoices()`, `Reset()`.

Replicated changes broadcast `OnPowerupOfferChanged`.

## `URRS_RewardComponent`

An `UActorComponent`, replicated by default, tick disabled. It is intended to sit on the player pawn.

### Properties and events

| Member | Kind | Notes |
|---|---|---|
| `OnPowerupAcquired` | `FRRS_OnRewardAcquired` | `(PowerUp, NewStacks, AddedStacks)` — broadcast on the authority that granted it |
| `OnPowerupsChanged` | `FRRS_OnRewardsChanged` | Broadcast whenever the owned list changes |
| `OnPowerupOfferChanged` | `FRRS_OnRewardOfferChanged` | `(OfferId)`; broadcast on offer create/clear and after offer replication |

### Lifecycle

- `BeginPlay` re-attaches the serializer owners and calls `ResolveAbilitySystemComponent()`.
- `ResolveAbilitySystemComponent()` casts the owner to `IAbilitySystemInterface` and caches `ASC`. It is also retried
  on demand by acquisition and clearing, so an ASC that appears after `BeginPlay` is still picked up.

### Acquisition

```
AcquirePowerUp(PowerUp)              → AcquirePowerUpStacks(PowerUp, 1)
AcquirePowerUpStacks(PowerUp, N)     → authority only, clamps to MaxStacks, applies per stack
```

`AcquirePowerUpStacks` requires authority, a valid definition with a valid `PowerUpTag`, and a
resolved `ASC`. For each stack below the cap it:

1. adds a stack through `OwnedPowerUps.AddStacks(Tag)`,
2. applies every entry in `GrantedEffects`,
3. grants `GrantedAbilities` **only on the first stack**,
4. broadcasts `OnPowerupAcquired` (`AddedStacks` is the number actually applied, after the `MaxStacks` clamp) and `OnPowerupsChanged` if anything was applied.

The return value is whether at least one stack was applied.

`ClearPowerUps()` always resets the owned list, clears the current offer and broadcasts `OnPowerupsChanged`. Effect
and ability removal runs only when an ability system can be resolved.

`RemovePowerUpStacks(PowerUp, N)` is the single-reward inverse. It is authority-only. Each removed stack drops the
effect handles recorded for that stack. Granted abilities stay until the stack count reaches zero, then they are
cleared and the owned entry is removed. It broadcasts `OnPowerupsChanged`.

### Offers and choices

| Function | Authority | Behavior |
|---|---|---|
| `CreatePowerupOffer(Choices)` | required | Filters invalid definitions, assigns a random `CurrentOfferId` other than `INDEX_NONE` and the previous id, stores the choices, broadcasts `OnPowerupOfferChanged`, returns the id (or `INDEX_NONE` if nothing valid) |
| `ClearCurrentOffer()` | required | Resets id and list, broadcasts |
| `RequestPowerupChoice(OfferId, ChoiceIndex, PowerUpTag)` | any | Authority → selects by tag, then by index, and returns whether it was applied. Client → sends `ServerRequestPowerupChoice` and returns `false` (dispatched, not accepted) |
| `ServerRequestPowerupChoice` | `Server, Reliable, WithValidation` | Applies the selection on the server |
| `HasActiveOffer()` | any | `CurrentOfferId != INDEX_NONE && CurrentOffer.Items.Num() > 0` |
| `GetCurrentOfferChoices()` | any | The replicated offer's definitions |

Validation (`ServerRequestPowerupChoice_Validate`) accepts a stale offer id. A current id requires a matching
`PowerUpTag` or a definition at `ChoiceIndex`. `SelectOfferedPowerup` resolves the tag first and falls back to the
index, then re-checks authority and the id, acquires the chosen definition, and clears the offer on success.

Replication conditions:

```cpp
DOREPLIFETIME_CONDITION(URRS_RewardComponent, OwnedPowerUps, COND_OwnerOnly);
DOREPLIFETIME_CONDITION(URRS_RewardComponent, CurrentOfferId, COND_OwnerOnly);
DOREPLIFETIME_CONDITION(URRS_RewardComponent, CurrentOffer, COND_OwnerOnly);
```

`OnRep_CurrentOfferId` broadcasts `OnPowerupOfferChanged` only when the id is a clear (`INDEX_NONE`) or the offer
list already has items. If the id arrives first, the list's `PostReplicatedAdd` broadcasts once the choices are
present.

## Granting to GAS

`ApplyGrantedEffects` builds a context per configured effect, writes the `SetByCallerMagnitudes`, applies the spec to
self, and records the returned `FActiveGameplayEffectHandle`. `GrantAbilities` gives each ability class at level 1 and
records the `FGameplayAbilitySpecHandle`. `RemoveGrantedEffectsAndAbilities` is the inverse and is only called from
`ClearPowerUps`.

Because handles are `NotReplicated`, removal only ever happens on the authority. Clients see ownership through the
replicated list and re-render from it; they do not attempt to remove effects themselves.

## Minimal wiring

```cpp
// Pawn constructor
PowerupComponent = CreateDefaultSubobject<URRS_RewardComponent>(TEXT("PowerupComponent"));

// Authority: grant a reward directly
PowerupComponent->AcquirePowerUpStacks(SomeDefinition, 2);

// Any machine: react to ownership changes
PowerupComponent->OnPowerupsChanged.AddDynamic(this, &ThisClass::RefreshPowerupHud);
```

Next: [Generation.md](Generation.md) explains how the choice list is produced in the first place.
