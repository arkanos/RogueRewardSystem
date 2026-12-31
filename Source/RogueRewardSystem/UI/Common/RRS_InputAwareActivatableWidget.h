// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputTypeEnum.h"
#include "RRS_InputAwareActivatableWidget.generated.h"

UCLASS(Abstract)
class ROGUEREWARDSYSTEM_API URRS_InputAwareActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	bool ShouldUseGamepadInput() const;
	ECommonInputType GetCurrentInputType() const;

	virtual void NativeOnInputMethodChanged(ECommonInputType NewInputType);
	virtual void NativeOnGamepadInputActivated();
	virtual void ApplyUIInputMode();
	virtual void RestoreGameplayInputMode();

private:
	void HandleCommonInputMethodChanged(ECommonInputType NewInputType);

	bool bHasCapturedCursorState = false;
	bool bWasMouseCursorShown = false;
};
