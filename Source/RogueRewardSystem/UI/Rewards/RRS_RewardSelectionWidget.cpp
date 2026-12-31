// © at0mic Games

#include "RRS_RewardSelectionWidget.h"

#include "CommonListView.h"
#include "CommonBorder.h"
#include "CommonTextBlock.h"

#include "RRS_RewardDefinition.h"
#include "RRS_RewardComponent.h"
#include "GameFramework/PlayerController.h"
#include "RRS_RewardCardWidget.h"
#include "CommonButtonBase.h"

void URRS_RewardSelectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!PowerupCardWidgetClass)
	{
		PowerupCardWidgetClass = URRS_RewardCardWidget::StaticClass();
	}

	RefreshText();

	if (bStartHidden && Choices.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URRS_RewardSelectionWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	RefreshText();

	if (BackdropBorder)
	{
		BackdropBorder->SetBrushColor(BackdropColor);
	}

	if (PanelBorder)
	{
		PanelBorder->SetBrushColor(PanelColor);
	}
}

void URRS_RewardSelectionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CardsBox)
	{
		CardsBox->OnEntryWidgetGenerated().RemoveAll(this);
		CardsBox->OnEntryWidgetReleased().RemoveAll(this);
		CardsBox->OnEntryWidgetGenerated().AddUObject(this, &ThisClass::HandleEntryWidgetGenerated);
		CardsBox->OnEntryWidgetReleased().AddUObject(this, &ThisClass::HandleEntryWidgetReleased);
	}

}

void URRS_RewardSelectionWidget::NativeDestruct()
{
	if (CardsBox)
	{
		CardsBox->OnEntryWidgetGenerated().RemoveAll(this);
		CardsBox->OnEntryWidgetReleased().RemoveAll(this);
	}

	RestorePlayerPause();
	ClearChoices();
	Super::NativeDestruct();
}

void URRS_RewardSelectionWidget::ShowChoices(const TArray<URRS_RewardDefinition*>& InChoices, URRS_RewardComponent* PowerupComponent)
{
	SetChoices(InChoices, PowerupComponent);
	SetVisibility(ESlateVisibility::Visible);
	ActivateWidget();
	RefreshCardInputMethod();
	if (ShouldUseGamepadInput())
	{
		FocusFirstAvailableCard();
	}
	ApplyPlayerPause();
}

void URRS_RewardSelectionWidget::ShowCurrentOffer(URRS_RewardComponent* PowerupComponent)
{
	if (!PowerupComponent)
	{
		ClearChoices();
		CloseChoices();
		return;
	}

	SetChoices(PowerupComponent->GetCurrentOfferChoices(), PowerupComponent);

	if (PowerupComponent->HasActiveOffer())
	{
		SetVisibility(ESlateVisibility::Visible);
		ActivateWidget();
		RefreshCardInputMethod();
		if (ShouldUseGamepadInput())
		{
			FocusFirstAvailableCard();
		}
		ApplyPlayerPause();
	}
	else
	{
		CloseChoices();
	}
}

void URRS_RewardSelectionWidget::SetChoices(const TArray<URRS_RewardDefinition*>& InChoices, URRS_RewardComponent* PowerupComponent)
{
	Choices.Reset();
	SourcePowerupComponent = PowerupComponent;
	SourceOfferId = PowerupComponent ? PowerupComponent->GetCurrentOfferId() : INDEX_NONE;

	for (URRS_RewardDefinition* Choice : InChoices)
	{
		if (IsValid(Choice))
		{
			Choices.Add(Choice);
		}
	}

	RefreshCards(PowerupComponent);
}

URRS_RewardDefinition* URRS_RewardSelectionWidget::GetChoiceAt(int32 ChoiceIndex) const
{
	return Choices.IsValidIndex(ChoiceIndex) ? Choices[ChoiceIndex] : nullptr;
}

void URRS_RewardSelectionWidget::ClearChoices()
{
	for (URRS_RewardCardWidget* Card : ActiveCards)
	{
		if (Card)
		{
			Card->OnPowerupSelected.RemoveDynamic(this, &ThisClass::HandleCardSelected);
		}
	}

	ActiveCards.Reset();
	ActiveChoiceItems.Reset();
	Choices.Reset();
	SourcePowerupComponent.Reset();
	SourceOfferId = INDEX_NONE;

	if (CardsBox)
	{
		CardsBox->ClearListItems();
	}
}

