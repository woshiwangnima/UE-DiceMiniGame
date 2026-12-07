// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "DiceMiniGame/UI/DiceSetupWidget.h"
#include "DiceMiniGame/Types/DiceMatchSetup.h"
#include "DiceMiniGame/UI/DiceHUDWidget.h"
#include "DiceMiniGame/UI/DicePoolWidget.h"
#include "Widgets/SWidget.h"
#include "DiceMiniGame/Libraries/DiceRollLibrary.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/Match/DiceMatchStateMachine.h"
#include "Presentation/DiceMeshBuilder.h"
#include "DiceMiniGame/Presentation/DicePhysicsDie.h"
#include "Components/TextRenderComponent.h"
#include "Match/DiceAiPolicy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceTurnTest, "DiceMiniGame.Match.AlternatingTurns",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDiceTurnTest::RunTest(const FString& Parameters)
{
	UDiceMatchStateMachine* Match = NewObject<UDiceMatchStateMachine>();
	const FDiceBagConfig Bag = UDiceRollLibrary::MakeDefaultBag();
	Match->StartMatch(Bag, Bag, {3, 3}, {3, 3}, FMatchRules(), 17);
	const FDiceMatchSnapshot& State = Match->GetSnapshot();
	for (int32 Round = 1; Round <= 2; ++Round)
	{
		Match->NotifyRollPresentationFinished();
		for (int32 Side : {0, 1})
		{
			if (!TestEqual(TEXT("Alternating actor"), State.CurrentPicker, Side)) return false;
			int32 Id = INDEX_NONE;
			TestEqual(TEXT("AI searches own pool"), Match->AiChoosePoolDie(Id), Side);
			TestTrue(TEXT("Own pick"), Match->PickDie(Side, Id));
			TestFalse(TEXT("Foreign pick"), Match->PickDie(1-Side, State.Pools[1-Side].Dice[0].DieId));
			TestEqual(TEXT("Foreign pick preserves pending"), Match->GetPendingDieId(), Id);
			Match->CancelSelection();
			TestFalse(TEXT("Cannot place after cancel"), Match->PlaceAt(Side));
			const int32 Replacement = State.Pools[Side].Dice.Last().DieId;
			Match->PickDie(Side, Id);
			Match->PickDie(Side, Replacement);
			TestFalse(TEXT("Invalid column"), Match->PlaceAt(-1));
			TestEqual(TEXT("Still same placer"), Match->GetPlacingSide(), Side);
			if (!TestTrue(TEXT("Place immediately"), Match->PlaceAt(Side))) return false;
			TestEqual(TEXT("Placed chosen die"), State.Boards[Side].Columns[Side].Dice.Last().DieId, Replacement);
		}
		TestEqual(TEXT("Refill after both turns"), State.Round, Round + 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceGeometryTest, "DiceMiniGame.Presentation.Polyhedra",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDiceGeometryTest::RunTest(const FString& Parameters)
{
	for (const EDiceType Type : {EDiceType::D6, EDiceType::D8, EDiceType::D10, EDiceType::D12, EDiceType::D20})
	{
		const DiceMesh::FPolyhedron Poly = DiceMesh::BuildPolyhedron(Type);
		TestEqual(TEXT("One polygon per result"), Poly.Faces.Num(), DiceType::GetSides(Type));
		for (const DiceMesh::FFace& Face : Poly.Faces)
		{
			for (int32 Index : Face.Indices)
			{
				TestTrue(TEXT("Planar face"), FMath::Abs(FVector::DotProduct(Poly.Vertices[Index] - Face.Center, Face.Normal)) < 1.e-5);
			}
			for (const FVector& Vertex : Poly.Vertices)
			{
				TestTrue(TEXT("Collision hull matches visible surface"), FVector::DotProduct(Vertex - Face.Center, Face.Normal) < 1.e-5);
			}
		}
		TArray<FVector> Verts, Normals;
		TArray<FVector2D> UVs;
		TArray<int32> Tris;
		DiceMesh::BuildRenderData(Poly, 1.f, Verts, Tris, Normals, UVs);
		for (int32 I = 0; I < Tris.Num(); I += 3)
		{
			const FVector2D A = UVs[Tris[I + 1]] - UVs[Tris[I]];
			const FVector2D B = UVs[Tris[I + 2]] - UVs[Tris[I]];
			TestTrue(TEXT("Non-degenerate UVs"), FMath::Abs(A.X * B.Y - A.Y * B.X) > 1.e-6);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDicePoolInputTest, "DiceMiniGame.UI.PoolHitTargets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDicePoolInputTest::RunTest(const FString& Parameters)
{
	UClass* HudClass = LoadClass<UDiceHUDWidget>(nullptr, TEXT("/Game/UI/WBP_DiceHUD.WBP_DiceHUD_C"));
	if (!TestNotNull(TEXT("Match HUD class"), HudClass)) return false;
	UDiceHUDWidget* Hud = CreateWidget<UDiceHUDWidget>(static_cast<UWorld*>(GWorld), HudClass);
	if (!TestNotNull(TEXT("Match HUD"), Hud)) return false;
	const TSharedRef<SWidget> SlateHUD = Hud->TakeWidget();
	Hud->LoadDemoMatch();
	UDicePoolWidget* Pool = Hud->PlayerPool;
	if (!TestNotNull(TEXT("Player pool"), Pool)) return false;
	TestTrue(TEXT("Acting pool enabled"), Pool->GetIsEnabled());
	TestTrue(TEXT("Other pool read-only"), Hud->OpponentPool && !Hud->OpponentPool->GetIsEnabled());
	const TSharedRef<SWidget> SlatePool = Pool->TakeWidget();
	SlateHUD->SlatePrepass(1.f);
	const float OriginalWidth = SlatePool->GetDesiredSize().X;
	Pool->ClearPool();
	SlateHUD->SlatePrepass(1.f);
	TestTrue(TEXT("Removing dice also removes their layout cells"), SlatePool->GetDesiredSize().X < OriginalWidth);
	Hud->LoadDemoMatch();
	SlateHUD->SlatePrepass(1.f);
	TestEqual(TEXT("Next round starts without stale cells"), SlatePool->GetDesiredSize().X, OriginalWidth);
	UWidget* Tile = Pool->GetDieWidgetAt(0);
	if (!TestNotNull(TEXT("Drawn die"), Tile)) return false;
	const TSharedRef<SWidget> SlateTile = Tile->TakeWidget();
	TestTrue(TEXT("Tile itself is a hit target"), SlateTile->GetVisibility().IsHitTestVisible());
	const FPointerEvent Press(0, FVector2D::ZeroVector, FVector2D::ZeroVector, {EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	TestTrue(TEXT("Select press handled"), SlateTile->OnMouseButtonDown(FGeometry(), Press).IsEventHandled());
	TestTrue(TEXT("Fast confirming press handled"), SlateTile->OnMouseButtonDoubleClick(FGeometry(), Press).IsEventHandled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceRoundBagTest, "DiceMiniGame.Match.ReturnDrawToOwner",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDiceRoundBagTest::RunTest(const FString& Parameters)
{
	FDiceBagConfig A, B;
	A.TypeCounts.Add(EDiceType::D6, 1);
	A.TypeCounts.Add(EDiceType::D8, 1);
	B.TypeCounts.Add(EDiceType::D12, 3);
	A.DrawCount = 5;
	B.DrawCount = 2;
	UDiceMatchStateMachine* Match = NewObject<UDiceMatchStateMachine>();
	Match->StartMatch(A, B, {1}, {1}, FMatchRules(), 41);
	const FDiceMatchSnapshot& State = Match->GetSnapshot();
	if (!TestEqual(TEXT("Clamped draw"), State.Pools[0].Num(), 2) || !TestEqual(TEXT("Configured draw"), State.Pools[1].Num(), 2)) return false;
	TestTrue(TEXT("No replacement within draw"), State.Pools[0].Dice[0].Type != State.Pools[0].Dice[1].Type);
	TestEqual(TEXT("Full bag checked out"), State.Bags[0].GetTotal(), 0);
	TestEqual(TEXT("Only undrawn die remains"), State.Bags[1].GetTotal(), 1);
	Match->NotifyRollPresentationFinished();
	for (int32 Owner : {0, 1})
	{
		const int32 Id = State.Pools[Owner].Dice[0].DieId;
		Match->PickDie(Owner, Id);
		Match->PlaceAt(0);
	}
	TestEqual(TEXT("Placed and unpicked dice returned to original bag A"), State.Bags[0].GetTotal(), 2);
	TestEqual(TEXT("Original bag B restored"), State.Bags[1].GetCount(EDiceType::D12), 3);
	TestEqual(TEXT("No leftover round dice"), State.Pools[0].Num() + State.Pools[1].Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceSetupDefaultsTest, "DiceMiniGame.UI.DefaultLoadouts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDiceSetupDefaultsTest::RunTest(const FString& Parameters)
{
	UClass* SetupClass = LoadClass<UDiceSetupWidget>(nullptr, TEXT("/Game/UI/WBP_DiceSetup.WBP_DiceSetup_C"));
	if (!TestNotNull(TEXT("Actual setup class"), SetupClass)) return false;
	UDiceSetupWidget* Setup = CreateWidget<UDiceSetupWidget>(static_cast<UWorld*>(GWorld), SetupClass);
	if (!Setup) return false;
	Setup->bAutoLoadSavedConfig = false;
	const auto SlateSetup = Setup->TakeWidget();
	const FDiceMatchSetup MatchSetup = Setup->BuildMatchSetup();
	const TArray<int32> Shape{3, 3, 3};
	TestTrue(TEXT("Both default boards"), MatchSetup.PlayerShape == Shape && MatchSetup.OpponentShape == Shape);
	for (int32 Side : {0, 1})
	{
		const FDiceBagConfig Bag = Setup->BuildBagConfig(Side);
		TestTrue(TEXT("Default bag counts"), Bag.GetPoolSize() == 10 && Bag.TypeCounts.FindRef(EDiceType::D6) == 2
			&& Bag.TypeCounts.FindRef(EDiceType::D8) == 4 && Bag.TypeCounts.FindRef(EDiceType::D10) == 3
			&& Bag.TypeCounts.FindRef(EDiceType::D12) == 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDicePlacementPreviewTest, "DiceMiniGame.Match.PlacementPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDicePlacementPreviewTest::RunTest(const FString& Parameters)
{
	FDiceBoardState Own = UDiceScoreLibrary::MakeBoard({2, 1});
	FDiceBoardState Other = UDiceScoreLibrary::MakeBoard({3});
	FDiceRoll Die(EDiceType::D6, 4, 0, 1);
	Own.Columns[0].Dice.Add(Die);
	Other.Columns[0].Dice = {Die, Die};
	FMatchRules Rules;
	Rules.bBottomImmune = true;
	const auto Effect = UDiceScoreLibrary::EvaluatePlacement(Own, Other, 0, Die, Rules);
	TestEqual(TEXT("Next empty row"), Effect.LandingRow, 1);
	TestTrue(TEXT("Only upper die destroyed"), Effect.DestroyedRows == TArray<int32>{1});
	TestEqual(TEXT("Protected bottom"), Effect.ImmuneRow, 0);
	TestEqual(TEXT("Duplicate bonus"), Effect.OwnDelta, 12);
	TestEqual(TEXT("Enemy duplicate bonus lost"), Effect.OpponentDelta, -12);
	TestEqual(TEXT("No matching enemy column"), UDiceScoreLibrary::EvaluatePlacement(Own, Other, 1, Die, Rules).OpponentDelta, 0);
	Own.Columns[0].Dice.Add(Die);
	TestEqual(TEXT("Full column"), UDiceScoreLibrary::EvaluatePlacement(Own, Other, 0, Die, Rules).LandingRow, INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceRolesTest, "DiceMiniGame.Match.RoleSkills", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDiceRolesTest::RunTest(const FString& Parameters)
{
	UDiceMatchStateMachine* Match = NewObject<UDiceMatchStateMachine>();
	FDiceBagConfig Bag = UDiceRollLibrary::MakeDefaultBag();
	FMatchRules Rules;
	Rules.CharacterIds = {TEXT("gambler"), TEXT("oracle")};
	Match->StartMatch(Bag, Bag, {3}, {3}, Rules, 42);
	const auto& State = Match->GetSnapshot();
	TestEqual(TEXT("Oracle extra draw"), State.Pools[1].Num(), 3);
	const int32 OpponentId = State.Pools[1].Dice[0].DieId;
	for (int32 I = 0; I < 3; ++I)
	{
		Match->NotifyRollPresentationFinished();
		TestTrue(TEXT("Redraw available"), Match->Redraw(0));
		TestEqual(TEXT("Other pool unchanged"), State.Pools[1].Dice[0].DieId, OpponentId);
	}
	Match->NotifyRollPresentationFinished();
	TestFalse(TEXT("Three redraw limit"), Match->Redraw(0));
	Rules.CharacterIds = {TEXT("cat"), TEXT("mason")};
	Bag.DrawCount = 20;
	Match->StartMatch(Bag, Bag, {3}, {3}, Rules, 42);
	TestTrue(TEXT("Cat gets D20"), State.Pools[0].Dice.ContainsByPredicate([](const FDiceRoll& D){ return D.Type == EDiceType::D20; }));
	Match->NotifyRollPresentationFinished();
	Match->PickDie(0, State.Pools[0].Dice[0].DieId);
	if (!TestTrue(TEXT("Cat places above empty rows"), Match->PlaceAt(0, 2))) return false;
	TestTrue(TEXT("Anchored at requested row"), State.Boards[0].Columns[0].Dice[0].BoardRow == 2 && State.Boards[0].Columns[0].Dice[0].bImmovable);
	Match->PickDie(1, State.Pools[1].Dice[0].DieId);
	TestFalse(TEXT("Mason cannot float"), Match->PlaceAt(0, 2));
	if (!TestTrue(TEXT("Mason completes all columns"), Match->PlaceAt(0))) return false;
	const auto& Locked = State.Boards[1].Columns[0].Dice[0];
	TestTrue(TEXT("Permanent lock"), Locked.bIndestructible && Locked.bImmovable);
	TestEqual(TEXT("Protected from destruction"), UDiceScoreLibrary::CountDestroyedDice(State.Boards[1], 0, Locked.Face, false), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceAiPolicyTest, "DiceMiniGame.Match.AiPolicy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDiceAiPolicyTest::RunTest(const FString& Parameters)
{
 FDiceMatchSnapshot S;
 S.Phase = EDicePhase::Draft;
 S.Boards = {UDiceScoreLibrary::MakeBoard({3,3}), UDiceScoreLibrary::MakeBoard({3,3})};
 S.Pools.SetNum(2);
 S.Pools[0].Dice = {FDiceRoll(EDiceType::D6,6,0,10), FDiceRoll(EDiceType::D6,3,0,11)};
 S.Boards[0].Columns[0].Dice.Add(FDiceRoll(EDiceType::D6,3));
 S.Pools[1].Dice.Add(FDiceRoll(EDiceType::D6,3,1,12));
 S.Rules.AiLevel = EDiceAiLevel::Easy;
 TestEqual(TEXT("Easy prefers highest face"), DiceAI::Decide(S).DieId, 10);
 S.Rules.AiLevel = EDiceAiLevel::Normal;
 TestEqual(TEXT("Normal sees triple-value combo"), DiceAI::Decide(S).DieId, 11);
 S.Rules.AiLevel = EDiceAiLevel::Hard;
 TestEqual(TEXT("Hard avoids exposed stack"), DiceAI::Decide(S).DieId, 10);
 S.Pools[0].Dice = {FDiceRoll(EDiceType::D6,1,0,13)};
 S.Redraws = {3,0};
 TestTrue(TEXT("Redraw weak hand"), DiceAI::Decide(S).Action == DiceAI::EAction::Redraw);
 S.Boards[0] = UDiceScoreLibrary::MakeBoard({1});
 TestTrue(TEXT("P1 full but loses to visible reply: redraw"), DiceAI::Decide(S).Action == DiceAI::EAction::Redraw);
 S.Pools[0].Dice[0].Face=5;
 TestTrue(TEXT("P1 full and survives reply: commit"), DiceAI::Decide(S).Action == DiceAI::EAction::Select);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceReuseTest,"DiceMiniGame.Presentation.Reuse",EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDiceReuseTest::RunTest(const FString&)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("World"),World)) return false;
	auto* Die = World->SpawnActor<ADicePhysicsDie>();
	if (!TestNotNull(TEXT("Die"),Die)) return false;
	FDiceVisualConfig Config;
	Die->InitDie(FDiceRoll(EDiceType::D20,20,0,17),Config);
	TInlineComponentArray<UTextRenderComponent*> Before(Die);
	Die->LaunchRoll(FVector::ZeroVector,FVector::ZeroVector);
	Die->SnapToResultImmediately();
	Die->Park();
	TestTrue(TEXT("Idle die inactive"),Die->IsHidden() && !Die->IsActorTickEnabled() && !Die->GetActorEnableCollision());
	Die->InitDie(FDiceRoll(EDiceType::D20,1,1,18),Config);
	TInlineComponentArray<UTextRenderComponent*> After(Die);
	TestEqual(TEXT("D20 labels"),After.Num(),20);
	for (auto* Label : After) TestTrue(TEXT("Old component reused with result hidden"),Before.Contains(Label) && !Label->IsVisible());
	TestEqual(TEXT("New backend identity"),Die->GetRoll().DieId,18);
	Die->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceHardLanes,"DiceMiniGame.Match.HardLanes",EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDiceHardLanes::RunTest(const FString&)
{
 FDiceMatchSnapshot S; S.Rules.AiLevel=EDiceAiLevel::Hard; S.Phase=EDicePhase::Draft; S.Pools.SetNum(2);
 S.Boards={UDiceScoreLibrary::MakeBoard({3,3}), UDiceScoreLibrary::MakeBoard({3,3})};
 auto Fill=[&](int Side,int Col,std::initializer_list<int> Faces){auto& A=S.Boards[Side].Columns[Col].Dice; A.Reset(); for(int V:Faces) A.Emplace(EDiceType::D12,V,Side);};
 auto Hand=[&](int Side,std::initializer_list<int> Faces){auto& A=S.Pools[Side].Dice; A.Reset(); for(int V:Faces) A.Emplace(EDiceType::D12,V,Side,V);};
 Fill(0,0,{1,3}); Hand(0,{10}); Hand(1,{6});
 TestEqual(TEXT("Leave last slot while enemy lane open"),DiceAI::Decide(S).Column,1);
 Fill(1,0,{2,5,8}); Hand(0,{8,10}); Fill(0,1,{4,6,7});
 TestEqual(TEXT("Seal with nonmatching ten"),DiceAI::Decide(S).DieId,10);
 Fill(1,0,{2,8,8}); TestEqual(TEXT("Break valuable pair instead of sealing"),DiceAI::Decide(S).DieId,8);
 Fill(0,0,{8}); Fill(1,0,{}); Fill(0,1,{}); Hand(0,{8}); Hand(1,{8});
 TestEqual(TEXT("Spread big dice against visible capture"),DiceAI::Decide(S).Column,1);
 Hand(1,{1}); TestEqual(TEXT("Stack big pair when safe"),DiceAI::Decide(S).Column,0);
 Fill(0,0,{2}); Hand(0,{2}); TestEqual(TEXT("Group small pair"),DiceAI::Decide(S).Column,0);
 Fill(0,0,{2,2}); Hand(0,{1}); TestEqual(TEXT("Do not plug small pair with one"),DiceAI::Decide(S).Column,1);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceHardDuel,"DiceMiniGame.Match.HardDuel",EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDiceHardDuel::RunTest(const FString&)
{
 int Wins=0, Draws=0, Early[2]={};
 auto Bag=UDiceRollLibrary::MakeDefaultBag(); FMatchRules Rules; Rules.AiLevel=EDiceAiLevel::Hard;
 for(int Seed=1;Seed<=48;++Seed) for(int NewSide:{0,1}) {
  auto* M=NewObject<UDiceMatchStateMachine>(); M->StartMatch(Bag,Bag,{3,3,3},{3,3,3},Rules,Seed);
  for(int I=0;!M->IsFinished() && I<512;++I){ M->NotifyRollPresentationFinished(); const auto& S=M->GetSnapshot(); int Side=S.CurrentPicker;
   const auto Move=Side==NewSide?DiceAI::Decide(S):DiceAI::ImmediatePolicy(S);
   if(!M->PickDie(Side,Move.DieId)||!M->PlaceAt(Move.Column,Move.Row)){ AddError(TEXT("Invalid duel move")); return false; }
   if(S.Boards[Side].Columns[Move.Column].IsFull() && !S.Boards[1-Side].Columns[Move.Column].IsFull()) ++Early[Side==NewSide?0:1];
  }
  if(!M->IsFinished()){AddError(TEXT("Duel stalled"));return false;}
  Wins+=M->GetWinner()==NewSide; Draws+=M->GetWinner()==INDEX_NONE;
 }
 AddInfo(FString::Printf(TEXT("HardDuel new W/D/L=%d/%d/%d; early fills new/old=%d/%d"),Wins,Draws,96-Wins-Draws,Early[0],Early[1]));
 return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
