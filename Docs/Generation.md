# Generation — catalog, run state and the roll

Source: `Source/RogueRewardSystem/Systems/Rewards/RRS_RewardSubsystem.*` and `RRS_RewardGenerator.*`.

The subsystem is the authoritative brain of a run: it owns the catalog, the run seed, the random stream, the rarity
weight table and the pity counters. The generator is a plain `UObject` holding the pure selection algorithm.

## `URRS_RewardSubsystem` (game instance subsystem)

| Member | Kind | Purpose |
|---|---|---|
| `StartRun(Seed)` | BlueprintCallable | Sets the seed, resets the roll counter, re-initializes the random stream and the pity counters |
| `StartRunFromRandomSeed()` | BlueprintCallable | Picks a seed from the clock and calls `StartRun` |
| `RefreshPowerupCatalog()` | BlueprintCallable | Rebuilds `AllPowerUps` from the Asset Manager |
| `GetAllPowerUps()` | BlueprintPure | Valid entries of the catalog |
| `HasLoadedPowerups()` | BlueprintPure | Whether the catalog is non-empty |
| `GenerateChoices(Pool, Component, N)` | BlueprintCallable | Rolls `N` choices from an explicit pool (see algorithm) |
| `GenerateChoicesFromCatalog(Component, N)` | BlueprintCallable | Same, using the catalog (refreshing it if empty) |
| `GenerateOffer(Pool, Component, N)` | BlueprintCallable | `GenerateChoices` → `Component->CreatePowerupOffer`, returns the offer id |
| `GenerateOfferFromCatalog(Component, N)` | BlueprintCallable | Same, from the catalog |
| `IsRunInitialized()` | BlueprintPure | Whether `StartRun` has run |
| `GetRunSeed()` / `GetRunRollCount()` | BlueprintPure | Reproducibility hooks (seed + number of rolls so far) |
| `GetRarityPityCounters()` | BlueprintPure | Current pity state |
| `GetRunRandomStream()` | C++ | The active `FRandomStream` |

### Catalog

`RefreshPowerupCatalog()` asks the Asset Manager for every primary asset of the configured type and loads them
asynchronously. `Initialize` starts that load and does not wait. `OnPowerupCatalogReady` fires when the valid
definitions are in `AllPowerUps`. `GenerateChoicesFromCatalog` waits only if that load is still in progress. The Asset
Manager rule that makes those assets discoverable is described in [Settings.md](Settings.md).

### Run initialization

`EnsureRunInitialized()` (private) starts a random-seed run the first time a generate call happens, so calling
`GenerateOffer*` without an explicit `StartRun` still works — it just is not deterministic.

`MakeRandomSeed()` combines the UTC timestamp with `FMath::Rand()`.

## `FRRS_RewardGenerationContext`

The snapshot of run state handed to the generator:

| Field | Populated by | Notes |
|---|---|---|
| `CurrentFloor` | `SetCurrentFloor` | Used by `SelectionWeightByFloor`. Defaults to `1`; `StartRun` resets it |
| `CurrentZone` | `SetCurrentZone` | Available to callers that read the context. Defaults to `1`; `StartRun` resets it |
| `LuckModifier` | `SetLuckModifier` | Multiplies every weight. Defaults to `1`; values below `0` are clamped |
| `OwnedTags` | `BuildGenerationContext` | Built from the component's owned list |
| `RunSeed` | `BuildGenerationContext` | From the run |
| `RunRollCount` | `BuildGenerationContext` | Incremented per roll |
| `RarityWeights` | `BuildGenerationContext` | Copy of the subsystem's table |
| `RarityPityCounters` | `BuildGenerationContext` | Copy of the subsystem's counters |

`BuildGenerationContext` copies the subsystem's floor, zone, and luck into the context. Call `SetCurrentFloor`,
`SetCurrentZone`, and `SetLuckModifier` when the run progresses. `StartRun` resets floor and zone to `1` and luck to `1`.

## Rarity weights and pity

Defaults installed by `InitializeDefaultRarityWeights()` when the table is empty:

