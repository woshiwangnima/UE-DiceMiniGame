// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/GameModes/DiceGameModeBase.h"

#include "DiceMiniGame/Actors/DiceMatchBootstrapActor.h"
#include "DiceMiniGame/Player/DicePlayerController.h"
#include "DiceMiniGame/Logging/DiceLog.h"
#include "Engine/World.h"

ADiceGameModeBase::ADiceGameModeBase()
{
	PrimaryActorTick.bCanEverTick = false;
	BootstrapActorClass = ADiceMatchBootstrapActor::StaticClass();

	// 纯 UI 游戏：不生成 DefaultPawn（它是引擎的球体网格 WithGrid 材质，
	// 没有 PlayerStart 时会生成在原点 = 竞技场正中，两个机位里都能看到那颗「圆球」）
	DefaultPawnClass = nullptr;
	bStartPlayersAsSpectators = false;
	// 标准输入层：UI 驱动 + 显示光标 + 语义化按键
	PlayerControllerClass = ADicePlayerController::StaticClass();
}

void ADiceGameModeBase::StartPlay()
{
	Super::StartPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UClass* BootstrapClass = BootstrapActorClass ? BootstrapActorClass.Get() : ADiceMatchBootstrapActor::StaticClass();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnedBootstrap = World->SpawnActor<ADiceMatchBootstrapActor>(BootstrapClass, BootstrapLocation, FRotator::ZeroRotator, Params);

	if (!SpawnedBootstrap)
	{
		UE_LOG(LogDice, Error, TEXT("对局入口生成失败：%s"), *GetNameSafe(BootstrapClass));
		return;
	}

	UE_LOG(LogDice, Log, TEXT("对局入口已生成：%s"), *GetNameSafe(BootstrapClass));
}
