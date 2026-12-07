// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceRollLibrary.generated.h"

/**
 * 掷骰后端：按骰袋配置生成结果（权重 / 不放回抽取）。
 * 对齐 GDD 5.5 / 16.2 / 16.3 —— 结果先于动画生成，表现层只负责「演出来」。
 */
UCLASS()
class DICEMINIGAME_API UDiceRollLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 默认骰袋：D6=2 / D8=4 / D10=3 / D12=1，每轮抽 2，面权重均分。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static FDiceBagConfig MakeDefaultBag();

	/** 把某个骰型的面权重设成「均分 / 1 级(第 i 面 = i) / 2 级(第 i 面 = i²)」。Level = 0/1/2。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static void ApplyFaceWeightPreset(UPARAM(ref) FDiceBagConfig& Bag, EDiceType Type, int32 Level);

	/** 对全部骰型应用面权重预设。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static void ApplyFaceWeightPresetToAll(UPARAM(ref) FDiceBagConfig& Bag, int32 Level);

	/** 按面权重抽点数（1..面数）。权重缺失/非法时退化为均分。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static int32 PickFace(EDiceType Type, const FDiceBagConfig& Bag, UPARAM(ref) FRandomStream& Stream);

	/** 按骰池数量不放回抽取骰型（数量 ≤ 骰池总数）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static TArray<EDiceType> DrawTypes(const FDiceBagConfig& Bag, UPARAM(ref) FRandomStream& Stream);

	/** 生成一方的骰池。DieIdCounter 会被就地累加，保证全局唯一。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static FDicePoolState RollPool(const FDiceBagConfig& Bag, int32 OwnerIndex, UPARAM(ref) FRandomStream& Stream, UPARAM(ref) int32& DieIdCounter);

	/** 生成双方骰池（顺序：P0、P1）。同一 Seed 完全可复现（GDD 16.3）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Roll")
	static TArray<FDicePoolState> RollBothPools(const FDiceBagConfig& Bag0, const FDiceBagConfig& Bag1, int32 Seed, UPARAM(ref) int32& DieIdCounter);
};
