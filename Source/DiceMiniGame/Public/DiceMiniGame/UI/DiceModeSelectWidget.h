// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DiceGameModeType.h"
#include "DiceModeSelectWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceModeChosenSignature, EDiceGameModeType, GameMode);

/**
 * 挑战模式选择（开局设置之前的一步）：单人 AI / 双人同屏 / 局域网联机（预留）。
 * 大按钮 + 一行说明，桌面与触屏通用。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 模式选择"))
class DICEMINIGAME_API UDiceModeSelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Mode")
	FDiceModeChosenSignature OnModeChosen;

	/** 局域网是否可选（未实现时置灰）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mode")
	bool bEnableLanOption = false;

	UFUNCTION(BlueprintCallable, Category = "Mode")
	void ChooseMode(EDiceGameModeType InMode);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION()
	void HandleSinglePlayer();

	UFUNCTION()
	void HandleLocalCoop();

	UFUNCTION()
	void HandleLan();

private:
	void BuildLayout();

	UPROPERTY()
	TObjectPtr<UTextBlock> HintText;

	bool bLayoutBuilt = false;
};
