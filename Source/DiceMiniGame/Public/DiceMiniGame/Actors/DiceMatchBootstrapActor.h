// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceMiniGame/Enums/DiceGameModeType.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DiceMatchSetup.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceMatchBootstrapActor.generated.h"

class ADiceRollTableView;
class UDiceModeSelectWidget;
class UDiceHUDWidget;
class UDiceMatchStateMachine;
class UDiceSetupWidget;

/**
 * 游戏入口：开局设置 → 对局。
 *
 * 流程：
 *   1. BeginPlay 弹出 UDiceSetupWidget（携带骰子数量 / 逐面权重 / 每轮抽取数）；
 *   2. 玩家点「开始对局」→ 用配置好的骰袋创建掷骰台、HUD、掷骰导演；
 *   3. 掷骰台真物理表演，结果由导演按权重预先算出；
 *   4. 对局中可随时 RestartToSetup() 回到设置界面。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 对局入口"))
class DICEMINIGAME_API ADiceMatchBootstrapActor : public AActor
{
	GENERATED_BODY()

public:
	ADiceMatchBootstrapActor();

	/** 模式选择界面（留空自动加载 WBP_DiceModeSelect / C++ 版）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TSubclassOf<UDiceModeSelectWidget> ModeSelectWidgetClass;

	/** 开局设置界面（留空用 C++ 的 UDiceSetupWidget）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TSubclassOf<UDiceSetupWidget> SetupWidgetClass;

	/** 对局 HUD（通常指向 WBP_DiceHUD）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TSubclassOf<UDiceHUDWidget> HUDWidgetClass;

	/** 掷骰台（留空用 C++ 的 ADiceRollTableView）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TSubclassOf<ADiceRollTableView> RollTableViewClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	FVector StageOffset = FVector(0.f, 0.f, 0.f);

	/** 对手骰袋（留空 = 圣羊默认骰袋）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	FDiceBagConfig OpponentBag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	int32 MatchSeed = 20261207;

	/** 开局默认棋盘（9 格 3-3-3）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TArray<int32> PlayerBoardHeights = { 3, 3, 3 };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	TArray<int32> OpponentBoardHeights = { 3, 3, 3 };

	/** 对手由 AI 托管（单人可玩）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	bool bAiOpponent = true;

	/** 进入选骰阶段时打印一次骰池命中测试诊断（排查「点不到骰子」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	bool bLogPoolHitTest = false;

	/** 跳过开局设置，直接用 DA_DiceSetupConfig 的默认骰袋开局（调试/自动跑局用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	bool bSkipSetup = false;

	/** 连玩家侧也交给 AI（自动跑完整局，用于验证规则 / 截图）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap")
	bool bAiPlaysBothSides = false;

	/** AI 每步的思考延时（秒），纯表演节奏。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bootstrap", meta = (ClampMin = "0"))
	float AiThinkDelay = 0.7f;

	/** 回到开局设置（销毁当前对局）。 */
	UFUNCTION(BlueprintCallable, Category = "Bootstrap")
	void RestartToSetup();

	UFUNCTION(BlueprintPure, Category = "Bootstrap")
	UDiceHUDWidget* GetHUD() const { return HUD; }

	UFUNCTION(BlueprintPure, Category = "Bootstrap")
	bool IsMatchRunning() const { return bMatchRunning; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleModeChosen(EDiceGameModeType GameMode);

	UFUNCTION()
	void HandleStartRequested();

	UFUNCTION()
	void HandleRollFinished(bool bSkipped);

	UFUNCTION()
	void HandleSnapshotChanged(const FDiceMatchSnapshot& InSnapshot);

	UFUNCTION()
	void HandleRoundStarted(const TArray<FDicePoolState>& Pools);
	void PresentPools(const TArray<FDicePoolState>& Pools, int32 Side);

	UFUNCTION()
	void HandleMatchFinished(int32 WinnerIndex, const FText& Reason);

	UFUNCTION()
	void HandleDiePicked(int32 PoolOwnerIndex, int32 PoolIndex, int32 DieId);

	UFUNCTION()
	void HandleColumnClicked(int32 PlayerIndex, int32 ColumnIndex);

	/** AI 一步（选骰或放置）。 */
	UFUNCTION()
	void RunAiStep();

	// ---- 输入事件（来自 ADicePlayerController） ----

	UFUNCTION()
	void HandleSkipInput();

	UFUNCTION()
	void HandleCancelInput();

	UFUNCTION()
	void HandleRestartInput();

private:
	FDiceBagConfig LastPlayerBag, LastOpponentBag;
	FDiceMatchSetup LastSetup;
	void Rematch();
	void Reconfigure();
	void UsePortrait(int32 Side);
	void ShowModeSelect();
	void ShowSetup();
	void StartMatch(const FDiceBagConfig& PlayerBag, const FDiceBagConfig& InOpponentBag, const FDiceMatchSetup& Setup);
	void TeardownMatch();

	void ApplyInputMode(bool bUIOnly);

	UPROPERTY()
	TObjectPtr<UDiceModeSelectWidget> ModeWidget;

	UPROPERTY()
	TObjectPtr<UDiceSetupWidget> SetupWidget;

	/** 模式选择结果。 */
	EDiceGameModeType SelectedGameMode = EDiceGameModeType::SinglePlayerAI;

	UPROPERTY()
	TObjectPtr<UDiceHUDWidget> HUD;

	UPROPERTY()
	TObjectPtr<ADiceRollTableView> RollTable;


	UPROPERTY()
	TObjectPtr<UDiceMatchStateMachine> Match;

	bool bMatchRunning = false;
	bool bAiStepScheduled = false;
	FTimerHandle AiTimerHandle;

	bool IsAiTurn() const;
	void ScheduleAiStepIfNeeded();
	void LogPoolHitTest();
	void ApplySnapshotToHUD(const FDiceMatchSnapshot& InSnapshot);
};
