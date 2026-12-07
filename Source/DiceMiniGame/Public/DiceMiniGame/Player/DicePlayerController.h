// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DicePlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDiceUIActionSignature);

/**
 * 标准输入层：UI 驱动游戏的 PlayerController。
 *
 * 职责：
 *   1. 进入「UI 可交互」输入模式（GameAndUI + 显示光标 + 把焦点交给 HUD 控件）；
 *   2. 提供语义化的输入事件（跳过表演 / 取消选择 / 回到设置），UI 只订阅事件不关心键位；
 *   3. 有 Enhanced Input 资产（IMC + IA）就用它，没有就回退到按键绑定 —— 两种都是标准做法。
 *
 * 注意：UMG 的点选走 Slate 命中测试，不需要额外输入动作；
 * 这里的动作是「有语义的快捷键」，由 HUD / 对局入口订阅。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice PlayerController"))
class DICEMINIGAME_API ADicePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADicePlayerController();

	/** 可选的 Enhanced Input 映射上下文（留空则只用按键绑定）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputMappingContext> InputContext;

	/** 跳过掷骰表演。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> SkipPresentationAction;

	/** 取消当前选骰。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> CancelSelectionAction;

	/** 回到开局设置。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> RestartAction;

	/** 跳过表演（空格 / Enhanced Input）。 */
	UPROPERTY(BlueprintAssignable, Category = "Input")
	FDiceUIActionSignature OnSkipPresentation;

	/** 取消选骰（右键 / Esc）。 */
	UPROPERTY(BlueprintAssignable, Category = "Input")
	FDiceUIActionSignature OnCancelSelection;

	/** 回到开局设置（Esc / Backspace）。 */
	UPROPERTY(BlueprintAssignable, Category = "Input")
	FDiceUIActionSignature OnRestartToSetup;

	/** 进入 UI 输入模式；FocusWidget 留空则只显示光标。 */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void EnterUIInputMode(UWidget* FocusWidget);

	/** 回到纯游戏输入模式（例如未来做 3D 操作时）。 */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void EnterGameInputMode();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UFUNCTION()
	void HandleSkipPressed();

	UFUNCTION()
	void HandleCancelPressed();

	UFUNCTION()
	void HandleRestartPressed();
};
