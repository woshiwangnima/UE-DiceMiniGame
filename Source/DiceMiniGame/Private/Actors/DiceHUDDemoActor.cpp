// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Actors/DiceHUDDemoActor.h"

#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/Logging/DiceLog.h"
#include "DiceMiniGame/Presentation/DiceRollDirector.h"
#include "DiceMiniGame/Presentation/DiceRollTableView.h"
#include "DiceMiniGame/UI/DiceHUDWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

ADiceHUDDemoActor::ADiceHUDDemoActor()
{
	PrimaryActorTick.bCanEverTick = false;
	HUDWidgetClass = UDiceHUDWidget::StaticClass();
}

void ADiceHUDDemoActor::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ---- 1. 掷骰台（真实碰撞 + 双机位） ----
	UClass* StageClass = RollTableViewClass ? RollTableViewClass.Get() : ADiceRollTableView::StaticClass();
	RollTable = World->SpawnActor<ADiceRollTableView>(StageClass, GetActorLocation() + StageOffset, GetActorRotation());
	if (RollTable)
	{
		RollTable->OnRollFinished.AddDynamic(this, &ADiceHUDDemoActor::HandleRollFinished);
	}
	else
	{
		UE_LOG(LogDice, Warning, TEXT("掷骰台生成失败：%s"), *GetNameSafe(StageClass));
	}

	// ---- 2. HUD ----
	const TSubclassOf<UDiceHUDWidget> WidgetClass = HUDWidgetClass ? HUDWidgetClass : TSubclassOf<UDiceHUDWidget>(UDiceHUDWidget::StaticClass());
	HUD = CreateWidget<UDiceHUDWidget>(World, WidgetClass);
	if (!HUD)
	{
		UE_LOG(LogDice, Warning, TEXT("创建 HUD 失败：%s"), *GetNameSafe(WidgetClass.Get()));
		return;
	}
	HUD->AddToViewport(ZOrder);
	HUD->LoadDemoMatch();

	if (RollTable && HUD)
	{
		HUD->SetCameraTextures(RollTable->GetPlayerRenderTarget(), RollTable->GetOpponentRenderTarget());
	}

	// ---- 3. 后端导演 ----
	Director = NewObject<UDiceRollDirector>(this, TEXT("DiceRollDirector"));
	Director->StartMatch(MatchSeed);

	if (bAutoRollOnBeginPlay)
	{
		RollNewRound();
	}
}

void ADiceHUDDemoActor::RollNewRound()
{
	if (!Director)
	{
		Director = NewObject<UDiceRollDirector>(this, TEXT("DiceRollDirector"));
		Director->StartMatch(MatchSeed);
	}

	// 后端先算结果（GDD 16.3：结果先于动画）
	const TArray<FDicePoolState> Pools = Director->RollNewRound();

	if (HUD)
	{
		FDiceMatchSnapshot Snapshot = HUD->GetSnapshot();
		Snapshot.Phase = EDicePhase::Roll;
		Snapshot.Pools = Pools;
		Snapshot.Rules.MatchSeed = MatchSeed;

		// 骰袋（角色牌下方的携带骰子列表）直接来自导演的骰袋配置
		Snapshot.Bags.Reset();
		for (const FDiceBagConfig& Bag : Director->Bags)
		{
			FDiceBagState BagState;
			BagState.TypeCounts = Bag.TypeCounts;
			Snapshot.Bags.Add(BagState);
		}

		FString PoolSummary = TEXT("掷骰：");
		for (const FDicePoolState& Pool : Pools)
		{
			PoolSummary += FString::Printf(TEXT("  P%d["), Pool.OwnerIndex + 1);
			for (const FDiceRoll& Die : Pool.Dice)
			{
				PoolSummary += FString::Printf(TEXT(" %s"), *UDiceTypeLibrary::MakeDiceLabel(Die.Type, Die.Face).ToString());
			}
			PoolSummary += TEXT(" ]");
		}
		Snapshot.Log.Add(FText::FromString(PoolSummary));

		HUD->RefreshMatch(Snapshot);
		HUD->PlayRollReveal();
	}

	// 表演：真实物理，结果来自上面的后端
	if (RollTable)
	{
		RollTable->BeginRoll(Pools, MatchSeed);
	}
}

void ADiceHUDDemoActor::SkipRollPresentation()
{
	if (RollTable)
	{
		RollTable->SkipPresentation();
	}
}

void ADiceHUDDemoActor::HandleRollFinished(const bool bSkipped)
{
	if (!HUD)
	{
		return;
	}

	FDiceMatchSnapshot Snapshot = HUD->GetSnapshot();
	Snapshot.Phase = EDicePhase::Draft;
	Snapshot.Log.Add(FText::FromString(bSkipped
		? TEXT("表演已跳过（结果不变）")
		: TEXT("掷骰落定，进入选骰阶段")));
	HUD->RefreshMatch(Snapshot);
}

void ADiceHUDDemoActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HUD)
	{
		HUD->RemoveFromParent();
		HUD = nullptr;
	}

	if (RollTable)
	{
		RollTable->Destroy();
		RollTable = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}
