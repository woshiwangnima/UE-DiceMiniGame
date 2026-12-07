// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceVisualConfig.generated.h"

class UStaticMesh;

/**
 * 单个骰型的表现参数（数据驱动）。对齐 GDD 11.1 美术方向与 16.4 物理参数。
 * 真模型接进来之前，用基本体 + 颜色区分骰型。
 */
USTRUCT(BlueprintType)
struct FDiceVisualConfig
{
	GENERATED_BODY()

	/** 网格（为空则用引擎基本体，按骰型自动挑）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	TObjectPtr<UStaticMesh> Mesh = nullptr;

	/** 统一缩放（基本体边长 100）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FVector Scale = FVector(0.42f, 0.42f, 0.42f);

	/** 材质染色（GDD 12.4：D4 白 / D6 金 / D8 蓝 / D10 红）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FLinearColor Color = FLinearColor::White;

	/** 物理：质量（kg）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.01"))
	float Mass = 1.5f;

	/** 物理：弹性（低反弹，GDD 16.4）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0", ClampMax = "1"))
	float Restitution = 0.22f;

	/** 物理：摩擦（高摩擦，GDD 16.4）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0", ClampMax = "1"))
	float Friction = 0.9f;
};
