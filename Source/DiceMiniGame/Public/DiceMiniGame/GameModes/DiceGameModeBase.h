// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DiceGameModeBase.generated.h"

class ADiceMatchBootstrapActor;
class ADicePlayerController;

/**
 * 默认 GameMode：开局自动生成对局入口（ADiceMatchBootstrapActor）。
 *
 * 这样「接入游戏」不依赖关卡里手动摆 Actor —— 任意空关卡 + 本项目 GameMode 就能跑，
 * 也避免多人协作时和关卡资产冲突。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 对局 GameMode"))
class DICEMINIGAME_API ADiceGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADiceGameModeBase();

	/** 入口 Actor 类（默认 ADiceMatchBootstrapActor）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	TSubclassOf<ADiceMatchBootstrapActor> BootstrapActorClass;

	/** 入口 Actor 生成位置。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	FVector BootstrapLocation = FVector::ZeroVector;

	UFUNCTION(BlueprintPure, Category = "Dice")
	ADiceMatchBootstrapActor* GetBootstrap() const { return SpawnedBootstrap; }

protected:
	virtual void StartPlay() override;

private:
	UPROPERTY()
	TObjectPtr<ADiceMatchBootstrapActor> SpawnedBootstrap;
};