void URRS_RewardSelectionWidget::CloseChoices()
{
	DeactivateWidget();
	SetVisibility(ESlateVisibility::Collapsed);
	RestorePlayerPause();
}

UWidget* URRS_RewardSelectionWidget::NativeGetDesiredFocusTarget() const
{
	if (ShouldUseGamepadInput() && CardsBox)
	{
		for (const URRS_RewardCardWidget* Card : ActiveCards)
		{
			if (IsValid(Card))
			{
				if (UCommonButtonBase* SelectButton = const_cast<URRS_RewardCardWidget*>(Card)->GetSelectButton())
				{
					return SelectButton;
				}
			}
		}
		
		if (UObject* FirstItem = CardsBox->GetItemAt(0))
		{
			if (UUserWidget* EntryWidget = CardsBox->GetEntryWidgetFromItem(FirstItem))
			{
				if (const URRS_RewardCardWidget* Card = Cast<URRS_RewardCardWidget>(EntryWidget))
				{
					if (UCommonButtonBase* SelectButton = const_cast<URRS_RewardCardWidget*>(Card)->GetSelectButton())
					{
						return SelectButton;
					}
				}
			}
		}
		return nullptr;
	}

	return Super::NativeGetDesiredFocusTarget();
}

void URRS_RewardSelectionWidget::NativeOnInputMethodChanged(const ECommonInputType NewInputType)
{
	RefreshCardInputMethod();
}

void URRS_RewardSelectionWidget::NativeOnGamepadInputActivated()
{
	FocusFirstAvailableCard();
}

void URRS_RewardSelectionWidget::HandleCardSelected(URRS_RewardDefinition* PowerUp, int32 ChoiceIndex)
{
	if (!PowerUp)
	{
		return;
	}

	if (URRS_RewardComponent* PowerupComponent = SourcePowerupComponent.Get())
	{
		if (SourceOfferId != INDEX_NONE)
		{
			PowerupComponent->RequestPowerupChoice(SourceOfferId, ChoiceIndex, PowerUp->PowerUpTag);
		}
	}

	OnPowerupSelected.Broadcast(PowerUp, ChoiceIndex);

	if (bCollapseAfterSelection)
	{
		CloseChoices();
	}
}

void URRS_RewardSelectionWidget::HandleEntryWidgetGenerated(UUserWidget& EntryWidget)
{
	if (URRS_RewardCardWidget* Card = Cast<URRS_RewardCardWidget>(&EntryWidget))
	{
		Card->OnPowerupSelected.RemoveDynamic(this, &ThisClass::HandleCardSelected);
		Card->OnPowerupSelected.AddDynamic(this, &ThisClass::HandleCardSelected);
		ActiveCards.AddUnique(Card);
		RebuildCardNavigation();
		
		if (ShouldUseGamepadInput() && Card->GetChoiceIndex() == 0)
		{
			if (UCommonButtonBase* SelectButton = Card->GetSelectButton())
			{
				APlayerController* PC = GetOwningPlayer();
				if (PC)
				{
					SelectButton->SetUserFocus(PC);
					SelectButton->SetFocus();
				}
			}
		}
	}
}

void URRS_RewardSelectionWidget::HandleEntryWidgetReleased(UUserWidget& EntryWidget)
{
	if (URRS_RewardCardWidget* Card = Cast<URRS_RewardCardWidget>(&EntryWidget))
	{
		Card->OnPowerupSelected.RemoveDynamic(this, &ThisClass::HandleCardSelected);
		ActiveCards.Remove(Card);
		RebuildCardNavigation();
	}
}

