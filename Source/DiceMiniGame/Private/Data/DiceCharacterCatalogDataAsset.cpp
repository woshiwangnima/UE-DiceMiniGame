// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Data/DiceCharacterCatalogDataAsset.h"

#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

namespace DiceCharacterPrivate
{
	static FDiceSkillDefinition MakeSkill(const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, const bool bActive, const int32 Charges = 0)
	{
		FDiceSkillDefinition Skill;
		Skill.SkillId = FName(Id);
		Skill.Name = FText::FromString(Name);
		Skill.Description = FText::FromString(Desc);
		Skill.bActive = bActive;
		Skill.Charges = FMath::Max(0, Charges);
		return Skill;
	}

	static FDiceCharacterDefinition MakeCharacter(
		const TCHAR* Id, const TCHAR* Name, const TCHAR* Tagline, const FLinearColor& Color,
		const FDiceBagConfig& Bag, const TArray<int32>& Shape, const bool bFree, const bool bImmune, const int32 ExtraRolls,
		const TArray<FDiceSkillDefinition>& Skills)
	{
		FDiceCharacterDefinition Def;
		Def.CharacterId = FName(Id);
		Def.DisplayName = FText::FromString(Name);
		Def.Tagline = FText::FromString(Tagline);
		Def.AccentColor = Color;
		Def.Bag = Bag;
		Def.DefaultShape = Shape;
		Def.bFreePlacement = bFree;
		Def.bBottomImmune = bImmune;
		Def.ExtraRolls = ExtraRolls;
		Def.Skills = Skills;
		return Def;
	}
}

UDiceCharacterCatalogDataAsset::UDiceCharacterCatalogDataAsset()
{
	using namespace DiceCharacterPrivate;

	const FDiceBagConfig Bag = UDiceRollLibrary::MakeDefaultBag();
	Characters.Add(MakeCharacter(TEXT("lamb"), TEXT("圣羊"), TEXT("无技能"), FLinearColor::White, Bag, {3,3,3}, false, false, 0, {}));
	Characters.Add(MakeCharacter(TEXT("mason"), TEXT("石匠"), TEXT("石基"), FLinearColor::Gray, Bag, {3,3,3}, false, false, 0,
		{MakeSkill(TEXT("foundation"), TEXT("石基"), TEXT("首次每列都有骰子时，锁定己方点数最高的一枚，直到本局结束都不可销毁、不可移动。"), false)}));
	Characters.Add(MakeCharacter(TEXT("cat"), TEXT("灵猫"), TEXT("轻步"), FLinearColor(0.4f,0.8f,1.f), Bag, {3,3,3}, true, false, 0,
		{MakeSkill(TEXT("agility"), TEXT("轻步"), TEXT("额外携带一枚 D20；可放在任意空格，落子后不可移动。"), false)}));
	Characters.Add(MakeCharacter(TEXT("gambler"), TEXT("赌徒鼠"), TEXT("再赌一次"), FLinearColor(0.8f,0.5f,0.9f), Bag, {3,3,3}, false, false, 0,
		{MakeSkill(TEXT("redraw"), TEXT("再赌一次"), TEXT("自己行动时点击头像，归还并重抽己方整个骰池。每局三次。"), true, 3)}));
	Characters.Add(MakeCharacter(TEXT("oracle"), TEXT("巫祝"), TEXT("祈骰"), FLinearColor(0.6f,0.7f,1.f), Bag, {3,3,3}, false, false, 1,
		{MakeSkill(TEXT("blessing"), TEXT("祈骰"), TEXT("每轮额外抽取一枚骰子，不超过自己携带的总数。"), false)}));
}

const FDiceCharacterDefinition& UDiceCharacterCatalogDataAsset::Get(const int32 Index) const
{
	static const FDiceCharacterDefinition Fallback;
	if (!Characters.IsValidIndex(Index))
	{
		return Characters.Num() > 0 ? Characters[0] : Fallback;
	}
	return Characters[Index];
}
