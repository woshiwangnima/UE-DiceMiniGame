// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DiceStageConfigDataAsset.generated.h"

class ADicePhysicsDie;
class UDiceVisualSetDataAsset;

/**
 * 掷骰台 / 机位 / 投掷参数的配置（数据驱动）。
 * 竞技场尺寸与机位覆盖范围必须一致：HalfLengthX / HalfWidthY 决定档边，
 * 机位高度按 FOV 换算成正好覆盖半个竞技场。
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 掷骰台配置"))
class DICEMINIGAME_API UDiceStageConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UDiceStageConfigDataAsset();

	// ---- 竞技场 ----

	/** 半长（X）：玩家 / 对手各占一半。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = "100"))
	float HalfLengthX = 320.f;

	/** 半宽（Y）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = "100"))
	float HalfWidthY = 240.f;

	/** 档边高度。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = "10"))
	float WallHeight = 150.f;

	// ---- 机位 ----

	/** 机位高度（俯视）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "50"))
	float CameraHeight = 290.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "20", ClampMax = "110"))
	float CameraFOV = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "128"))
	int32 RenderTargetSize = 512;

	// ---- 灯光 ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting")
	float TopLightIntensity = 30000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting")
	float AmbientLightIntensity = 2600.f;

	// ---- 骰子与表演 ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	float DieRadius = 62.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice", meta = (ClampMin = "0.5"))
	float MaxPresentationTime = 4.5f;

	/** 角速度低于该值（度/秒）开始吸附。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice", meta = (ClampMin = "1"))
	float SettleAngularSpeedThreshold = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice", meta = (ClampMin = "0"))
	float MinRollTime = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice", meta = (ClampMin = "0"))
	float MaxRollTime = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice", meta = (ClampMin = "0.05", ClampMax = "0.6"))
	float SettleBlendTime = 0.22f;

	/** 骰子 Actor 类（留空 = ADicePhysicsDie）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	TSubclassOf<ADicePhysicsDie> DieActorClass;

	/** 骰型表现配置（留空 = 内置默认）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	TObjectPtr<UDiceVisualSetDataAsset> VisualSet;

	static const TCHAR* GetDefaultAssetPath()
	{
		return TEXT("/Game/Data/DA_DiceStageConfig.DA_DiceStageConfig");
	}
};
