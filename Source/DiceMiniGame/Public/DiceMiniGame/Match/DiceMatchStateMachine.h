// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Match/DicePlayerInventory.h"
#include "DiceMiniGame/Types/DiceBagState.h"
#include "DiceMiniGame/Types/DiceMatchSnapshot.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceMiniGame/Types/MatchRules.h"
#include "DiceMatchStateMachine.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceSnapshotChangedSignature, const FDiceMatchSnapshot&, Snapshot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDiceMatchFinishedSignature, int32, WinnerIndex, const FText&, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceRoundStartedSignature, const TArray<FDicePoolState>&, Pools);

/**
 * 对局状态机（GDD 3 / 4.3 / 5.3 / 6.3 / 7）：
 *
 *   掷骰 → P1 选骰落子 → P2 选骰落子→ 结算（摧毁 / 计分）→ 下一轮
 *   终局：任意一方填满棋盘 / 双方均无合法落点 → 比总分（平局比单列最高分，再比摧毁数）
 *
 * 纯逻辑：不碰 UI、不碰物理。掷骰结果由 UDiceRollLibrary 预先给出，表现层只负责演。
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 对局状态机"))
class DICEMINIGAME_API UDiceMatchStateMachine : public UObject
{
	GENERATED_BODY()

public:
	/** 快照变化（UI 刷新入口）。 */
	UPROPERTY(BlueprintAssignable, Category = "Match")
	FDiceSnapshotChangedSignature OnSnapshotChanged;

	/** 新一轮掷骰：宿主拿 Pools 去播放物理表演，播完调用 NotifyRollPresentationFinished()。 */
	UPROPERTY(BlueprintAssignable, Category = "Match")
	FDiceRoundStartedSignature OnRoundStarted;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FRedrawPresentation, const TArray<FDicePoolState>&, int32);
	FRedrawPresentation OnRedrawPresentation;

	/** 终局。 */
	UPROPERTY(BlueprintAssignable, Category = "Match")
	FDiceMatchFinishedSignature OnMatchFinished;

	// ---------------- 生命周期 ----------------

	/** 开局：双方骰袋 + 双方棋盘形状 + 规则 + 种子。 */
	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartMatch(const FDiceBagConfig& PlayerBag, const FDiceBagConfig& OpponentBag, const TArray<int32>& PlayerHeights, const TArray<int32>& OpponentHeights, const FMatchRules& InRules, int32 Seed);

	/** 物理表演结束回调 → 进入选骰阶段。 */
	UFUNCTION(BlueprintCallable, Category = "Match")
	void NotifyRollPresentationFinished();

	// ---------------- 选骰 ----------------

	/** 选择或改选己方骰子，不消耗骰子；合法落子才换手。 */
	UFUNCTION(BlueprintCallable, Category = "Match")
	bool PickDie(int32 PoolOwner, int32 DieId);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void CancelSelection();

	// ---------------- 放置 ----------------

	/** 当前放置者把待放骰子放进第 Column 列。 */
	UFUNCTION(BlueprintCallable, Category = "Match")
	bool PlaceAt(int32 Column, int32 RequestedRow = -1);

	bool Redraw(int32 Side);

	/** 当前放置者是否还有合法落点（棋盘未满时恒为 true）。 */
	UFUNCTION(BlueprintPure, Category = "Match")
	bool HasLegalPlacement() const;

	// ---------------- 查询 ----------------

	UFUNCTION(BlueprintPure, Category = "Match")
	const FDiceMatchSnapshot& GetSnapshot() const { return Snapshot; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsFinished() const { return CurrentPhase == EDicePhase::End; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetWinner() const { return WinnerIndex; }

	/** 放置阶段当前该谁放（0/1）；非放置阶段返回 -1。 */
	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetPlacingSide() const;

	/** 选中待落子的骰子（-1 = 无）。 */
	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetPendingDieId() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	EDicePhase GetPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetRound() const { return Round; }

	// ---------------- AI 决策查询 ----------------

	/** 选骰：返回骰池归属，DieId 从 OutDieId 取；无骰可选取 -1。 */
	UFUNCTION(BlueprintCallable, Category = "Match|AI")
	int32 AiChoosePoolDie(int32& OutDieId) const;

	/** 放置：返回列索引；无合法落点返回 -1。 */
	UFUNCTION(BlueprintCallable, Category = "Match|AI")
	int32 AiChooseColumn() const;

private:
	// ---- 状态 ----
	UPROPERTY()
	FDiceMatchSnapshot Snapshot;

	TArray<FDicePlayerInventory> Inventories;

	EDicePhase CurrentPhase = EDicePhase::End;
	int32 Round = 0;
	int32 CurrentPicker = 0;
	int32 Seed = 20261207;
	int32 DieIdCounter = 0;
	int32 WinnerIndex = INDEX_NONE;

	/** 双方累计摧毁数量（平局判定的第二顺位）。 */
	bool bMasonTriggered[2] = {};
	int32 DestroyedCounts[2] = { 0, 0 };

	// ---- 内部 ----
	void BeginRound();
	void Broadcast();
	void PublishInventories();
	void SetPhase(EDicePhase Phase);
	int32 GetOtherSide(int32 Side) const { return 1 - Side; }
	void FinishMatch(const FText& Reason);
	FText MakeDestroyLog(int32 Attacker, int32 Column, const TArray<int32>& DestroyedIndices) const;
};
