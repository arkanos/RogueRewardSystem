# Plugin review — findings and recommendations

Static review of `Plugins/RogueRewardSystem` (single runtime module). Nothing here was compiled or run in the editor
during this pass, so treat "breaks" as "will break once the code path is hit", not as observed runtime failures.

Scope: every `.h` / `.cpp` under `Source/`, `RogueRewardSystem.uplugin` and the module build file.

Severity key: **High** = user-visible bug or data/gameplay risk, **Medium** = design flaw with a plausible
workaround, **Low** = hygiene / ergonomics.

Finding IDs are per area: `S-*` settings, `R-*` rewards/component, `G-*` generation, `U-*` UI.

---

## Settings

### S-1 (Medium) — `RewardDefinitionContentPaths` is dead configuration

`RRS_Settings.h:25` declares `RewardDefinitionContentPaths` and `RRS_Settings.cpp:7` seeds it, but no plugin code reads
it. The catalog is built exclusively from the Asset Manager primary asset list
(`RRS_RewardSubsystem.cpp:50-51`). A designer who sets the folder here and not in the Asset Manager scan config gets an
empty catalog with no warning.

**Fix:** either use the paths (scan them and register the found definitions) or remove the property and document that
only the Asset Manager rule matters.

### S-2 (Low) — Primary asset ids can collide

`RRS_RewardDefinition::GetPrimaryAssetId()` (`RRS_RewardDefinition.cpp:7-10`) uses `GetFName()`, so two definitions
with the same asset name in different folders resolve to the same id. Give rewards unique asset names, or include a
folder-derived discriminator.

### S-3 (Low) — Constructor default points at an example folder

`RRS_Settings.cpp:7` seeds `RewardDefinitionContentPaths` with a hard-coded path that may not exist in a fresh project.
Harmless while S-1 stands, but it implies configuration that does nothing.

---

## Rewards and component

### R-1 (High) — Ownership replicates to everyone

`GetLifetimeReplicatedProps` (`RRS_RewardComponent.cpp:33-35`) replicates `OwnedPowerUps` to all clients while the
offer is `COND_OwnerOnly`. Every client therefore receives every player's owned tags and stack counts. For a co-op or
competitive build that is an information leak, and it is avoidable at no cost.

**Fix:** `DOREPLIFETIME_CONDITION(URRS_RewardComponent, OwnedPowerUps, COND_OwnerOnly)` unless broadcasting ownership is
an explicit design choice (e.g. spectator/scoreboard needs).

### R-2 (High) — `OnPowerupAcquired` reports the requested stack count, not the applied one

`AcquirePowerUpStacks` broadcasts `OnPowerupAcquired.Broadcast(PowerUp, NewStacks, StackCount)`
(`RRS_RewardComponent.cpp:115`) where `StackCount` is the requested amount. When the request is clamped by `MaxStacks`
(or the loop breaks early), the event over-reports. Any UI or stat listener that sums `AddedStacks` will drift from the
real total.

**Fix:** count applied stacks in the loop and broadcast that.

### R-3 (Medium) — No way to remove a single stack

Granted effects/abilities are only ever removed by `ClearPowerUps` (`RRS_RewardComponent.cpp:220-246`). There is no
`RemovePowerUpStacks`, so a "lose one upgrade" event cannot be modelled without clearing everything and re-granting the
rest. `FRRS_OwnedRewardList` also only grows.

**Fix:** add a removal path that decrements stacks, removes the effects applied for that stack (or rebuilds the effect
handles for the remaining count) and clears abilities when the count reaches zero.

### R-4 (Medium) — `ClearPowerUps` can leave ownership data behind

`ClearPowerUps` returns early when no `ASC` resolves (`RRS_RewardComponent.cpp:233-236`), before resetting
`OwnedPowerUps`. If the ability system is destroyed (owner died) while the list is populated, the ownership data is
never cleared. The list is replicated, so this is a visible stale state.

**Fix:** always reset `OwnedPowerUps` and clear the offer; gate only the effect/ability removal on `ASC`.

### R-5 (Medium) — `RequestPowerupChoice` returns `true` on clients even when rejected

For a non-authority owner the function sends the RPC and returns `true` unconditionally
(`RRS_RewardComponent.cpp:182-184`). A caller using the return value as "the choice was accepted" is misled when the
server rejects a stale offer.

**Fix:** return `false`/document it as "dispatched", or have the widget wait for the replicated offer to change before
treating the choice as final.

### R-6 (Medium) — Stale-offer RPC fails validation instead of being ignored

`ServerRequestPowerupChoice_Validate` (`RRS_RewardComponent.cpp:192-195`) returns `false` when the offer id no longer
matches — a normal race when two clients (or a client and a double click) target the same offer. Validation failures
are logged and can, under strict cheat-protection settings, be treated as a client disconnect.

**Fix:** validate only structurally (non-negative index, definition present) and *ignore* stale ids inside
`SelectOfferedPowerup`, which already re-checks `OfferId != CurrentOfferId`.

