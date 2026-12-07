// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DicePreviewState.generated.h"

/** 悬停/落子预览状态。对齐 GDD 6.4 与 README「看预览」。 */
UENUM(BlueprintType)
enum class EDicePreviewState : uint8
{
	/** 无预览 */
	None		UMETA(DisplayName = "无"),
	/** 合法落点（高亮） */
	Legal		UMETA(DisplayName = "合法"),
	/** 会被摧毁（标红 ✕） */
	Doomed		UMETA(DisplayName = "将被摧毁"),
	/** 底部免疫抵挡（金色「免」） */
	Immune		UMETA(DisplayName = "免疫抵挡")
};
