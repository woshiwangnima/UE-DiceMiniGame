// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DicePreviewState.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMiniGame/Enums/DiceStackDirection.h"
#include "DiceMiniGame/Types/DiceBoardState.h"
#include "DiceBoardWidget.generated.h"

class UDiceColumnWidget;
class UDiceDieWidget;
class UDiceUIAnimator;
class UPanelWidget;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FDiceBoardHover, int32, int32, bool);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDiceBoardColumnClickedSignature, int32, PlayerIndex, int32, ColumnIndex);

/**
 * 一侧棋盘。
 *
 * 列容器默认用根控件（HorizontalBox / UniformGridPanel 都行）。
 * 列控件由 ColumnWidgetClass 生成，缺省用 C++ 的 UDiceColumnWidget。
 * 列的对齐跟着 StackDirection 走：向上堆的列底对齐石板上沿，向下堆的列顶对齐。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 棋盘"))
class DICEMINIGAME_API UDiceBoardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 0 = 玩家，1 = 对手。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 PlayerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	EDiceStackDirection StackDirection = EDiceStackDirection::Down;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	EDiceScoreMode ScoreMode = EDiceScoreMode::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	TSubclassOf<UDiceColumnWidget> ColumnWidgetClass;

	/** 骰子格 Widget（透传给列）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	TSubclassOf<UDiceDieWidget> DieWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board", meta = (ClampMin = "8.0"))
	float CellSize = 104.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board", meta = (ClampMin = "0.0"))
	float CellGap = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board", meta = (ClampMin = "0.0"))
	float ColumnSpacing = 46.f;

	UPROPERTY(BlueprintReadOnly, Category = "Board")
	TArray<TObjectPtr<UDiceColumnWidget>> ColumnWidgets;

	UPROPERTY(BlueprintReadOnly, Category = "Board")
	int32 TotalScore = 0;

	/** 列被点击：带 PlayerIndex，方便 HUD 判断是不是自己的回合。 */
	UPROPERTY(BlueprintAssignable, Category = "Board")
	FDiceBoardColumnClickedSignature OnColumnClicked;

	FDiceBoardHover OnColumnHover;

	UFUNCTION(BlueprintCallable, Category = "Board")
	void SetBoardState(const FDiceBoardState& InBoard, int32 InPlayerIndex);

	UFUNCTION(BlueprintPure, Category = "Board")
	const FDiceBoardState& GetBoardState() const { return BoardState; }

	/** 高亮某列某行（Row < 0 = 整列）。 */
	UFUNCTION(BlueprintCallable, Category = "Board")
	void PreviewColumn(int32 ColumnIndex, EDicePreviewState State, int32 Row = -1);

	UFUNCTION(BlueprintCallable, Category = "Board")
	void ClearPreviews();

	UFUNCTION(BlueprintCallable, Category = "Board")
	void SetPlayerTitle(const FText& InTitle);

	/** 统一设置格子尺寸（HUD 会按列高自适应）。 */
	UFUNCTION(BlueprintCallable, Category = "Board")
	void SetCellSize(float InCellSize);

	UFUNCTION(BlueprintPure, Category = "Board")
	int32 GetMaxColumnHeight() const;

	/** 分数变化时做一次数字跳动（总分数值仍然来自 UDiceScoreLibrary）。 */
	UFUNCTION(BlueprintCallable, Category = "Board")
	void PlayScorePunch();

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Board")
	TObjectPtr<UPanelWidget> ColumnContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Board")
	TObjectPtr<UTextBlock> TotalScoreText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Board")
	TObjectPtr<UTextBlock> PlayerTitleText;

	UFUNCTION(BlueprintImplementableEvent, Category = "Board")
	void OnBoardRefreshed();

	UFUNCTION()
	void HandleColumnClicked(int32 InColumnIndex);

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	FDiceBoardState BoardState;

	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	void BuildDefaultLayout();
	void EnsureColumns(int32 ColumnCount);
	void RefreshSummary();
};
