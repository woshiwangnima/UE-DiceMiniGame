// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DiceMiniGame/Data/DiceVisualConfig.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceVisualSetDataAsset.generated.h"

/**
 * 骰型表现配置表（PrimaryDataAsset，数据驱动）。对齐 GDD 16.2。
 * 在内容浏览器里新建 DataAsset → 选本类 → 按骰型填 Mesh/颜色/物理参数。
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 表现配置表"))
class DICEMINIGAME_API UDiceVisualSetDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	TMap<EDiceType, FDiceVisualConfig> Visuals;

	/** 查配置；没有就返回 nullptr，调用方用默认值兜底。 */
	const FDiceVisualConfig* Find(const EDiceType Type) const
	{
		return Visuals.Find(Type);
	}
};
