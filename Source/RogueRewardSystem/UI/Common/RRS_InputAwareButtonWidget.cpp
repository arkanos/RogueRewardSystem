// © at0mic Games

#include "RRS_InputAwareButtonWidget.h"

void URRS_InputAwareButtonWidget::SetUsingGamepadInput(const bool bInUsingGamepadInput)
{
	if (bUsingGamepadInput == bInUsingGamepadInput)
	{
		return;
	}

	bUsingGamepadInput = bInUsingGamepadInput;
	NativeOnInputHighlightChanged();
}

void URRS_InputAwareButtonWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	bIsFocused = true;
	NativeOnInputHighlightChanged();
}

void URRS_InputAwareButtonWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bIsFocused = false;
	NativeOnInputHighlightChanged();
}

void URRS_InputAwareButtonWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsMouseHovered = true;
	NativeOnInputHighlightChanged();
}

void URRS_InputAwareButtonWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsMouseHovered = false;
	NativeOnInputHighlightChanged();
}

bool URRS_InputAwareButtonWidget::IsInputHighlighted() const
{
	return bUsingGamepadInput ? bIsFocused : bIsMouseHovered;
}

void URRS_InputAwareButtonWidget::NativeOnInputHighlightChanged()
{
}
