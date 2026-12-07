// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Actors/DiceMatchBootstrapActor.h"

#include "Blueprint/UserWidget.h"
#include "Match/DiceAiPolicy.h"
#include "DiceMiniGame/Data/DiceCharacterCatalogDataAsset.h"
#include "DiceMiniGame/UI/DiceCharacterPlateWidget.h"
#include "DiceMiniGame/UI/DiceBoardWidget.h"
#include "DiceMiniGame/UI/DiceColumnWidget.h"
#include "DiceMiniGame/Data/DiceSetupConfigDataAsset.h"
#include "DiceMiniGame/Libraries/DiceRollLibrary.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/Logging/DiceLog.h"
#include "DiceMiniGame/Match/DiceMatchStateMachine.h"
#include "DiceMiniGame/Player/DicePlayerController.h"
#include "DiceMiniGame/UI/DicePoolWidget.h"
#include "Components/Widget.h"
#include "DiceMiniGame/Presentation/DiceRollTableView.h"
#include "DiceMiniGame/UI/DiceHUDWidget.h"
#include "DiceMiniGame/UI/DiceModeSelectWidget.h"
#include "DiceMiniGame/UI/DiceSetupWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

ADiceMatchBootstrapActor::ADiceMatchBootstrapActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ADiceMatchBootstrapActor::BeginPlay()
{
	Super::BeginPlay();

	// 订阅标准输入层（有光标、有语义化快捷键）
	if (ADicePlayerController* DicePC = Cast<ADicePlayerController>(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr))
	{
		DicePC->OnSkipPresentation.AddDynamic(this, &ADiceMatchBootstrapActor::HandleSkipInput);
		DicePC->OnCancelSelection.AddDynamic(this, &ADiceMatchBootstrapActor::HandleCancelInput);
		DicePC->OnRestartToSetup.AddDynamic(this, &ADiceMatchBootstrapActor::HandleRestartInput);
	}

	if (bSkipSetup)
	{
		// 调试/自动跑局：不走模式选择与设置界面，直接开局
		FDiceBagConfig PlayerBag = UDiceRollLibrary::MakeDefaultBag();
		FDiceBagConfig OpponentBagCfg = PlayerBag;
		if (const UDiceSetupConfigDataAsset* Cfg = LoadObject<UDiceSetupConfigDataAsset>(nullptr, UDiceSetupConfigDataAsset::GetDefaultAssetPath()))
		{
			if (Cfg->DefaultPlayerBag.GetPoolSize() > 0)
			{
				PlayerBag = Cfg->DefaultPlayerBag;
			}
			if (Cfg->DefaultOpponentBag.GetPoolSize() > 0)
			{
				OpponentBagCfg = Cfg->DefaultOpponentBag;
			}
		}
		FDiceMatchSetup DefaultSetup;
		DefaultSetup.GameMode = bAiOpponent ? EDiceGameModeType::SinglePlayerAI : EDiceGameModeType::LocalCoop;
		DefaultSetup.PlayerShape = PlayerBoardHeights;
		DefaultSetup.OpponentShape = OpponentBoardHeights;
		DefaultSetup.MatchSeed = MatchSeed;

		StartMatch(PlayerBag, OpponentBagCfg, DefaultSetup);
		return;
	}

	ShowModeSelect();
}

void ADiceMatchBootstrapActor::ShowModeSelect()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TSubclassOf<UDiceModeSelectWidget> WidgetClass = ModeSelectWidgetClass;
	if (!WidgetClass)
	{
		if (UClass* LoadedClass = LoadClass<UDiceModeSelectWidget>(nullptr, TEXT("/Game/UI/WBP_DiceModeSelect.WBP_DiceModeSelect_C")))
		{
			WidgetClass = LoadedClass;
		}
	}
	if (!WidgetClass)
	{
		WidgetClass = UDiceModeSelectWidget::StaticClass();
	}

	ModeWidget = CreateWidget<UDiceModeSelectWidget>(World, WidgetClass);
	if (!ModeWidget)
	{
		UE_LOG(LogDice, Warning, TEXT("模式选择界面创建失败：%s"), *GetNameSafe(WidgetClass.Get()));
		ShowSetup();
		return;
	}

	ModeWidget->OnModeChosen.AddDynamic(this, &ADiceMatchBootstrapActor::HandleModeChosen);
	ModeWidget->AddToViewport(70);
	ApplyInputMode(true);

	UE_LOG(LogDice, Log, TEXT("模式选择界面已显示"));
}

