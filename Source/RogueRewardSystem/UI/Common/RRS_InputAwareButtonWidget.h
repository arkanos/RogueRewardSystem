// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "RRS_InputAwareButtonWidget.generated.h"

UCLASS(Abstract)
class ROGUEREWARDSYSTEM_API URRS_InputAwareButtonWidget : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	void SetUsingGamepadInput(bool bInUsingGamepadInput);

protected:
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	bool IsInputHighlighted() const;
	virtual void NativeOnInputHighlightChanged();

private:
	UPROPERTY(Transient)
	bool bIsFocused = false;

	UPROPERTY(Transient)
	bool bIsMouseHovered = false;

	UPROPERTY(Transient)
	bool bUsingGamepadInput = false;
};
