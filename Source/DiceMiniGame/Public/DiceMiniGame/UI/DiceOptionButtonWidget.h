// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceOptionButtonWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDiceOptionClickedSignature, int32, RowId, int32, OptionIndex);

/**
 * 通用「选项按钮」：一行里的一个可选项（角色 / 格数 / 形状 / 积分规则）。
 * RowId 让父控件用一个回调处理所有行，OptionIndex 是行内序号。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 选项按钮"))
class DICEMINIGAME_API UDiceOptionButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	int32 RowId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	int32 OptionIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	bool bSelected = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	FLinearColor AccentColor = FLinearColor(0.95f, 0.78f, 0.36f);

	UPROPERTY(BlueprintAssignable, Category = "Option")
	FDiceOptionClickedSignature OnOptionClicked;

	UFUNCTION(BlueprintCallable, Category = "Option")
	void InitOption(int32 InRowId, int32 InOptionIndex, const FText& InLabel, bool bInSelected, const FLinearColor& InAccent);

	UFUNCTION(BlueprintCallable, Category = "Option")
	void SetSelected(bool bInSelected);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Option")
	TObjectPtr<UButton> Button;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Option")
	TObjectPtr<UTextBlock> LabelText;

	UFUNCTION()
	void HandleClicked();

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyStyle();
};
