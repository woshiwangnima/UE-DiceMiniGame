#include "Match/DiceAiPolicy.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

namespace DiceAI
{
namespace
{
using Score = UDiceScoreLibrary;
constexpr float EndValue = 10000.f;
struct FPosition
{
	FDiceBoardState B[2];
	int32 Captures[2];
};

// EvaluatePlacement supplies legality, immunity and removal indices for both plies.
void Project(FPosition &P, int32 S, int32 C, FDiceRoll D, const FDicePlacementEffect &Fx, const FMatchRules &Rules)
{
	auto &Own = P.B[S].Columns[C];
	Own.PreserveRows();
	D.BoardRow = Fx.LandingRow;
	D.bImmovable = Rules.HasRole(S, TEXT("cat"));
	Own.Dice.Add(D);
	Own.Dice.Sort([](const FDiceRoll &A, const FDiceRoll &B) { return A.BoardRow < B.BoardRow; });
	if (Rules.HasRole(S, TEXT("mason")))
	{
		FDiceRoll *Highest = nullptr;
		bool Ready = true;
		for (auto &Col : P.B[S].Columns)
		{
			Ready &= !Col.Dice.IsEmpty();
			for (auto &Die : Col.Dice)
			{
				Ready &= !Die.bIndestructible;
				if (!Highest || Die.Face > Highest->Face)
					Highest = &Die;
			}
		}
		if (Ready && Highest)
			Highest->bIndestructible = Highest->bImmovable = true;
	}
	if (!P.B[1 - S].IsValidColumn(C))
		return;
	auto &Other = P.B[1 - S].Columns[C];
	Other.PreserveRows();
	for (int I = Fx.DestroyedRows.Num() - 1; I >= 0; --I)
		Other.Dice.RemoveAt(Fx.DestroyedRows[I]);
	P.Captures[S] += Fx.DestroyedRows.Num();
	if (Rules.bAutoAlignAfterDestroy)
		Other.Compact();
}

float PositionValue(const FPosition &P, int S, bool RoundEnded, const FMatchRules &Rules)
{
	const auto &Own = P.B[S];
	const auto &Opp = P.B[1 - S];
	const int Lead = Score::ScoreBoard(Own, Rules.ScoreMode) - Score::ScoreBoard(Opp, Rules.ScoreMode);
	if (RoundEnded && (Own.IsFull() || Opp.IsFull()))
	{
		auto Peak = [&](const FDiceBoardState &B) {
			int V = 0;
			for (const auto &C : B.Columns)
				V = FMath::Max(V, Score::ScoreColumn(C.Dice, Rules.ScoreMode));
			return V;
		};
		int Result = Lead;
		if (!Result)
			Result = Peak(Own) - Peak(Opp);
		if (!Result)
			Result = P.Captures[S] - P.Captures[1 - S];
		return FMath::Sign(Result) * EndValue + Lead;
	}
	float V = Lead;
	for (int C = 0; C < Own.Columns.Num(); ++C)
		if (Opp.IsValidColumn(C))
		{
			const auto &A = Own.Columns[C];
			const auto &B = Opp.Columns[C];
			// A full column opposite an open one cannot answer a stack in that lane.
			if (A.IsFull() != B.IsFull())
				V += A.IsFull() ? -8.f : 8.f;
			auto Structure = [](const FDiceColumnState &Col, bool Vulnerable) {
				float Bias = 0.f;
				for (int I = 0; I < Col.Dice.Num(); ++I)
					for (int J = 0; J < I; ++J)
					{
						const int X = Col.Dice[I].Face, Y = Col.Dice[J].Face;
						if (X <= 4 && Y <= 4)
							Bias += X == Y ? 1.8f : 0.6f;
						if (Vulnerable && X == Y && X >= 6 && !Col.Dice[I].bIndestructible &&
							!Col.Dice[J].bIndestructible)
							Bias -= 0.45f * X;
					}
				return Bias;
			};
			V += Structure(A, !B.IsFull()) - Structure(B, !A.IsFull());
		}
	return V;
}

template <class Visit> void Moves(const FPosition &P, int S, const FDiceRoll &D, const FMatchRules &Rules, Visit Fn)
{
	const bool Free = Rules.bFreePlacement || Rules.HasRole(S, TEXT("cat"));
	for (int C = 0; C < P.B[S].Columns.Num(); ++C)
	{
		const auto &Col = P.B[S].Columns[C];
		const int First = Col.GetTopRow();
		if (First < 0)
			continue;
		for (int R = First; R < (Free ? Col.Height : First + 1); ++R)
		{
			auto Fx = Score::EvaluatePlacement(P.B[S], P.B[1 - S], C, D, Rules, R);
			if (Fx.LandingRow != INDEX_NONE)
				Fn(C, R, Fx);
		}
	}
}
} // namespace

FDecision HardPolicy(const FDiceMatchSnapshot &S)
{
	FDecision Best;
	const int Side = S.CurrentPicker, Other = 1 - Side;
	if ((S.Phase != EDicePhase::Draft && S.Phase != EDicePhase::Place) || !S.Boards.IsValidIndex(Side) ||
		!S.Boards.IsValidIndex(Other) || !S.Pools.IsValidIndex(Side) || !S.Pools.IsValidIndex(Other))
		return Best;
	FPosition Start{{S.Boards[0], S.Boards[1]}, {S.Captures[0], S.Captures[1]}};
	TArray<TArray<int32>> Hands;
	if (Side == 1 && S.PublicLoadouts.IsValidIndex(Other))
	{
		// Common samples for all candidate moves; independent of the live match RNG.
		FRandomStream Model(7717 + S.Round * 131);
		const auto &Bag = S.PublicLoadouts[Other];
		for (int N = 0; N < 16; ++N)
		{
			auto &Hand = Hands.AddDefaulted_GetRef();
			for (auto Type : UDiceRollLibrary::DrawTypes(Bag, Model))
				Hand.AddUnique(UDiceRollLibrary::PickFace(Type, Bag, Model));
		}
	}
	else
	{
		auto &Hand = Hands.AddDefaulted_GetRef();
		for (const auto &D : S.Pools[Other].Dice)
			Hand.AddUnique(D.Face);
	}
	TArray<int> Faces;
	for (const auto &Hand : Hands)
		for (int Face : Hand)
			Faces.AddUnique(Face);
	float Highest = -FLT_MAX, Gain = 0.f;
	const auto &Pool = S.Pools[Side];
	const float Before = PositionValue(Start, Side, false, S.Rules);
	for (const auto &D : Pool.Dice)
	{
		if (S.Phase == EDicePhase::Place && Pool.PendingDieId != D.DieId)
			continue;
		Moves(Start, Side, D, S.Rules, [&](int C, int R, const FDicePlacementEffect &Fx) {
			FPosition After = Start;
			Project(After, Side, C, D, Fx, S.Rules);
			const float Immediate = PositionValue(After, Side, Side == 1, S.Rules);
			float V = Immediate;
			if (!(Side == 1 && (After.B[0].IsFull() || After.B[1].IsFull())))
			{
				TMap<int, float> WorstByFace;
				for (int Face : Faces)
				{
					float Worst = FLT_MAX;
					FDiceRoll Reply(EDiceType::D20, Face, Other);
					Moves(After, Other, Reply, S.Rules, [&](int K, int L, const FDicePlacementEffect &Hit) {
						FPosition End = After;
						Project(End, Other, K, Reply, Hit, S.Rules);
						Worst = FMath::Min(Worst, PositionValue(End, Side, Other == 1, S.Rules));
					});
					WorstByFace.Add(Face, Worst == FLT_MAX ? Immediate : Worst);
				}
				float Sum = 0;
				for (const auto &Hand : Hands)
				{
					float Worst = FLT_MAX;
					for (int Face : Hand)
						Worst = FMath::Min(Worst, WorstByFace.FindChecked(Face));
					Sum += Worst == FLT_MAX ? Immediate : Worst;
				}
				V = 0.12f * Immediate + 0.88f * Sum / Hands.Num();
			}
			if (V > Highest)
			{
				Highest = V;
				Gain = Immediate - Before;
				Best.DieId = D.DieId;
				Best.Column = C;
				Best.Row = R;
			}
		});
	}
	if (Best.DieId != INDEX_NONE)
	{
		Best.Action = S.Phase == EDicePhase::Draft ? EAction::Select : EAction::Place;
		if (Best.Action == EAction::Select && S.Redraws.IsValidIndex(Side) && S.Redraws[Side] > 0 &&
			Highest < EndValue * 0.5f && (Gain < 2.f + 0.55f * S.Redraws[Side] || Highest < -EndValue * 0.5f))
			Best.Action = EAction::Redraw;
	}
	return Best;
}
} // namespace DiceAI
