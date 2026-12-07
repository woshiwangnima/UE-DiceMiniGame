// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Data/DiceSetupConfigDataAsset.h"

#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

UDiceSetupConfigDataAsset::UDiceSetupConfigDataAsset()
{
	DiceTypes = DiceType::GetCanonicalTypes();

	DefaultPlayerBag = UDiceRollLibrary::MakeDefaultBag();
	DefaultOpponentBag = UDiceRollLibrary::MakeDefaultBag();

	TitleText = FText::FromString(TEXT("骰局 · 开局设置"));
	PlayerTabText = FText::FromString(TEXT("玩家"));
	OpponentTabText = FText::FromString(TEXT("对手"));
	StartButtonText = FText::FromString(TEXT("开始对局"));
	CountHeaderText = FText::FromString(TEXT("骰池数量"));
	DrawHeaderText = FText::FromString(TEXT("每轮抽取"));
	FaceHeaderText = FText::FromString(TEXT("各面抽取权重"));
}
