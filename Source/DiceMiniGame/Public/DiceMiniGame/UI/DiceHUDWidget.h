// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DicePhase.h"
#include "DiceMiniGame/Enums/DicePreviewState.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMiniGame/Types/DiceMatchSnapshot.h"
#include "DiceHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UDiceBoardWidget;
class UDiceCameraPaneWidget;
class UDiceCharacterPlateWidget;
class UDicePoolWidget;
class UDiceUIAnimator;
class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;
class UTextureRenderTarget2D;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDiceHUDColumnClickedSignature, int32, PlayerIndex, int32, ColumnIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDiceHUDDiePickedSignature, int32, PoolOwnerIndex, int32, PoolIndex, int32, DieId);

/**
 * 对局 HUD。布局参照《咩咩启示录》距骨骰那套：
 *
 *   ┌────────────────────────────────────────────────┐
 *   │                        ┌──────────────┐ 对手机位 │
 *   │           石板          │  对手骰池     │         │
 *   │     （对手棋子向上堆）    └──────────────┘         │
 *   │  ───────────── 轮次/阶段 ─────────────           │
 *   │     （玩家棋子向下堆）                             │
 *   │  对手牌                     玩家牌                │
 *   │ ┌──────────┐                                      │
 *   │ │ 玩家机位  │  玩家骰池              日志           │
 *   └────────────────────────────────────────────────┘
 *
 * 只吃 FDiceMatchSnapshot，不做规则计算（规则在 UDiceScoreLibrary）。
 * bAutoBuildDefaultLayout = true 且蓝图没有设计器布局时，自己搭这套默认布局。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 对局 HUD"))
class DICEMINIGAME_API UDiceHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UDiceBoardWidget> BoardWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UDicePoolWidget> PoolWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UDiceCameraPaneWidget> PaneWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UDiceCharacterPlateWidget> PlateWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bAutoBuildDefaultLayout = true;

	/**
	 * 子控件强制用 C++ 原生类（棋盘 / 列 / 骰子格 / 骰池 / 角色牌）。
	 * 打开时忽略蓝图里配的 *WidgetClass —— 这样换皮不会因为旧 WBP 的设计器布局
	 * 悄悄绕过新外观；要自己摆布局就关掉它。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bUseNativeChildWidgets = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD", meta = (ClampMin = "1"))
	int32 MaxLogLines = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText PlayerName = FText::FromString(TEXT("圣羊"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	FText OpponentName = FText::FromString(TEXT("拉陶鼠"));

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FDiceMatchSnapshot Snapshot;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceBoardWidget> OpponentBoard;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceBoardWidget> PlayerBoard;

	/** 玩家骰池（左下）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDicePoolWidget> PlayerPool;

	/** 对手骰池（右上）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDicePoolWidget> OpponentPool;

	/** 玩家机位窗（左下）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceCameraPaneWidget> PlayerPane;

	/** 对手机位窗（右上）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceCameraPaneWidget> OpponentPane;

	/** 玩家角色牌（左侧）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceCharacterPlateWidget> PlayerPlate;

	/** 对手角色牌（右侧）。 */
	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UDiceCharacterPlateWidget> OpponentPlate;

	UPROPERTY(BlueprintAssignable, Category = "HUD")
	FDiceHUDColumnClickedSignature OnColumnClicked;

	UPROPERTY(BlueprintAssignable, Category = "HUD")
	FDiceHUDDiePickedSignature OnDiePicked;

	/** 用一个快照刷新整个 HUD。 */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void RefreshMatch(const FDiceMatchSnapshot& InSnapshot);

	UFUNCTION(BlueprintPure, Category = "HUD")
	const FDiceMatchSnapshot& GetSnapshot() const { return Snapshot; }

	/** 绑定掷骰台输出的两张机位图。 */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetCameraTextures(UTextureRenderTarget2D* InPlayerRenderTarget, UTextureRenderTarget2D* InOpponentRenderTarget);

	/** 掷骰开演：两个机位窗显影。 */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void PlayRollReveal(int32 Side = -1);

	/** 屏幕中央大字提示（「第 N 轮」「机会来了」这类）。 */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void PlayCallout(const FText& Text, float HoldSeconds = 1.1f);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void AddLogLine(const FText& Line);

	/** 演示数据：GDD 20.2 的第 3 轮（P1 骰池 D8·7 / D6·5，P2 骰池 D10·3 / D4·2）。 */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void LoadDemoMatch();

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void PreviewPlacement(int32 PlayerIndex, int32 ColumnIndex, EDicePreviewState State, int32 Row = -1);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ClearPreviews();

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> RoundText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> TurnText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> PhaseText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> ScoreStripText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> LogText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UTextBlock> CalloutText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UBorder> CalloutBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UBorder> Background;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "HUD")
	TObjectPtr<UVerticalBox> RootBox;

	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnMatchRefreshed();

	UFUNCTION()
	void HandleBoardColumnClicked(int32 PlayerIndex, int32 ColumnIndex);

	UFUNCTION()
	void HandlePoolDiePicked(int32 PoolOwnerIndex, int32 PoolIndex, int32 DieId);

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BackgroundMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SlabMID;

	UPROPERTY()
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY()
	TObjectPtr<UBorder> SlabPanel;

	public:
	DECLARE_MULTICAST_DELEGATE(FEndAction);
	FEndAction OnRematch, OnReconfigure;
	void ShowEndActions();
private:
	UPROPERTY() TObjectPtr<class UHorizontalBox> EndActions;
	UFUNCTION() void RematchClicked() { OnRematch.Broadcast(); }
	UFUNCTION() void SetupClicked() { OnReconfigure.Broadcast(); }
	int32 LastRound = INDEX_NONE;
	int32 CalloutHandle = INDEX_NONE;

	void BuildDefaultLayout();
	/** 骰池长在机位窗里，机位窗的树晚一步才建，所以在这里懒取一次。 */
	void ResolvePools();
	void RefreshTexts();
	void RefreshBoards();
	void ApplyTurnStates();
	void HandleColumnHover(int32 Side, int32 Column, bool bEnter);
	void RefreshPlacementPreview();
	int32 HoverSide = INDEX_NONE;
	int32 HoverColumn = INDEX_NONE;
	TMap<FIntVector,EDicePreviewState> ActiveMarks;
	void ApplyMarks(TMap<FIntVector,EDicePreviewState>&& Next);
	void UpdateBoardCellSize(UDiceBoardWidget* Board);
};