void ADiceMatchBootstrapActor::HandleModeChosen(const EDiceGameModeType GameMode)
{
	SelectedGameMode = GameMode;

	if (ModeWidget)
	{
		ModeWidget->RemoveFromParent();
		ModeWidget = nullptr;
	}

	UE_LOG(LogDice, Log, TEXT("已选择挑战模式：%d（0=单人AI 1=双人同屏 2=局域网）"), static_cast<int32>(GameMode));
	ShowSetup();
}

void ADiceMatchBootstrapActor::ShowSetup()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TSubclassOf<UDiceSetupWidget> WidgetClass = SetupWidgetClass;
	if (!WidgetClass)
	{
		// 工程里有 WBP 版的设置界面就用它（美术层），否则用 C++ 默认布局
		if (UClass* LoadedClass = LoadClass<UDiceSetupWidget>(nullptr, TEXT("/Game/UI/WBP_DiceSetup.WBP_DiceSetup_C")))
		{
			WidgetClass = LoadedClass;
		}
	}
	if (!WidgetClass)
	{
		WidgetClass = UDiceSetupWidget::StaticClass();
	}

	SetupWidget = CreateWidget<UDiceSetupWidget>(World, WidgetClass);
	if (!SetupWidget)
	{
		UE_LOG(LogDice, Warning, TEXT("开局设置界面创建失败：%s"), *GetNameSafe(WidgetClass.Get()));
		return;
	}

	SetupWidget->OnStartRequested.AddDynamic(this, &ADiceMatchBootstrapActor::HandleStartRequested);
	SetupWidget->SetGameMode(SelectedGameMode);
	SetupWidget->AddToViewport(60);
	ApplyInputMode(true);	// 焦点给设置界面（光标可见，UMG 可点）

	UE_LOG(LogDice, Log, TEXT("开局设置界面已显示"));
}

void ADiceMatchBootstrapActor::HandleStartRequested()
{
	if (!SetupWidget)
	{
		return;
	}

	const FDiceBagConfig PlayerBag = SetupWidget->BuildBagConfig(0);
	const FDiceBagConfig OpponentBagConfig = SetupWidget->BuildBagConfig(1);
	const FDiceMatchSetup MatchSetup = SetupWidget->BuildMatchSetup();

	SetupWidget->RemoveFromParent();
	SetupWidget = nullptr;

	StartMatch(PlayerBag, OpponentBagConfig, MatchSetup);
}

