// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

#include "DiceMiniGame/Logging/DiceLog.h"

namespace DiceRollPrivate
{
	static TArray<float> BuildUniformWeights(const EDiceType Type)
	{
		TArray<float> Weights;
		Weights.Init(1.f, DiceType::GetSides(Type));
		return Weights;
	}

	static FDiceFaceWeightSet MakeUniformSet(const EDiceType Type)
	{
		FDiceFaceWeightSet Set;
		Set.Weights = BuildUniformWeights(Type);
		return Set;
	}

	static const TArray<float>* FindValidWeights(const FDiceBagConfig& Bag, const EDiceType Type)
	{
		const FDiceFaceWeightSet* Set = Bag.FaceWeights.Find(Type);
		if (!Set || Set->Weights.Num() != DiceType::GetSides(Type))
		{
			return nullptr;
		}

		float Sum = 0.f;
		for (const float Weight : Set->Weights)
		{
			Sum += FMath::Max(0.f, Weight);
		}
		return Sum > 0.f ? &Set->Weights : nullptr;
	}
}

FDiceBagConfig UDiceRollLibrary::MakeDefaultBag()
{
	FDiceBagConfig Bag;
	Bag.DrawCount = 2;

	// 默认骰袋：D6 / D8 / D10 / D12（都是中心对称多面体，贴面稳定、读数可靠）。
	// 数值本身可在 DA_DiceSetupConfig 数据资产里覆盖。
	Bag.TypeCounts.Add(EDiceType::D6, 2);
	Bag.TypeCounts.Add(EDiceType::D8, 4);
	Bag.TypeCounts.Add(EDiceType::D10, 3);
	Bag.TypeCounts.Add(EDiceType::D12, 1);

	Bag.FaceWeights.Add(EDiceType::D6, DiceRollPrivate::MakeUniformSet(EDiceType::D6));
	Bag.FaceWeights.Add(EDiceType::D8, DiceRollPrivate::MakeUniformSet(EDiceType::D8));
	Bag.FaceWeights.Add(EDiceType::D10, DiceRollPrivate::MakeUniformSet(EDiceType::D10));
	Bag.FaceWeights.Add(EDiceType::D12, DiceRollPrivate::MakeUniformSet(EDiceType::D12));
	Bag.FaceWeights.Add(EDiceType::D20, DiceRollPrivate::MakeUniformSet(EDiceType::D20));
	return Bag;
}

void UDiceRollLibrary::ApplyFaceWeightPreset(FDiceBagConfig& Bag, const EDiceType Type, const int32 Level)
{
	const int32 Sides = DiceType::GetSides(Type);
	if (Sides <= 0)
	{
		return;
	}

	FDiceFaceWeightSet Set;
	Set.Weights.Reserve(Sides);
	for (int32 Face = 1; Face <= Sides; ++Face)
	{
		// Level 0 = 均分，1 = 第 i 面权重 i，2 = i²
		Set.Weights.Add(Level <= 0 ? 1.f : FMath::Pow(static_cast<float>(Face), static_cast<float>(Level)));
	}
	Bag.FaceWeights.Add(Type, MoveTemp(Set));
}

void UDiceRollLibrary::ApplyFaceWeightPresetToAll(FDiceBagConfig& Bag, const int32 Level)
{
	ApplyFaceWeightPreset(Bag, EDiceType::D6, Level);
	ApplyFaceWeightPreset(Bag, EDiceType::D8, Level);
	ApplyFaceWeightPreset(Bag, EDiceType::D10, Level);
	ApplyFaceWeightPreset(Bag, EDiceType::D12, Level);
	ApplyFaceWeightPreset(Bag, EDiceType::D20, Level);
}

int32 UDiceRollLibrary::PickFace(const EDiceType Type, const FDiceBagConfig& Bag, FRandomStream& Stream)
{
	const int32 Sides = DiceType::GetSides(Type);
	if (Sides <= 0)
	{
		return 1;
	}

	const TArray<float>* WeightsPtr = DiceRollPrivate::FindValidWeights(Bag, Type);

	float Total = 0.f;
	for (int32 Face = 1; Face <= Sides; ++Face)
	{
		Total += WeightsPtr ? FMath::Max(0.f, (*WeightsPtr)[Face - 1]) : 1.f;
	}

	if (Total <= 0.f)
	{
		return Stream.RandRange(1, Sides);
	}

	float Roll = Stream.FRandRange(0.f, Total);
	for (int32 Face = 1; Face <= Sides; ++Face)
	{
		Roll -= WeightsPtr ? FMath::Max(0.f, (*WeightsPtr)[Face - 1]) : 1.f;
		if (Roll <= 0.f)
		{
			return Face;
		}
	}
	return Sides;
}

TArray<EDiceType> UDiceRollLibrary::DrawTypes(const FDiceBagConfig& Bag, FRandomStream& Stream)
{
	// Bag is the reusable loadout. Draw from a working copy in stable type order.
	TArray<EDiceType> Available;
	for (EDiceType Type : DiceType::GetCanonicalTypes())
	{
		for (int32 I = 0; I < Bag.TypeCounts.FindRef(Type); ++I)
		{
			Available.Add(Type);
		}
	}
	const int32 Draw = FMath::Min(Bag.GetEffectiveDrawCount(), Available.Num());
	for (int32 I = 0; I < Draw; ++I)
	{
		Available.Swap(I, Stream.RandRange(I, Available.Num() - 1));
	}
	Available.SetNum(Draw);
	return Available;
}

FDicePoolState UDiceRollLibrary::RollPool(const FDiceBagConfig& Bag, const int32 OwnerIndex, FRandomStream& Stream, int32& DieIdCounter)
{
	FDicePoolState Pool;
	Pool.OwnerIndex = OwnerIndex;

	const TArray<EDiceType> Types = DrawTypes(Bag, Stream);
	Pool.Dice.Reserve(Types.Num());
	for (const EDiceType Type : Types)
	{
		const int32 Face = PickFace(Type, Bag, Stream);
		Pool.Dice.Emplace(Type, Face, OwnerIndex, ++DieIdCounter);
	}

	UE_LOG(LogDice, Log, TEXT("P%d 骰池：%d 枚（骰袋总数 %d，抽取 %d）"),
		OwnerIndex + 1, Pool.Dice.Num(), Bag.GetPoolSize(), Bag.GetEffectiveDrawCount());

	return Pool;
}

TArray<FDicePoolState> UDiceRollLibrary::RollBothPools(const FDiceBagConfig& Bag0, const FDiceBagConfig& Bag1, const int32 Seed, int32& DieIdCounter)
{
	FRandomStream Stream(Seed);

	TArray<FDicePoolState> Pools;
	Pools.Reserve(2);
	Pools.Add(RollPool(Bag0, 0, Stream, DieIdCounter));
	Pools.Add(RollPool(Bag1, 1, Stream, DieIdCounter));
	return Pools;
}
