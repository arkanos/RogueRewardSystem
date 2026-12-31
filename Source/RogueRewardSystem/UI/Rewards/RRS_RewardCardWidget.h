// © at0mic Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "RRS_InputAwareButtonWidget.h"
#include "RRS_RewardCardWidget.generated.h"

class UCommonTextBlock;
class UCommonBorder;
class UCommonRichTextBlock;
class UImage;
class URRS_RewardDefinition;

UCLASS(BlueprintType)
class ROGUEREWARDSYSTEM_API URRS_RewardChoiceListItem : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(URRS_RewardDefinition* InPowerUp, int32 InChoiceIndex, int32 InCurrentStacks);

	UPROPERTY(BlueprintReadOnly, Category = "RRS|Rewards")
	TObjectPtr<URRS_RewardDefinition> PowerUp;

	UPROPERTY(BlueprintReadOnly, Category = "RRS|Rewards")
	int32 ChoiceIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "RRS|Rewards")
	int32 CurrentStacks = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRRS_OnRewardCardSelected, URRS_RewardDefinition*, PowerUp, int32, ChoiceIndex);

UCLASS()
class ROGUEREWARDSYSTEM_API URRS_RewardCardWidget : public URRS_InputAwareButtonWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UPROPERTY(BlueprintAssignable, Category = "RRS|Rewards")
	FRRS_OnRewardCardSelected OnPowerupSelected;

	UFUNCTION(BlueprintCallable, Category = "RRS|Rewards")
	void SetPowerUp(URRS_RewardDefinition* InPowerUp, int32 InChoiceIndex, int32 InCurrentStacks = 0);

	UFUNCTION(BlueprintPure, Category = "RRS|Rewards")
	URRS_RewardDefinition* GetPowerUp() const { return PowerUp; }

	UFUNCTION(BlueprintPure, Category = "RRS|Rewards")
	int32 GetChoiceIndex() const { return ChoiceIndex; }

	UFUNCTION(BlueprintPure, Category = "RRS|Rewards")
	UCommonButtonBase* GetSelectButton() { return this; }

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnInputHighlightChanged() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style|Runtime Overrides")
	bool bApplyRarityColorOverrides = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style|Runtime Overrides")
	bool bApplyTextColorOverrides = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor CommonColor = FLinearColor(0.72f, 0.72f, 0.72f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor UncommonColor = FLinearColor(0.2f, 0.85f, 0.3f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor RareColor = FLinearColor(0.15f, 0.45f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor EpicColor = FLinearColor(0.65f, 0.25f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor LegendaryColor = FLinearColor(1.f, 0.63f, 0.08f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	TObjectPtr<UMaterialInterface> RarityBackgroundCommon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	TObjectPtr<UMaterialInterface> RarityBackgroundUncommon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	TObjectPtr<UMaterialInterface> RarityBackgroundRare;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	TObjectPtr<UMaterialInterface> RarityBackgroundEpic;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	TObjectPtr<UMaterialInterface> RarityBackgroundLegendary;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RarityBackgroundOpacity = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor NameColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups|Style")
	FLinearColor DescriptionColor = FLinearColor(0.88f, 0.88f, 0.88f, 1.f);

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UCommonBorder> RarityBorder;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UImage> RarityBackground;
	
	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> RarityText;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UCommonRichTextBlock> DescriptionText;

	UPROPERTY(BlueprintReadOnly, Category = "Powerups|Widgets", Transient, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> StacksText;

private:
	UFUNCTION()
	void HandleClicked();

	
	void Refresh();
	void UpdateHighlightState();
	FText GetRarityText() const;
	FLinearColor GetRarityColor() const;
	UMaterialInterface* GetRarityBackgroundMaterial() const;
	UPROPERTY(Transient)
	TObjectPtr<URRS_RewardDefinition> PowerUp;

	UPROPERTY(Transient)
	int32 ChoiceIndex = INDEX_NONE;

	UPROPERTY(Transient)
	int32 CurrentStacks = 0;

	UPROPERTY(Transient)
	bool bIsHighlighted = false;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> AppliedIcon = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> AppliedRarityMaterial = nullptr;
};
