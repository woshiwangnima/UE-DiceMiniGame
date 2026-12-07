// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DicePreviewState.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMiniGame/Enums/DiceStackDirection.h"
#include "DiceMiniGame/Types/DiceColumnState.h"
#include "DiceColumnWidget.generated.h"

class UDiceDieWidget;
class UDiceUIAnimator;
class UPanelWidget;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_TwoParams(FDiceColumnHover, int32, bool);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceColumnClickedSignature, int32, ColumnIndex);

/**
 * 一列棋盘。
 *
 * 布局约定（对齐参考图）：分数固定贴在「靠石板中心」的一侧——
 *   向上堆（对手）：格子从上往下排，分数在**底部**；
 *   向下堆（玩家）：分数在**顶部**，格子往下延伸。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 单列"))
class DICEMINIGAME_API UDiceColumnWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	int32 ColumnIndex = 0;
	int32 ClickedRow = INDEX_NONE;
	int32 HoveredRow = INDEX_NONE;
	int32 RowUnderPointer(FVector2D Position) const;

	/** 列高（异形棋盘 2–5）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	int32 ColumnHeight = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	EDiceStackDirection StackDirection = EDiceStackDirection::Down;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	EDiceScoreMode ScoreMode = EDiceScoreMode::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	TSubclassOf<UDiceDieWidget> DieWidgetClass;

	/** 单个格子的边长（像素）：蓝图设计器里格子没有内容时会塌成 0，这里兜底。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column", meta = (ClampMin = "8.0"))
	float CellSize = 104.f;

	/** 同列上下两格的间距。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column", meta = (ClampMin = "0.0"))
	float CellGap = 8.f;

	UPROPERTY(BlueprintReadOnly, Category = "Column")
	int32 ColumnScore = 0;

	/** 每行对应的格子控件，索引 = 行号（0 = 第 1 行，靠近石板中心）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Column")
	TArray<TObjectPtr<UDiceDieWidget>> SlotWidgets;

	UPROPERTY(BlueprintAssignable, Category = "Column")
	FDiceColumnClickedSignature OnColumnClicked;

	FDiceColumnHover OnHoverChanged;

	/** 刷新整列。 */
	UFUNCTION(BlueprintCallable, Category = "Column")
	void SetColumnState(const FDiceColumnState& InColumn, int32 InColumnIndex, EDiceScoreMode InScoreMode);

	/** 高亮某格（Row < 0 表示整列）。 */
	UFUNCTION(BlueprintCallable, Category = "Column")
	void SetPreview(int32 Row, EDicePreviewState State);

	UFUNCTION(BlueprintCallable, Category = "Column")
	void ClearPreviews();

	/** 由蓝图按钮/点击事件调用。 */
	UFUNCTION(BlueprintCallable, Category = "Column")
	void NotifyClicked();

	/** 把 CellSize 应用到已经建好的格子上（HUD 按列高自适应时会调）。 */
	UFUNCTION(BlueprintCallable, Category = "Column")
	void ApplyCellSize();

	UFUNCTION(BlueprintPure, Category = "Column")
	int32 GetSlotCount() const { return SlotWidgets.Num(); }

	UFUNCTION(BlueprintPure, Category = "Column")
	UDiceDieWidget* GetSlot(int32 Row) const;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Column")
	TObjectPtr<UPanelWidget> DieContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Column")
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Column")
	TObjectPtr<UTextBlock> ColumnTitleText;

	UFUNCTION(BlueprintImplementableEvent, Category = "Column")
	void OnColumnRefreshed();

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	void BuildDefaultLayout();
	void EnsureSlots();
	UPanelWidget* GetOrCreateContainer() const;
	void RefreshTexts();
	void PlayScorePop();
	int32 VisibleDelta = 0;
	FTimerHandle DeltaTimeout;
};
