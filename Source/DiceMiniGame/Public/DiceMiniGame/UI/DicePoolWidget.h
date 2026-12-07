// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DicePreviewState.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DicePoolWidget.generated.h"

class UBorder;
class UDiceDieWidget;
class UDiceUIAnimator;
class UMaterialInstanceDynamic;
class UPanelWidget;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDicePoolPickedSignature, int32, PoolOwnerIndex, int32, PoolIndex, int32, DieId);

/**
 * 单方骰池（GDD 12.1：P1 左下、P2 右上，当前行动方高亮）。
 *
 * 显示该方本轮掷出的骰子；点击选中或改选骰子，合法落子时才消耗。
 * 骰子可点击（bClickable），选中项有金色呼吸描边。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 骰池"))
class DICEMINIGAME_API UDicePoolWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TSubclassOf<UDiceDieWidget> DieWidgetClass;

	/** 该控件显示的是哪一方的骰池。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	int32 OwnerIndex = 0;

	/** 骰池标题（「玩家骰池」/「对手骰池」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	FText PoolTitle;

	/** 骰池里的骰子尺寸。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool", meta = (ClampMin = "8.0"))
	float DieSize = 86.f;

	/** 是否画底板（内嵌到机位窗覆层时关掉）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	bool bShowFrame = true;

	/** 是否显示标题（内嵌到机位窗覆层时关掉）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	bool bShowTitle = true;

	/** 紧凑模式：无底板、无标题、不留白，纯一行骰子。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	bool bCompact = false;

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	FDicePoolState PoolState;

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	TArray<TObjectPtr<UDiceDieWidget>> DieWidgets;

	/** 是否当前行动方（高亮）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	bool bIsActive = false;

	UPROPERTY(BlueprintAssignable, Category = "Pool")
	FDicePoolPickedSignature OnDiePicked;

	/** 刷新骰池。 */
	UFUNCTION(BlueprintCallable, Category = "Pool")
	void SetPoolState(const FDicePoolState& InPool, bool bInActive);

	UFUNCTION(BlueprintCallable, Category = "Pool")
	void ClearPool();

	/** 高亮选中的骰子（DieId = INDEX_NONE 取消）。 */
	UFUNCTION(BlueprintCallable, Category = "Pool")
	void SetPendingDie(int32 DieId);

	UFUNCTION(BlueprintCallable, Category = "Pool")
	void NotifyDiePicked(int32 PoolIndex);

	UFUNCTION(BlueprintCallable, Category = "Pool")
	void SetPoolTitle(const FText& InTitle);

	UFUNCTION(BlueprintPure, Category = "Pool")
	int32 GetPoolSize() const { return PoolState.Dice.Num(); }

	/** 第 Index 个骰子格控件（命中测试诊断用）。 */
	UFUNCTION(BlueprintPure, Category = "Pool")
	UWidget* GetDieWidgetAt(int32 Index) const;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pool")
	TObjectPtr<UPanelWidget> DieContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pool")
	TObjectPtr<UTextBlock> PoolTitleText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pool")
	TObjectPtr<UTextBlock> PoolHintText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pool")
	TObjectPtr<UBorder> PoolFrame;

	UFUNCTION(BlueprintImplementableEvent, Category = "Pool")
	void OnPoolRefreshed();

	UFUNCTION()
	void HandleDieClicked(UDiceDieWidget* DieWidget);

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PoolFrameMID;

	void BuildDefaultLayout();
	void RebuildDieWidgets();
	void RefreshTexts();
	void ApplyFrameStyle();
};