void ADiceMatchBootstrapActor::StartMatch(const FDiceBagConfig& PlayerBag, const FDiceBagConfig& InOpponentBag, const FDiceMatchSetup& Setup)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TeardownMatch();

	// ---- 掷骰台（真实碰撞 + 双机位） ----
	UClass* StageClass = RollTableViewClass ? RollTableViewClass.Get() : ADiceRollTableView::StaticClass();
	RollTable = World->SpawnActor<ADiceRollTableView>(StageClass, GetActorLocation() + StageOffset, GetActorRotation());
	if (RollTable)
	{
		RollTable->OnRollFinished.AddDynamic(this, &ADiceMatchBootstrapActor::HandleRollFinished);
	}

	// ---- HUD ----
	TSubclassOf<UDiceHUDWidget> HudClass = HUDWidgetClass;
	if (!HudClass)
	{
		if (UClass* LoadedClass = LoadClass<UDiceHUDWidget>(nullptr, TEXT("/Game/UI/WBP_DiceHUD.WBP_DiceHUD_C")))
		{
			HudClass = LoadedClass;
		}
	}
	if (!HudClass)
	{
		HudClass = UDiceHUDWidget::StaticClass();
	}
	HUD = CreateWidget<UDiceHUDWidget>(World, HudClass);
	if (HUD)
	{
		HUD->AddToViewport(10);
		HUD->OnDiePicked.AddDynamic(this, &ADiceMatchBootstrapActor::HandleDiePicked);
		HUD->OnColumnClicked.AddDynamic(this, &ADiceMatchBootstrapActor::HandleColumnClicked);
		if (RollTable)
		{
			HUD->SetCameraTextures(RollTable->GetPlayerRenderTarget(), RollTable->GetOpponentRenderTarget());
		}
	}

	// ---- 对手骰袋：设置界面 > 属性 > 默认 ----
	FDiceBagConfig Opponent = InOpponentBag.GetPoolSize() > 0 ? InOpponentBag : OpponentBag;
	if (Opponent.GetPoolSize() <= 0)
	{
		Opponent = UDiceRollLibrary::MakeDefaultBag();
	}

	// ---- 对局状态机 ----
	Match = NewObject<UDiceMatchStateMachine>(this, TEXT("DiceMatchStateMachine"));
	Match->OnSnapshotChanged.AddDynamic(this, &ADiceMatchBootstrapActor::HandleSnapshotChanged);
	Match->OnRedrawPresentation.AddUObject(this, &ADiceMatchBootstrapActor::PresentPools);
	Match->OnRoundStarted.AddDynamic(this, &ADiceMatchBootstrapActor::HandleRoundStarted);
	Match->OnMatchFinished.AddDynamic(this, &ADiceMatchBootstrapActor::HandleMatchFinished);

	// 模式决定 AI：单人 AI 才托管对手
	bAiOpponent = Setup.GameMode == EDiceGameModeType::SinglePlayerAI;

	FMatchRules Rules;
	Rules.ScoreMode = Setup.ScoreMode;
	Rules.AiLevel = Setup.AiLevel;
	Rules.MatchSeed = Setup.MatchSeed > 0 ? Setup.MatchSeed : MatchSeed;

	const TArray<int32> PlayerShape = Setup.PlayerShape.Num() > 0 ? Setup.PlayerShape : PlayerBoardHeights;
	const TArray<int32> OpponentShape = Setup.OpponentShape.Num() > 0 ? Setup.OpponentShape : OpponentBoardHeights;

	LastSetup = Setup;
	LastPlayerBag = PlayerBag;
	LastOpponentBag = Opponent;
	const auto* Catalog = LoadObject<UDiceCharacterCatalogDataAsset>(nullptr, UDiceCharacterCatalogDataAsset::GetDefaultAssetPath());
	if (!Catalog) Catalog = GetDefault<UDiceCharacterCatalogDataAsset>();
	for (int32 Side : {0,1})
	{
		const auto& Character = Catalog->Get(Side == 0 ? Setup.PlayerCharacterIndex : Setup.OpponentCharacterIndex);
		Rules.CharacterIds.Add(Character.CharacterId);
		if (!HUD) continue;
		(Side == 0 ? HUD->PlayerName : HUD->OpponentName) = Character.DisplayName;
		if (UDiceCharacterPlateWidget* Plate = Side == 0 ? HUD->PlayerPlate.Get() : HUD->OpponentPlate.Get())
		{
			Plate->SkillDescription = Character.Skills.IsEmpty() ? FText::FromString(TEXT("无技能")) : Character.Skills[0].Description;
			Plate->OnPortraitAction.AddUObject(this, &ADiceMatchBootstrapActor::UsePortrait);
		}
	}
	if (HUD)
	{
		HUD->OnRematch.AddUObject(this, &ADiceMatchBootstrapActor::Rematch);
		HUD->OnReconfigure.AddUObject(this, &ADiceMatchBootstrapActor::Reconfigure);
	}
	Match->StartMatch(PlayerBag, Opponent, PlayerShape, OpponentShape, Rules, Rules.MatchSeed);

	bMatchRunning = true;
	ApplyInputMode(false);	// 焦点给 HUD

	UE_LOG(LogDice, Log, TEXT("对局开始：玩家骰袋 %d 枚（抽 %d），对手 %d 枚（抽 %d），Seed=%d，AI=%s"),
		PlayerBag.GetPoolSize(), PlayerBag.GetEffectiveDrawCount(),
		Opponent.GetPoolSize(), Opponent.GetEffectiveDrawCount(), MatchSeed,
		bAiOpponent ? TEXT("开") : TEXT("关"));
}

// ---------------------------------------------------------------- 状态机事件

void ADiceMatchBootstrapActor::HandleSnapshotChanged(const FDiceMatchSnapshot& InSnapshot)
{
	ApplySnapshotToHUD(InSnapshot);
	ScheduleAiStepIfNeeded();
}

void ADiceMatchBootstrapActor::ApplySnapshotToHUD(const FDiceMatchSnapshot& InSnapshot)
{
	if (!HUD)
	{
		return;
	}
	HUD->RefreshMatch(InSnapshot);
	for (int32 Side : {0,1})
	{
		if (auto* Plate = Side == 0 ? HUD->PlayerPlate.Get() : HUD->OpponentPlate.Get())
			Plate->SetRedrawCount(InSnapshot.Redraws.IsValidIndex(Side) ? InSnapshot.Redraws[Side] : 0,
				InSnapshot.CurrentPicker == Side && !IsAiTurn() && (InSnapshot.Phase == EDicePhase::Draft || InSnapshot.Phase == EDicePhase::Place));
	}

	if (bLogPoolHitTest && InSnapshot.Phase == EDicePhase::Draft)
	{
		LogPoolHitTest();
	}

	// 阶段 / 轮次变化时给中央大字提示
	const EDicePhase Phase = InSnapshot.Phase;
	if (Phase == EDicePhase::Draft)
	{
		HUD->PlayCallout(FText::FromString(FString::Printf(TEXT("P%d 选骰"), InSnapshot.CurrentPicker + 1)), 0.8f);
	}
	else if (Phase == EDicePhase::End)
	{
		const int32 Winner = Match ? Match->GetWinner() : INDEX_NONE;
		HUD->PlayCallout(FText::FromString(Winner == INDEX_NONE
			? TEXT("平局")
			: FString::Printf(TEXT("P%d 获胜"), Winner + 1)), 2.2f);
	}
}

