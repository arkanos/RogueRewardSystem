// © at0mic Games

#include "RRS_InputAwareActivatableWidget.h"

#include "CommonInputSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"

void URRS_InputAwareActivatableWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UCommonInputSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UCommonInputSubsystem>())
			{
				InputSubsystem->OnInputMethodChangedNative.RemoveAll(this);
				InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleCommonInputMethodChanged);
				HandleCommonInputMethodChanged(InputSubsystem->GetCurrentInputType());
			}
		}
	}
}

void URRS_InputAwareActivatableWidget::NativeDestruct()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UCommonInputSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UCommonInputSubsystem>())
			{
				InputSubsystem->OnInputMethodChangedNative.RemoveAll(this);
			}
		}
	}

	Super::NativeDestruct();
}

void URRS_InputAwareActivatableWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	ApplyUIInputMode();
	HandleCommonInputMethodChanged(GetCurrentInputType());
}

void URRS_InputAwareActivatableWidget::NativeOnDeactivated()
{
	RestoreGameplayInputMode();

	Super::NativeOnDeactivated();
}

TOptional<FUIInputConfig> URRS_InputAwareActivatableWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

bool URRS_InputAwareActivatableWidget::ShouldUseGamepadInput() const
{
	return GetCurrentInputType() == ECommonInputType::Gamepad;
}

ECommonInputType URRS_InputAwareActivatableWidget::GetCurrentInputType() const
{
	if (const APlayerController* PC = GetOwningPlayer())
	{
		if (const ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (const UCommonInputSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UCommonInputSubsystem>())
			{
				return InputSubsystem->GetCurrentInputType();
			}
		}
	}

	return ECommonInputType::MouseAndKeyboard;
}

void URRS_InputAwareActivatableWidget::NativeOnInputMethodChanged(ECommonInputType NewInputType)
{
}

void URRS_InputAwareActivatableWidget::NativeOnGamepadInputActivated()
{
}

void URRS_InputAwareActivatableWidget::ApplyUIInputMode()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;

		if (UWidget* FocusTarget = NativeGetDesiredFocusTarget())
		{
			const TSharedRef<SWidget> FocusSlateWidget = FocusTarget->TakeWidget();
			if (FocusSlateWidget->SupportsKeyboardFocus())
			{
				InputMode.SetWidgetToFocus(FocusSlateWidget);
			}
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		if (!bHasCapturedCursorState)
		{
			bWasMouseCursorShown = PC->bShowMouseCursor;
			bHasCapturedCursorState = true;
		}
		PC->SetShowMouseCursor(true);
	}
}

void URRS_InputAwareActivatableWidget::RestoreGameplayInputMode()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(bHasCapturedCursorState ? bWasMouseCursorShown : false);
		bHasCapturedCursorState = false;
	}
}

void URRS_InputAwareActivatableWidget::HandleCommonInputMethodChanged(const ECommonInputType NewInputType)
{
	NativeOnInputMethodChanged(NewInputType);

	if (NewInputType == ECommonInputType::Gamepad && IsVisible())
	{
		NativeOnGamepadInputActivated();
	}
}
