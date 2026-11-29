// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "RRS_InputAwareActivatableWidget.h"
#include "RRS_RewardSelectionWidget.generated.h"

class APlayerController;
class UCommonTextBlock;
class UCommonBorder;
class UCommonListView;
class UWidget;
class URRS_RewardDefinition;
class URRS_RewardChoiceListItem;
class URRS_RewardCardWidget;
class URRS_RewardComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRRS_OnRewardChoiceSelected, URRS_RewardDefinition*, PowerUp, int32, ChoiceIndex);

UCLASS()
class ROGUEREWARDSYSTEM_API URRS_RewardSelectionWidget : public URRS_InputAwareActivatableWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "RRS|Rewards")
	FRRS_OnRewardChoiceSelected OnPowerupSelected;

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void ShowChoices(const TArray<URRS_RewardDefinition*>& InChoices, URRS_RewardComponent* PowerupComponent = nullptr);

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void ShowCurrentOffer(URRS_RewardComponent* PowerupComponent);

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void SetChoices(const TArray<URRS_RewardDefinition*>& InChoices, URRS_RewardComponent* PowerupComponent = nullptr);

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void ClearChoices();

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void CloseChoices();

	UFUNCTION(BlueprintPure, Category = "RRS|Rewards")
	int32 GetChoiceCount() const { return Choices.Num(); }

	UFUNCTION(BlueprintPure, Category = "RRS|Rewards")
	URRS_RewardDefinition* GetChoiceAt(int32 ChoiceIndex) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards|Presentation")
	bool bPausePlayerWhileOpen = true;
	
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual void NativeOnInputMethodChanged(ECommonInputType NewInputType) override;
	virtual void NativeOnGamepadInputActivated() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards")
	TSubclassOf<URRS_RewardCardWidget> PowerupCardWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards")
	FText Title = NSLOCTEXT("RRS", "PowerupSelectionTitle", "Choose a Power Up");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards")
	FText Subtitle = NSLOCTEXT("RRS", "PowerupSelectionSubtitle", "Select one upgrade to continue your run.");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards")
	bool bStartHidden = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RRS|Rewards")
	bool bCollapseAfterSelection = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor BackdropColor = FLinearColor(0.f, 0.f, 0.f, 0.72f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor PanelColor = FLinearColor(0.025f, 0.025f, 0.035f, 0.98f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor TitleColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor SubtitleColor = FLinearColor(0.8f, 0.8f, 0.82f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	bool bApplyTextColorOverrides = true;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta=(BindWidgetOptional))
	TObjectPtr<UCommonBorder> BackdropBorder;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta=(BindWidgetOptional))
	TObjectPtr<UCommonBorder> PanelBorder;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta=(BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta=(BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> SubtitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta=(BindWidgetOptional))
	TObjectPtr<UCommonListView> CardsBox;

private:
	UFUNCTION()
	void HandleCardSelected(URRS_RewardDefinition* PowerUp, int32 ChoiceIndex);

	void HandleEntryWidgetGenerated(UUserWidget& EntryWidget);
	void HandleEntryWidgetReleased(UUserWidget& EntryWidget);
	void RebuildCardNavigation();
	void FocusFirstAvailableCard();
	void RefreshCardInputMethod();
	void RefreshText();
	void RefreshCards(const URRS_RewardComponent* PowerupComponent);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URRS_RewardDefinition>> Choices;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URRS_RewardCardWidget>> ActiveCards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URRS_RewardChoiceListItem>> ActiveChoiceItems;

	UPROPERTY(Transient)
	TWeakObjectPtr<URRS_RewardComponent> SourcePowerupComponent;

	UPROPERTY(Transient)
	int32 SourceOfferId = INDEX_NONE;
	
	void ApplyPlayerPause();
	void RestorePlayerPause();

	UPROPERTY(Transient)
	bool bAppliedPlayerPause = false;
};
