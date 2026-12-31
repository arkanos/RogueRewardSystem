# UI — selection screen, cards and input-aware bases

Source: `Source/RogueRewardSystem/UI/`.

The UI layer is deliberately dumb: it renders whatever choices it is handed and sends the picked index back through
the component. It never mutates ownership itself.

```
URRS_InputAwareActivatableWidget   (input mode + gamepad awareness)
        ▲
        │ derives
URRS_RewardSelectionWidget         (CommonListView of cards)


URRS_InputAwareButtonWidget        (CommonButtonBase + input-aware highlight)
        ▲
        │ derives
URRS_RewardCardWidget              (one reward, also an IUserObjectListEntry)
        ▲ produced for
URRS_RewardChoiceListItem          (plain UObject payload for the list view)
```

## `URRS_InputAwareActivatableWidget`

Base for activatable widgets that must swap input modes and react to the current input device. It is `Abstract`.

| Aspect | Behavior |
|---|---|
| `NativeConstruct` / `NativeDestruct` | Subscribe/unsubscribe to `UCommonInputSubsystem::OnInputMethodChangedNative` |
| `NativeOnActivated` | Applies the UI input mode and broadcasts the current input type |
| `NativeOnDeactivated` | Restores the gameplay input mode |
| `GetDesiredInputConfig` | Returns `FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture)` |
| `GetCurrentInputType` / `ShouldUseGamepadInput` | Read the local player's CommonInput type |
| Overridables | `NativeOnInputMethodChanged(NewInputType)`, `NativeOnGamepadInputActivated()`, `ApplyUIInputMode()`, `RestoreGameplayInputMode()` |

`ApplyUIInputMode` sets `FInputModeUIOnly`, focuses `NativeGetDesiredFocusTarget()` when it supports keyboard focus,
and shows the cursor. `RestoreGameplayInputMode` sets `FInputModeGameAndUI` and restores the cursor visibility captured
when the UI mode was applied.

## `URRS_InputAwareButtonWidget`

A `UCommonButtonBase` that tracks hover and focus so highlighting matches the active device: focus matters on gamepad,
hover matters on mouse.

| Member | Purpose |
|---|---|
| `SetUsingGamepadInput(bool)` | Told by the parent list whether gamepad is active |
| `IsInputHighlighted()` | `bUsingGamepadInput ? bIsFocused : bIsMouseHovered` |
| `NativeOnInputHighlightChanged()` | Override point; called whenever any of the three flags changes |

Focus and hover are observed in `NativeOnAddedToFocusPath`, `NativeOnRemovedFromFocusPath`, `NativeOnMouseEnter` and
`NativeOnMouseLeave`.

## `URRS_RewardCardWidget`

A card for a single reward. It derives from `URRS_InputAwareButtonWidget` and implements `IUserObjectListEntry`, so it
can be produced by a `UCommonListView` and receive its payload through `NativeOnListItemObjectSet`.

### Payload

`URRS_RewardChoiceListItem` (a plain `UObject`) carries `PowerUp`, `ChoiceIndex` and `CurrentStacks`. The list view
creates one per choice; the card reads it in `NativeOnListItemObjectSet`.

### Data and events

| Member | Kind | Notes |
|---|---|---|
| `SetPowerUp(PowerUp, ChoiceIndex, CurrentStacks)` | BlueprintCallable | Manual population (outside a list view) |
| `GetPowerUp()` / `GetChoiceIndex()` | BlueprintPure | Reading back the card's data |
| `GetSelectButton()` | C++ | Returns `this`, so navigation can target the card as a button |
| `OnPowerupSelected` | `FRRS_OnRewardCardSelected` | `(PowerUp, ChoiceIndex)`, fired on click |

`NativeConstruct` makes the card focusable and clickable, and sets every bound visual (`RarityBackground`, `RarityBorder`,
`IconImage`, `NameText`, `RarityText`, `DescriptionText`, `StacksText`) to `HitTestInvisible` so the entire card area
stays clickable regardless of which layer is under the pointer. `HandleClicked` broadcasts `OnPowerupSelected` when a
definition is set.

### Styling

| Group | Members |
|---|---|
| Rarity colors | `CommonColor`, `UncommonColor`, `RareColor`, `EpicColor`, `LegendaryColor` |
| Rarity backgrounds | `RarityBackgroundCommon` … `RarityBackgroundLegendary` (`UMaterialInterface`) |
| Text colors | `NameColor`, `DescriptionColor` |
| Overrides | `bApplyRarityColorOverrides`, `bApplyTextColorOverrides`, `RarityBackgroundOpacity` |
| Bound widgets | `RarityBorder`, `RarityBackground`, `IconImage`, `NameText`, `RarityText`, `DescriptionText`, `StacksText` (all `BindWidgetOptional`) |

