# RogueRewardSystem — documentation

Index for the deep-dive docs of `Plugins/RogueRewardSystem` (Unreal Engine 5.8 runtime module).

| Doc | Use it when you want to |
|---|---|
| [Rewards.md](Rewards.md) | Understand the reward asset, ownership/offer serializers, and `URRS_RewardComponent` (granting, stacking, replication, choice RPC) |
| [Generation.md](Generation.md) | Understand the catalog, run seed, rarity weights, pity, and the selection algorithm |
| [UI.md](UI.md) | Wire up the selection screen and reward cards, or extend the input-aware widget bases |
| [Settings.md](Settings.md) | Configure the primary asset type and single-type offers |
| [Review.md](Review.md) | Audit the plugin: known defects, risks and suggested fixes |

## Conventions used in these docs

- Paths are relative to the repository root unless stated otherwise.
- Code snippets are minimal examples, not copies of production code — check the referenced files for the live version.
- Members are quoted with their C++ names; Blueprint names equal them unless a `Category`/`DisplayName` says otherwise.

## The pieces at a glance

```
                        author-time                         runtime (authority)                  runtime (owner client)
   ┌───────────────────────────┐       ┌──────────────────────────────────────────┐       ┌────────────────────────┐
   │ URRS_RewardDefinition     │       │ URRS_RewardSubsystem                     │       │ URRS_RewardComponent   │
   │  PowerUpTag, Rarity,      │──────►│  StartRun(seed)                          │       │  OwnedPowerUps (repl)  │
   │  MaxStacks, weights,      │       │  RefreshPowerupCatalog()  ──► AssetMgr   │       │  CurrentOffer  (repl)  │
   │  GrantedEffects/Abilities │       │  GenerateOffer*() ──► URRS_RewardGenerator│──────►│  AcquirePowerUp*()     │
   └───────────────────────────┘       └──────────────────┬───────────────────────┘       │  RequestPowerupChoice()│
                                                          │ CreatePowerupOffer(Choices)    └───────────┬────────────┘
                                                          ▼                                            │ Server RPC
                                            ┌───────────────────────────────┐                           ▼
                                            │ URRS_RewardSelectionWidget    │             UAbilitySystemComponent
                                            │  ──► URRS_RewardCardWidget    │             (effects + abilities)
                                            └───────────────────────────────┘
```

Data flow in one sentence: authored definitions are collected by the Asset Manager, the subsystem rolls an offer with
the run RNG and pity state, the component replicates that offer to its owner, the selection widget reads it and sends
a choice back through a validated server RPC, and the component applies the granted effects/abilities to the owner's
ability system.

## Ownership boundaries

| Layer | Knows about | Must not |
|---|---|---|
| `URRS_RewardDefinition` | Its own tags, rarity, weights and grant lists | Know about a specific run, player or widget |
| `URRS_RewardSubsystem` | Catalog, run seed, RNG, rarity weights, pity | Touch a specific pawn's ability system |
| `URRS_RewardComponent` | One owner's owned tags, offer and grants | Roll randomness (it receives finished choices) |
| `URRS_RewardSelectionWidget` | Presentation and input | Mutate ownership directly |

## Where to start reading

- New to the plugin: [Rewards.md](Rewards.md) → [Generation.md](Generation.md) → [UI.md](UI.md).
- Reviewing it or fixing a bug: [Review.md](Review.md) first; it links back to the relevant sections.
