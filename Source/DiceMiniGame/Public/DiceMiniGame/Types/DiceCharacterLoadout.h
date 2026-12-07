// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceCharacterLoadout.generated.h"

/** 角色配置：骰袋、棋盘形状、被动。对齐 GDD 8.1 / 8.3。 */
USTRUCT(BlueprintType)
struct FDiceCharacterLoadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FText DisplayName;

	/** 骰袋权重（启动时归一化，总和不必为 1）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TMap<EDiceType, float> DiceBagWeights;

	/** 棋盘形状 = 每列高度，如 [4,3,2]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TArray<int32> ColumnHeights;

	/** 自由放置（可悬空指定格位）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	bool bFreePlacement = false;

	/** 底部免疫（每列最低一枚不被摧毁）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	bool bBottomImmune = false;

	/** 骰池额外投入数量（GDD 4.3「增加投掷次数」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	int32 ExtraRolls = 0;
};