void ADiceMatchBootstrapActor::LogPoolHitTest()
{
	if (!HUD || !HUD->PlayerPool)
	{
		UE_LOG(LogDice, Warning, TEXT("[HitTest] 没有骰池控件"));
		return;
	}

	UDicePoolWidget* Pool = HUD->PlayerPool;
	const FGeometry PoolGeo = Pool->GetCachedGeometry();
	UE_LOG(LogDice, Log, TEXT("[HitTest] 玩家骰池：可见性=%d 尺寸=%.1fx%.1f 位置=(%.0f,%.0f) 骰子数=%d"),
		static_cast<int32>(Pool->GetVisibility()),
		PoolGeo.GetLocalSize().X, PoolGeo.GetLocalSize().Y,
		PoolGeo.GetAbsolutePosition().X, PoolGeo.GetAbsolutePosition().Y,
		Pool->GetPoolSize());

	if (UWidget* Die = Pool->GetDieWidgetAt(0))
	{
		const FGeometry DieGeo = Die->GetCachedGeometry();
		UE_LOG(LogDice, Log, TEXT("[HitTest] 第 1 枚骰子：可见性=%d 尺寸=%.1fx%.1f 位置=(%.0f,%.0f)"),
			static_cast<int32>(Die->GetVisibility()),
			DieGeo.GetLocalSize().X, DieGeo.GetLocalSize().Y,
			DieGeo.GetAbsolutePosition().X, DieGeo.GetAbsolutePosition().Y);
	}
	else
	{
		UE_LOG(LogDice, Warning, TEXT("[HitTest] 骰池里没有骰子控件"));
	}
}

void ADiceMatchBootstrapActor::HandleRoundStarted(const TArray<FDicePoolState>& Pools)
{
	PresentPools(Pools, INDEX_NONE);
}

void ADiceMatchBootstrapActor::PresentPools(const TArray<FDicePoolState>& Pools, int32 Side)
{
	if (HUD)
	{
		HUD->PlayRollReveal(Side);
	}

	if (RollTable)
	{
		RollTable->BeginRoll(Pools, MatchSeed, Side);
	}
	else if (Match)
	{
		// 没有掷骰台（纯逻辑调试）时直接进入选骰
		Match->NotifyRollPresentationFinished();
	}
}

void ADiceMatchBootstrapActor::HandleRollFinished(const bool bSkipped)
{
	if (Match)
	{
		Match->NotifyRollPresentationFinished();
	}

	if (bSkipped && HUD)
	{
		HUD->AddLogLine(FText::FromString(TEXT("表演已跳过（结果不变）")));
	}
}

void ADiceMatchBootstrapActor::HandleMatchFinished(const int32 WinnerIndex, const FText& Reason)
{
	if (HUD && bAiOpponent) HUD->ShowEndActions();
	UE_LOG(LogDice, Log, TEXT("对局结束：%s，胜者 %d"), *Reason.ToString(), WinnerIndex);
}

void ADiceMatchBootstrapActor::Rematch()
{
	if (!Match || !Match->IsFinished()) return;
	FDiceMatchSetup Setup = LastSetup;
	Setup.MatchSeed = FMath::RandRange(1, MAX_int32 / 2);
	StartMatch(LastPlayerBag, LastOpponentBag, Setup);
}

void ADiceMatchBootstrapActor::Reconfigure()
{
	if (!Match || !Match->IsFinished()) return;
	TeardownMatch();
	ShowSetup();
}

void ADiceMatchBootstrapActor::UsePortrait(int32 Side)
{
	if (Match && !IsAiTurn()) Match->Redraw(Side);
}

void ADiceMatchBootstrapActor::HandleDiePicked(const int32 PoolOwnerIndex, const int32 /*PoolIndex*/, const int32 DieId)
{
	if (!Match || !bMatchRunning)
	{
		return;
	}

	// AI 托管时忽略对应回合的玩家点击
	if (bAiPlaysBothSides)
	{
		return;
	}
	if (bAiOpponent && Match->GetSnapshot().CurrentPicker == 1)
	{
		return;
	}

	Match->PickDie(PoolOwnerIndex, DieId);
}

