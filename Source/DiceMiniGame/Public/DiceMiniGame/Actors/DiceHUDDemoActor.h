// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceHUDDemoActor.generated.h"

class ADiceRollTableView;
class UDiceHUDWidget;
class UDiceRollDirector;

/**
 * 演示入口：把「掷骰台 + 双机位 + HUD」串起来跑一轮。
 *
 * 流程（对齐 GDD 6.1 / 16.3）：
 *   1. 生成掷骰台（ADiceRollTableView），拿到玩家 / 对手两张机位 RenderTarget；
 *   2. 后端导演（UDiceRollDirector）按骰袋权重算出双方骰池结果；
 *   3. 掷骰台用真实物理抛掷这些骰子，结束吸附到「结果朝上」；
 *   4. HUD 显示机位画面 + 双方骰池 + 棋盘演示数据。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice HUD 演示 Actor"))
class DICEMINIGAME_API ADiceHUDDemoActor : public AActor
{
	GENERATED_BODY()

public:
	ADiceHUDDemoActor();

	/** HUD 控件类，通常指向 WBP_DiceHUD。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	TSubclassOf<UDiceHUDWidget> HUDWidgetClass;

	/** 掷骰台类，留空用 C++ 的 ADiceRollTableView。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	TSubclassOf<ADiceRollTableView> RollTableViewClass;

	/** 掷骰台相对本 Actor 的偏移（默认往 -Z 放，避开镜头正前方）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	FVector StageOffset = FVector(0.f, 0.f, 0.f);

	/** 开局是否自动跑一轮掷骰。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	bool bAutoRollOnBeginPlay = true;

	/** 对局种子（同种子可复现）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	int32 MatchSeed = 20261207;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice Demo")
	int32 ZOrder = 10;

	UFUNCTION(BlueprintPure, Category = "Dice Demo")
	UDiceHUDWidget* GetHUD() const { return HUD; }

	UFUNCTION(BlueprintPure, Category = "Dice Demo")
	ADiceRollTableView* GetRollTable() const { return RollTable; }

	/** 手动再掷一轮（蓝图按钮可调）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice Demo")
	void RollNewRound();

	/** 跳过掷骰表演。 */
	UFUNCTION(BlueprintCallable, Category = "Dice Demo")
	void SkipRollPresentation();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleRollFinished(bool bSkipped);

private:
	UPROPERTY()
	TObjectPtr<UDiceHUDWidget> HUD;

	UPROPERTY()
	TObjectPtr<ADiceRollTableView> RollTable;

	UPROPERTY()
	TObjectPtr<UDiceRollDirector> Director;
};