### R-7 (Low) — Offer ids are reused

`NextOfferId` wraps from `INDEX_NONE` back to `1` (`RRS_RewardComponent.cpp:146-149`). After enough offers a new offer
can reuse an old id, so a very late RPC for the old offer can validate against the new one.

**Fix:** use a random or much wider id space, or include the owning component's identity in the validation.

### R-8 (Low) — `OnRep_CurrentOfferId` can fire before the offer items replicate

`OnRep_CurrentOfferId` (`RRS_RewardComponent.cpp:48-51`) broadcasts as soon as the id arrives; `CurrentOffer` is a
separate replicated property, so `HasActiveOffer()` may be `false` for that first broadcast. Consumers that show the UI
immediately (see [UI.md](UI.md)) must tolerate a second broadcast from `PostReplicatedAdd`. It works today because the
list re-broadcasts, but document it.

### R-9 (Low) — `MaxStacks <= 0` makes a reward unusable

`AcquirePowerUpStacks` rejects definitions with `MaxStacks <= 0` (`RRS_RewardComponent.cpp:79`), and eligibility does
the same (`RRS_RewardGenerator.cpp:13`). A reward that should be per-run unique but unlimited (e.g. a cosmetic) has no
obvious way to express itself. Consider treating `MaxStacks <= 0` as "unlimited" or documenting `1` as the minimum.

### R-10 (Low) — `GetStacks` has no Blueprint category

`RRS_RewardComponent.h:47-48` — add `Category = "RRS|Rewards"` for consistency with the neighbouring functions.

---

## Generation

### G-1 (High) — `CurrentFloor` is never populated, so floor-scaled weights are inert

`BuildGenerationContext` (`RRS_RewardSubsystem.cpp:170-184`) fills the seed, roll count, owned tags, rarity weights and
pity counters, but leaves `CurrentFloor` (default `1`), `CurrentZone` and `LuckModifier` at their defaults. Any asset
that sets `SelectionWeightByFloor` therefore evaluates its curve at floor 1 forever, and `LuckModifier` never scales
anything.

**Fix:** let callers supply a floor/zone/luck (a setter on the subsystem, a parameter on `GenerateChoices`, or a
`RunProgress` struct) and copy them into the context.

### G-2 (High) — Generation is not authority-gated

`GenerateChoices`, `GenerateChoicesFromCatalog`, `GenerateOffer` and `GenerateOfferFromCatalog` are
`BlueprintCallable` and mutate run state: they increment `RunRollCount` (`RRS_RewardSubsystem.cpp:103`), advance
`RunRandomStream` and rewrite pity counters. The subsystem is a `UGameInstanceSubsystem`, so a client that calls them
desyncs its own run state from the server and burns rolls on nothing (`CreatePowerupOffer` returns `INDEX_NONE` without
authority, so the client silently produces nothing).

**Fix:** return early unless `HasAuthority()`, or move the run state to a server-only subsystem and expose read-only
accessors to clients.

### G-3 (Medium) — `LuckModifier` is inert

Same root cause as G-1: `CalculateSelectionWeight` multiplies by `LuckModifier` (`RRS_RewardGenerator.cpp:73`) but
nothing ever sets it away from `1`. Either wire it to run state or remove it to avoid implying a feature that does not
exist.

### G-4 (Medium) — Pity counts offers, not pickups

`UpdatePityCounters(Choices)` (`RRS_RewardSubsystem.cpp:186-208`) resets a rarity's `OffersSinceSeen` when that rarity
*appears in an offer*, regardless of what the player picks. Being shown — but passing on — a legendary resets its pity.

**Fix:** decide the intended semantics. If pity should reward acquisition, update counters from the chosen definition
(report it back to the subsystem from the component), not from the offered set.

### G-5 (Medium) — Synchronous catalog load can hitch startup

`RefreshPowerupCatalog` loads every definition with `LoadPrimaryAssets` then `WaitUntilComplete`
(`RRS_RewardSubsystem.cpp:58-62`), and `Initialize` calls it eagerly (`RRS_RewardSubsystem.cpp:20`), so game instance
startup blocks on the whole catalog. `GenerateChoicesFromCatalog` can trigger the same load later.

**Fix:** load asynchronously and broadcast a "catalog ready" event, or defer the first load to the first generate call
with a `TSoftObjectPtr`-based pool.

### G-6 (Medium) — `PickWeighted` computes every weight twice

`PickWeighted` sums weights in one pass and re-evaluates `CalculateSelectionWeight` while walking
(`RRS_RewardGenerator.cpp:84-118`), doubling curve and config lookups. For small pools this is irrelevant; for large
ones, cache the weights in a parallel array.

### G-7 (Low) — Weighted fallback ignores the actual distribution

`PickWeighted` returns `Pool.Last()` when the roll exceeds the running total (`RRS_RewardGenerator.cpp:120`). That
happens only on floating-point overshoot, but the choice is weight-blind. Returning the last entry *with a positive
weight* would be safer.