void ADiceMatchBootstrapActor::HandleColumnClicked(const int32 PlayerIndex, const int32 ColumnIndex)
{
	if (!Match || !bMatchRunning)
	{
		return;
	}
	if (Match->GetPhase() != EDicePhase::Place)
	{
		return;
	}
	if (Match->GetPlacingSide() != PlayerIndex)
	{
		return;
	}
	if (bAiPlaysBothSides)
	{
		return;
	}
	if (bAiOpponent && PlayerIndex == 1)
	{
		return;
	}

	if (Match->GetSnapshot().Rules.HasRole(PlayerIndex, TEXT("cat")))
	{
		const auto* Board = PlayerIndex == 0 ? HUD->PlayerBoard.Get() : HUD->OpponentBoard.Get();
		if (!Board || !Board->ColumnWidgets.IsValidIndex(ColumnIndex)) return;
		const int32 Row = Board->ColumnWidgets[ColumnIndex]->ClickedRow;
		if (Row != INDEX_NONE) Match->PlaceAt(ColumnIndex, Row);
	}
	else Match->PlaceAt(ColumnIndex);
}

// ---------------------------------------------------------------- AI

void ADiceMatchBootstrapActor::ScheduleAiStepIfNeeded()
{
	if (bAiStepScheduled || !IsAiTurn())
	{
		return;
	}

	bAiStepScheduled = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AiTimerHandle, this, &ADiceMatchBootstrapActor::RunAiStep, FMath::Max(0.05f, AiThinkDelay), false);
	}
}

bool ADiceMatchBootstrapActor::IsAiTurn() const
{
	if (!bMatchRunning || !Match || (!bAiOpponent && !bAiPlaysBothSides))
	{
		return false;
	}
	const EDicePhase Phase = Match->GetPhase();
	return (Phase == EDicePhase::Draft || Phase == EDicePhase::Place)
		&& (bAiPlaysBothSides || Match->GetSnapshot().CurrentPicker == 1);
}

void ADiceMatchBootstrapActor::RunAiStep()
{
	bAiStepScheduled = false;
	// A pending-selection snapshot may have queued this timer before confirmation switched sides.
	if (!IsAiTurn())
	{
		return;
	}

	const auto& State = Match->GetSnapshot();
	const auto Move = DiceAI::Decide(State);
	switch (Move.Action)
	{
	case DiceAI::EAction::Select: Match->PickDie(State.CurrentPicker, Move.DieId); break;
	case DiceAI::EAction::Place: Match->PlaceAt(Move.Column, Move.Row); break;
	case DiceAI::EAction::Redraw: Match->Redraw(State.CurrentPicker); break;
	default: break;
	}
}

// ---------------------------------------------------------------- 生命周期

void ADiceMatchBootstrapActor::RestartToSetup()
{
	TeardownMatch();
	ShowModeSelect();
}

void ADiceMatchBootstrapActor::TeardownMatch()
{
	bMatchRunning = false;
	bAiStepScheduled = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AiTimerHandle);
	}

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

	Match = nullptr;
}

void ADiceMatchBootstrapActor::ApplyInputMode(const bool bUIOnly)
{
	ADicePlayerController* DicePC = Cast<ADicePlayerController>(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	if (!DicePC)
	{
		return;
	}

	// 焦点交给当前显示的 UI（设置界面 / 对局 HUD），UMG 才能收到点击
	UWidget* FocusTarget = bUIOnly
		? Cast<UWidget>(SetupWidget)
		: Cast<UWidget>(HUD);

	DicePC->EnterUIInputMode(FocusTarget);
}

void ADiceMatchBootstrapActor::HandleSkipInput()
{
	if (Match && Match->GetPhase() == EDicePhase::Roll && RollTable)
	{
		RollTable->SkipPresentation();
	}
}

void ADiceMatchBootstrapActor::HandleCancelInput()
{
	if (Match && !IsAiTurn() && Match->GetPhase() == EDicePhase::Place)
	{
		Match->CancelSelection();
	}
}

void ADiceMatchBootstrapActor::HandleRestartInput()
{
	RestartToSetup();
}

void ADiceMatchBootstrapActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TeardownMatch();

	if (SetupWidget)
	{
		SetupWidget->RemoveFromParent();
		SetupWidget = nullptr;
	}

	if (ModeWidget)
	{
		ModeWidget->RemoveFromParent();
		ModeWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}