| Rarity | `WeightMultiplier` | `PityAfterOffers` | `PityWeightMultiplier` |
|---|---|---|---|
| Common | 1.0 | 0 (off) | 1.0 |
| Uncommon | 0.75 | 0 (off) | 1.0 |
| Rare | 0.35 | 4 | 2.0 |
| Epic | 0.12 | 8 | 3.0 |
| Legendary | 0.04 | 12 | 5.0 |

`FRRS_RewardRarityWeightConfig` is per rarity: a base weight multiplier plus an optional pity rule. When
`PityAfterOffers > 0` and the rarity has not appeared in an offer for at least that many rolls, the rarity's weight is
multiplied by `PityWeightMultiplier`.

`FRRS_RewardRarityPityCounter` tracks `OffersSinceSeen` per rarity. `UpdatePityCounters(OfferedChoices)` **resets** a
rarity to `0` when it appears in the offered set and **increments** every other rarity. This is intentional: pity
responds to what was *shown*, not what was picked. Passing on a legendary still resets its pity.

## Roll algorithm

`URRS_RewardSubsystem::GenerateChoices(Pool, Component, NumChoices)`:

1. `EnsureRunInitialized()` and `EnsureGenerator()`.
2. Bail with an empty array if there is no generator, no component, or the component owner has no authority. Clients must not advance the run stream.
3. `Generator->GenerateChoices(...)`, passing `URRS_Settings::Get().bRestrictOfferToSingleType`.
4. If the result is empty, return it without changing `RunRollCount` or pity.
5. Otherwise `++RunRollCount`, `UpdatePityCounters(choices)`, and return the choices.

`URRS_RewardGenerator::GenerateChoices`:

1. Build the candidate pool: every pool entry that is valid and passes `IsEligible`.
2. Return empty if nothing is eligible.
3. Clamp `NumChoices` to `[1, pool size]`.
4. Repeatedly `PickWeighted` a candidate and remove it from the pool. If `bRestrictOfferToSingleType` is set, also remove every remaining candidate of that type (see below).

### Single-type offers

Controlled by `bRestrictOfferToSingleType` on [URRS_Settings](Settings.md). Lumina turns it on in `Config/DefaultGame.ini`.

A reward's type is the direct parent of `PowerUpTag`. `Powerup.Attack.5` and `Powerup.Attack.10` are both type `Powerup.Attack`. A tag with no parent is its own type.

When the option is on, each type appears on at most one card in an offer, whatever `NumChoices` is. The requested count is not a threshold. If fewer eligible types exist than requested cards, the offer is shorter rather than repeating a type. The next offer may use those types again.

### Eligibility (`IsEligible`)

A definition is eligible when:

- it is valid and has a valid `PowerUpTag`,
- `MaxStacks <= 0` (unlimited) or the owner is below `MaxStacks`,
- the owner's owned tag container `HasAll(RequiredTags)`,
- the owner's owned tag container does **not** `HasAny(ExcludedTags)`.

### Weight (`CalculateSelectionWeight`)

```
weight = max(SelectionWeight, 0)
if SelectionWeightByFloor: weight *= max(curve(CurrentFloor), 0)
if rarity config found:     weight *= max(WeightMultiplier, 0)
                            if pity threshold met: weight *= max(PityWeightMultiplier, 0)
weight *= max(LuckModifier, 0)
```

### `PickWeighted`

Caches each candidate's weight once, sums that cache, rolls `FRandRange(0, TotalWeight)`, and walks the cached
weights. Returns `nullptr` when the total weight is zero. If the roll overshoots from floating point, it falls back
to the last entry with a positive weight.

## Determinism

The stream is seeded once per run. Because `RunRollCount` and the pity counters are part of the flow, replaying a run from the same seed
with the same call sequence (same pools, same number of choices per roll, same component state) reproduces the same
offers. `GenerateChoices` returns empty unless the component owner has authority, so a client call does not advance
the run stream.

## Minimal wiring

```cpp
URRS_RewardSubsystem* Rewards = GetGameInstance()->GetSubsystem<URRS_RewardSubsystem>();

Rewards->StartRun(12345);                                       // deterministic run
const int32 OfferId = Rewards->GenerateOfferFromCatalog(PawnComp, 3);
```

Next: [UI.md](UI.md) shows the selection screen that consumes these choices.