### G-8 (Low) — `RunRollCount` counts failed rolls

`RunRollCount` increments before the pool is checked (`RRS_RewardSubsystem.cpp:103`), so an empty pool still advances
the counter. If the counter is persisted for reproducibility or shown to players, it does not equal the number of
offers generated.

---

## UI

### U-1 (Medium) — Choice indices can mismatch the offer

The client sends `ChoiceIndex` and the server resolves it inside `CurrentOffer`, which was built from the *filtered*
choice list (`SetChoices`, `RRS_RewardTypes.cpp:135-156`). The widget builds its own list from whatever it was handed
and uses that list's index (`RRS_RewardSelectionWidget.cpp:395-413`). As long as the widget is fed
`GetCurrentOfferChoices()`, the two line up; if it is fed any other array while an offer is active, the index selects a
different definition than the one displayed.

**Fix:** send the `PowerUpTag` (or the definition's primary asset id) with the choice and resolve by tag on the server,
falling back to the index only when the offer has a single entry.

### U-2 (Medium) — Two input-mode strategies fight each other

`URRS_InputAwareActivatableWidget::GetDesiredInputConfig` returns a CommonUI menu config
(`RRS_InputAwareActivatableWidget.cpp:58-61`), while `NativeOnActivated` independently calls
`SetInputMode(FInputModeUIOnly)` via `ApplyUIInputMode` (`RRS_InputAwareActivatableWidget.cpp:92-110`). Whichever runs
last wins, and the CommonUI path (activation stack, back handling) is bypassed.

**Fix:** pick one. Prefer `GetDesiredInputConfig` and drop the manual calls, or subclass `UCommonUserWidget` if the
widget is really driven outside the CommonUI stack.

### U-3 (Low) — Cursor can stay visible after close

`RestoreGameplayInputMode` always calls `SetShowMouseCursor(true)` (`RRS_InputAwareActivatableWidget.cpp:120`). Opening
and closing the selection screen can leave the mouse cursor visible during gameplay.

**Fix:** capture whether the cursor was visible/wanted on activation and restore that exact state.

### U-4 (Low) — Pause is not reference-counted

`ApplyPlayerPause` / `RestorePlayerPause` (`RRS_RewardSelectionWidget.cpp:416-446`) call `PC->SetPause` directly. If
another system also pauses the world (or legitimately wants it paused), closing this screen unpauses everything.

**Fix:** route pause through a small pause broker/counter, or only unpause when this widget was the one that paused
(already tracked by `bAppliedPlayerPause` — the gap is other systems' pauses).

### U-5 (Low) — Highlight refresh redoes material and icon work

`Refresh()` re-fetches the rarity background material (`SetBrushFromMaterial`) and the icon brush every time it runs
(`RRS_RewardCardWidget.cpp:164-184`), and it runs on every highlight change (`UpdateHighlightState`,
`RRS_RewardCardWidget.cpp:187-200`). Moving across cards rebuilds brushes needlessly.

**Fix:** cache the last-applied material/texture and skip the assignment when unchanged.

### U-6 (Low) — `ShowChoices` may activate a widget outside the CommonUI stack

`ShowChoices` calls `ActivateWidget()` (`RRS_RewardSelectionWidget.cpp:80`) but the widget may have been added with
`AddToPlayerScreen` rather than pushed onto the CommonUI activation stack. Activation then has no stack to manage, so
deactivation/back-handling is inconsistent. Decide the lifecycle (stack push/pop or plain visibility) and follow it in
both `Show*` and `Close*`.

### U-7 (Low) — Dead override

`URRS_RewardCardWidget::NativeOnInitialized` (`RRS_RewardCardWidget.cpp:18-21`) only calls `Super`. Remove it.

---

## Suggested order of work

1. **G-2, G-1** — authority-gate generation and populate the context. These two decide whether runs are fair and
   whether the weighting features do anything at all.
2. **R-1, R-2** — fix the ownership replication scope and the `AddedStacks` over-report.
3. **U-1, R-6** — make the choice resolution unambiguous (tag-based) and stop treating stale offers as validation
   failures.
4. **S-1, G-5** — make the catalog configuration honest and non-blocking.
5. **R-3, R-4, U-2, U-3** — removal path, clear robustness, and the input/cursor fixes.
6. **R-7…R-10, G-3, G-4, G-6…G-8, U-4…U-7** — hygiene and polish.

## Regression checklist after touching generation

- Same seed + same call sequence → identical offers.
- Client calling `GenerateOfferFromCatalog` does not advance the server's roll counter.
- A reward with `SelectionWeightByFloor` visibly changes frequency across floors.
- Pity: a rarity absent from several offers gains weight once its threshold is passed.
- A reward at `MaxStacks` disappears from offers and cannot be re-acquired.
- `ClearPowerUps` removes active effects and abilities and empties the owned list on the authority and every client.
- Offer shown → card clicked → ownership updated; a second click on the same card is rejected (stale id).
