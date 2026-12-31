// © at0mic Games

#include "RRS_RewardCardWidget.h"

#include "CommonBorder.h"
#include "CommonRichTextBlock.h"
#include "CommonTextBlock.h"
#include "Components/Image.h"
#include "RRS_RewardDefinition.h"

void URRS_RewardChoiceListItem::Initialize(URRS_RewardDefinition* InPowerUp, int32 InChoiceIndex, int32 InCurrentStacks)
{
	PowerUp = InPowerUp;
	ChoiceIndex = InChoiceIndex;
	CurrentStacks = InCurrentStacks;
}

void URRS_RewardCardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	Refresh();
}

void URRS_RewardCardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsEnabled(true);
	SetVisibility(ESlateVisibility::Visible);
	SetIsFocusable(true);
	OnClicked().RemoveAll(this);
	OnClicked().AddUObject(this, &URRS_RewardCardWidget::HandleClicked);

	// Keep the full card clickable by letting pointer hit tests pass through visual layers.
	if (RarityBackground)
	{
		RarityBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (RarityBorder)
	{
		RarityBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (IconImage)
	{
		IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (NameText)
	{
		NameText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (RarityText)
	{
		RarityText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (DescriptionText)
	{
		DescriptionText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (StacksText)
	{
		StacksText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	Refresh();
}

void URRS_RewardCardWidget::NativeDestruct()
{
	OnClicked().RemoveAll(this);

	Super::NativeDestruct();
}

void URRS_RewardCardWidget::SetPowerUp(URRS_RewardDefinition* InPowerUp, int32 InChoiceIndex, int32 InCurrentStacks)
{
	PowerUp = InPowerUp;
	ChoiceIndex = InChoiceIndex;
	CurrentStacks = InCurrentStacks;
	Refresh();
}

void URRS_RewardCardWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	if (const URRS_RewardChoiceListItem* ChoiceItem = Cast<URRS_RewardChoiceListItem>(ListItemObject))
	{
		SetPowerUp(ChoiceItem->PowerUp, ChoiceItem->ChoiceIndex, ChoiceItem->CurrentStacks);
	}
}

void URRS_RewardCardWidget::HandleClicked()
{
	if (PowerUp)
	{
		OnPowerupSelected.Broadcast(PowerUp, ChoiceIndex);
	}
}

void URRS_RewardCardWidget::Refresh()
{
	if (IsDesignTime() && !PowerUp)
	{
		return;
	}

	const FLinearColor RarityColor = GetRarityColor();
	
	if (RarityBorder && bApplyRarityColorOverrides)
	{
		const float BorderOpacity = bIsHighlighted ? RarityBackgroundOpacity : 0.f;
		RarityBorder->SetBrushColor(RarityColor.CopyWithNewOpacity(BorderOpacity));
	}

	if (NameText)
	{
		NameText->SetText(PowerUp ? PowerUp->Name : NSLOCTEXT("RRS", "EmptyPowerupName", "Power Up"));
		if (bApplyTextColorOverrides)
		{
			NameText->SetColorAndOpacity(FSlateColor(NameColor));
		}
	}

	if (RarityText)
	{
		RarityText->SetText(GetRarityText());
		if (bApplyTextColorOverrides)
		{
			RarityText->SetColorAndOpacity(FSlateColor(RarityColor));
		}
	}

	if (DescriptionText)
	{
		DescriptionText->SetText(PowerUp ? PowerUp->Description : FText::GetEmpty());
		if (bApplyTextColorOverrides)
		{
			DescriptionText->SetDefaultColorAndOpacity(DescriptionColor);
		}
	}

	if (StacksText)
	{
		if (PowerUp && PowerUp->MaxStacks <= 0 && CurrentStacks > 1)
		{
			StacksText->SetText(FText::Format(
				NSLOCTEXT("RRS", "PowerupUnlimitedStacksFormat", "Stacks: {0}"),
				FText::AsNumber(CurrentStacks)));
			StacksText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else if (PowerUp && PowerUp->MaxStacks > 1)
		{
			StacksText->SetText(FText::Format(
				NSLOCTEXT("RRS", "PowerupStacksFormat", "Stacks: {0}/{1}"),
				FText::AsNumber(CurrentStacks),
				FText::AsNumber(PowerUp->MaxStacks)));
			StacksText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			StacksText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (IconImage)
	{
		if (PowerUp && PowerUp->Icon)
		{
			if (AppliedIcon != PowerUp->Icon)
			{
				IconImage->SetBrushFromTexture(PowerUp->Icon, false);
				IconImage->SetColorAndOpacity(FLinearColor::White);
				AppliedIcon = PowerUp->Icon;
			}
			IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else if (!IsDesignTime())
		{
			AppliedIcon = nullptr;
			IconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	
	if (RarityBackground)
	{
		if (UMaterialInterface* BackgroundMaterial = GetRarityBackgroundMaterial())
		{
			if (AppliedRarityMaterial != BackgroundMaterial)
			{
				RarityBackground->SetBrushFromMaterial(BackgroundMaterial);
				AppliedRarityMaterial = BackgroundMaterial;
			}
		}
	}
}

void URRS_RewardCardWidget::UpdateHighlightState()
{
	const bool bShouldHighlight = IsInputHighlighted();
	if (bIsHighlighted != bShouldHighlight)
	{
		bIsHighlighted = bShouldHighlight;
		Refresh();
	}
}

void URRS_RewardCardWidget::NativeOnInputHighlightChanged()
{
	UpdateHighlightState();
}


FText URRS_RewardCardWidget::GetRarityText() const
{
	if (!PowerUp)
	{
		return FText::GetEmpty();
	}

	switch (PowerUp->Rarity)
	{
	case ERRS_RewardRarity::Common:
		return NSLOCTEXT("RRS", "RarityCommon", "Common");
	case ERRS_RewardRarity::Uncommon:
		return NSLOCTEXT("RRS", "RarityUncommon", "Uncommon");
	case ERRS_RewardRarity::Rare:
		return NSLOCTEXT("RRS", "RarityRare", "Rare");
	case ERRS_RewardRarity::Epic:
		return NSLOCTEXT("RRS", "RarityEpic", "Epic");
	case ERRS_RewardRarity::Legendary:
		return NSLOCTEXT("RRS", "RarityLegendary", "Legendary");
	default:
		return FText::GetEmpty();
	}
}

FLinearColor URRS_RewardCardWidget::GetRarityColor() const
{
	if (!PowerUp)
	{
		return CommonColor;
	}

	switch (PowerUp->Rarity)
	{
	case ERRS_RewardRarity::Common:
		return CommonColor;
	case ERRS_RewardRarity::Uncommon:
		return UncommonColor;
	case ERRS_RewardRarity::Rare:
		return RareColor;
	case ERRS_RewardRarity::Epic:
		return EpicColor;
	case ERRS_RewardRarity::Legendary:
		return LegendaryColor;
	default:
		return CommonColor;
	}
}

UMaterialInterface* URRS_RewardCardWidget::GetRarityBackgroundMaterial() const
{
	if (!PowerUp)
	{
		return RarityBackgroundCommon;
	}

	switch (PowerUp->Rarity)
	{
	case ERRS_RewardRarity::Common:
		return RarityBackgroundCommon;
	case ERRS_RewardRarity::Uncommon:
		return RarityBackgroundUncommon;
	case ERRS_RewardRarity::Rare:
		return RarityBackgroundRare;
	case ERRS_RewardRarity::Epic:
		return RarityBackgroundEpic;
	case ERRS_RewardRarity::Legendary:
		return RarityBackgroundLegendary;
	default:
		return RarityBackgroundCommon;
	}
}
