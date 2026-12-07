// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceSetupSpinWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDiceSpinChangedSignature, int32, SpinId, int32, NewValue);

/**
 * 设置界面用的数值步进器：[标签] [-] [值] [+]
 * 触屏/鼠标都够大的点击区，SpinId 让父控件用一个回调处理所有行。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 设置：步进器"))
class DICEMINIGAME_API UDiceSetupSpinWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 父控件用来识别是哪一行（自己约定编码）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	int32 SpinId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	int32 Value = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	int32 MinValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	int32 MaxValue = 9;

	/** 标签列宽（让多行数值左对齐）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	float LabelWidth = 74.f;

	/** 按钮边长（触屏友好）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spin")
	float ButtonSize = 40.f;

	UPROPERTY(BlueprintAssignable, Category = "Spin")
	FDiceSpinChangedSignature OnValueChanged;

	/** 初始化。 */
	UFUNCTION(BlueprintCallable, Category = "Spin")
	void InitSpin(int32 InSpinId, const FText& InLabel, int32 InValue, int32 InMin, int32 InMax);

	/** 外部改值（不广播）。 */
	UFUNCTION(BlueprintCallable, Category = "Spin")
	void SetValueSilently(int32 InValue);

	UFUNCTION(BlueprintPure, Category = "Spin")
	int32 GetValue() const { return Value; }

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Spin")
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Spin")
	TObjectPtr<UTextBlock> ValueText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Spin")
	TObjectPtr<UButton> MinusButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Spin")
	TObjectPtr<UButton> PlusButton;

	UFUNCTION()
	void HandleMinusClicked();

	UFUNCTION()
	void HandlePlusClicked();

	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnInitialized() override;

private:
	void BuildDefaultLayout();
	void RefreshTexts();
	void ApplyValue(int32 InValue);
};