void URRS_RewardSelectionWidget::RebuildCardNavigation()
{
	TArray<URRS_RewardCardWidget*> SortedCards;
	for (URRS_RewardCardWidget* Card : ActiveCards)
	{
		if (IsValid(Card))
		{
			SortedCards.Add(Card);
		}
	}

	SortedCards.Sort([](const URRS_RewardCardWidget& A, const URRS_RewardCardWidget& B)
	{
		return A.GetChoiceIndex() < B.GetChoiceIndex();
	});

	for (int32 Index = 0; Index < SortedCards.Num(); ++Index)
	{
		UCommonButtonBase* CurrentButton = SortedCards[Index]->GetSelectButton();
		if (!CurrentButton)
		{
			continue;
		}

		UCommonButtonBase* PreviousButton = Index > 0 ? SortedCards[Index - 1]->GetSelectButton() : nullptr;
		UCommonButtonBase* NextButton = (Index + 1) < SortedCards.Num() ? SortedCards[Index + 1]->GetSelectButton() : nullptr;

		if (PreviousButton)
		{
			CurrentButton->SetNavigationRuleExplicit(EUINavigation::Left, PreviousButton);
		}
		if (NextButton)
		{
			CurrentButton->SetNavigationRuleExplicit(EUINavigation::Right, NextButton);
		}
	}
}

void URRS_RewardSelectionWidget::FocusFirstAvailableCard()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return;
	}

	URRS_RewardCardWidget* FirstCard = nullptr;
	for (URRS_RewardCardWidget* Card : ActiveCards)
	{
		if (IsValid(Card) && (!FirstCard || Card->GetChoiceIndex() < FirstCard->GetChoiceIndex()))
		{
			FirstCard = Card;
		}
	}

	if (FirstCard)
	{
		if (UCommonButtonBase* SelectButton = FirstCard->GetSelectButton())
		{
			SelectButton->SetUserFocus(PC);
			SelectButton->SetFocus();
		}
	}
	else if (CardsBox)
	{
		CardsBox->SetUserFocus(PC);
	}
}

void URRS_RewardSelectionWidget::RefreshCardInputMethod()
{
	const bool bUsingGamepad = ShouldUseGamepadInput();
	for (URRS_RewardCardWidget* Card : ActiveCards)
	{
		if (IsValid(Card))
		{
			Card->SetUsingGamepadInput(bUsingGamepad);
		}
	}
}

void URRS_RewardSelectionWidget::RefreshText()
{
	if (TitleText)
	{
		TitleText->SetText(Title);
		if (bApplyTextColorOverrides)
		{
			TitleText->SetColorAndOpacity(FSlateColor(TitleColor));
		}
	}

	if (SubtitleText)
	{
		SubtitleText->SetText(Subtitle);
		if (bApplyTextColorOverrides)
		{
			SubtitleText->SetColorAndOpacity(FSlateColor(SubtitleColor));
		}
	}
}

void URRS_RewardSelectionWidget::RefreshCards(const URRS_RewardComponent* PowerupComponent)
{
	if (!CardsBox)
	{
		return;
	}

	for (URRS_RewardCardWidget* Card : ActiveCards)
	{
		if (Card)
		{
			Card->OnPowerupSelected.RemoveDynamic(this, &ThisClass::HandleCardSelected);
		}
	}

	ActiveCards.Reset();
	ActiveChoiceItems.Reset();
	CardsBox->ClearListItems();

	if (!PowerupCardWidgetClass)
	{
		PowerupCardWidgetClass = URRS_RewardCardWidget::StaticClass();
	}

	for (int32 ChoiceIndex = 0; ChoiceIndex < Choices.Num(); ++ChoiceIndex)
	{
		URRS_RewardDefinition* Choice = Choices[ChoiceIndex];
		if (!IsValid(Choice))
		{
			continue;
		}

		URRS_RewardChoiceListItem* ChoiceItem = NewObject<URRS_RewardChoiceListItem>(this);
		if (!ChoiceItem)
		{
			continue;
		}

		const int32 CurrentStacks = PowerupComponent ? PowerupComponent->GetStacks(Choice->PowerUpTag) : 0;
		ChoiceItem->Initialize(Choice, ChoiceIndex, CurrentStacks);
		ActiveChoiceItems.Add(ChoiceItem);
		CardsBox->AddItem(ChoiceItem);
	}
}

void URRS_RewardSelectionWidget::ApplyPlayerPause()
{
	if (!bPausePlayerWhileOpen || bAppliedPlayerPause)
	{
		return;
	}

	APlayerController* PC = GetOwningPlayer();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	if (const UWorld* World = GetWorld(); World && World->IsPaused())
	{
		return;
	}

	PC->SetPause(true);
	bAppliedPlayerPause = true;
}

void URRS_RewardSelectionWidget::RestorePlayerPause()
{
	if (!bAppliedPlayerPause)
	{
		return;
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetPause(false);
	}

	bAppliedPlayerPause = false;
}