`Refresh()` applies the palette, writes name/description/rarity text, shows the stacks line only when `MaxStacks > 1`,
sets the icon when present, and swaps the background material for the rarity. At design time it returns early when no
definition is set, so a card can be previewed in the widget editor. The stacks line is formatted as
`Stacks: {current}/{max}`.

Highlight state (`bIsHighlighted`) is driven by `IsInputHighlighted()` and re-runs `Refresh()`, which toggles the
border opacity between `RarityBackgroundOpacity` and `0`.

## `URRS_RewardSelectionWidget`

The full-screen choice screen. It derives from `URRS_InputAwareActivatableWidget`.

### Public API

| Function | Purpose |
|---|---|
| `ShowChoices(Choices, Component)` | Sets the choices, makes the widget visible, activates it, refreshes input, focuses the first card on gamepad, applies pause |
| `ShowCurrentOffer(Component)` | Convenience path: reads `Component->GetCurrentOfferChoices()` / `HasActiveOffer()` and either shows or closes |
| `SetChoices(Choices, Component)` | Stores the choices, remembers the source component and its current offer id, rebuilds the cards |
| `ClearChoices()` | Unbinds cards, clears list items and all caches |
| `CloseChoices()` | Deactivates the widget, collapses it, restores pause |
| `GetChoiceCount()` / `GetChoiceAt(Index)` | Read back the stored choices |
| `OnPowerupSelected` | `FRRS_OnRewardChoiceSelected` `(PowerUp, ChoiceIndex)` — broadcast after a card click |

### Configuration

| Property | Default | Purpose |
|---|---|---|
| `PowerupCardWidgetClass` | `URRS_RewardCardWidget` | Card class instantiated by the list view (falls back to the C++ class if unset) |
| `Title` / `Subtitle` | "Choose a Power Up" / "Select one upgrade…" | Header text |
| `bStartHidden` | `true` | Collapse on init when there are no choices |
| `bCollapseAfterSelection` | `true` | Close automatically after a card is clicked |
| `bPausePlayerWhileOpen` | `true` | Pause the local player controller while the screen is up |
| `BackdropColor` / `PanelColor` | near-black | Applied to `BackdropBorder` / `PanelBorder` in `NativePreConstruct` |
| `TitleColor` / `SubtitleColor` / `bApplyTextColorOverrides` | white / grey / `true` | Header text styling |
| Bound widgets | `BackdropBorder`, `PanelBorder`, `TitleText`, `SubtitleText`, `CardsBox` | All `BindWidgetOptional`; the cards live in `CardsBox` (a `UCommonListView`) |

### Selection flow

1. `SetChoices` stores the list, notes `SourcePowerupComponent` (weak) and `SourceOfferId`.
2. `RefreshCards` clears the list view and adds one `URRS_RewardChoiceListItem` per valid choice, embedding the
   current stack count read from the component.
3. `CardsBox->OnEntryWidgetGenerated` runs `HandleEntryWidgetGenerated`: it binds the card's `OnPowerupSelected`,
   rebuilds explicit left/right navigation between cards (sorted by `ChoiceIndex`), and focuses the first card when
   gamepad input is active.
4. `HandleCardSelected(PowerUp, ChoiceIndex)` calls `SourcePowerupComponent->RequestPowerupChoice(SourceOfferId, ChoiceIndex)`
   when a source and offer id exist, broadcasts `OnPowerupSelected`, and closes when `bCollapseAfterSelection`.

Because `RequestPowerupChoice` routes through the component, the client only needs to reach the widget; the component
validates and applies the choice on the authority. See [Rewards.md](Rewards.md#offers-and-choices).

### Input handling

- `NativeGetDesiredFocusTarget` returns the first card's select button, or the list view itself.
- `NativeOnInputMethodChanged` re-tells every card which device is active (`SetUsingGamepadInput`), so highlighting
  matches the device.
- `NativeOnGamepadInputActivated` focuses the first card.
- `ApplyPlayerPause` / `RestorePlayerPause` call `SetPause` on the owning local player controller and remember whether
  they did, so a close never unpauses something it did not pause.

## Setup checklist

1. Create a widget blueprint based on `URRS_RewardSelectionWidget`; add `BackdropBorder`, `PanelBorder`, `TitleText`,
   `SubtitleText` and a `CardsBox` (`UCommonListView`) with the expected names.
2. Create a card blueprint based on `URRS_RewardCardWidget`; add the bound widgets you want, at minimum `NameText` and
   `IconImage`. Assign it to `PowerupCardWidgetClass`.
3. In the HUD, keep a reference to the selection widget, and on the pawn's `OnPowerupOfferChanged(OfferId)` call
   `ShowCurrentOffer(Component)` when `OfferId != INDEX_NONE && Component->HasActiveOffer()`, otherwise `CloseChoices()`.
4. Verify gamepad: switching input device should move the highlight from hover to focus and focus the first card.

Next: [Settings.md](Settings.md) for the catalog configuration, or [Review.md](Review.md) for the known UI gaps.
