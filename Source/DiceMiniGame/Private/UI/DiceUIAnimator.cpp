// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceUIAnimator.h"

int32 UDiceUIAnimator::Play(const float Duration, const EDiceEase Ease, TFunction<void(float)> Update, TFunction<void()> Finish, const float Delay)
{
	if (!Update)
	{
		return INDEX_NONE;
	}

	FDiceTween Tween;
	Tween.Handle = NextHandle++;
	Tween.Duration = FMath::Max(Duration, 0.f);
	Tween.Delay = FMath::Max(Delay, 0.f);
	Tween.Ease = Ease;
	Tween.Update = MoveTemp(Update);
	Tween.Finish = MoveTemp(Finish);

	const int32 Handle = Tween.Handle;
	Tweens.Add(MoveTemp(Tween));

	if (Tweens.Last().Delay <= 0.f && Tweens.Last().Duration <= 0.f)
	{
		// 零时长：立刻结算一帧，避免「设置了却永远不生效」
		FDiceTween& Immediate = Tweens.Last();
		Immediate.Update(1.f);
		TFunction<void()> Done = MoveTemp(Immediate.Finish);
		Tweens.Pop();
		if (Done)
		{
			Done();
		}
		return Handle;
	}

	EnsureTicker();
	return Handle;
}

int32 UDiceUIAnimator::PlayLoop(const float Period, const EDiceEase Ease, TFunction<void(float)> Update)
{
	if (!Update)
	{
		return INDEX_NONE;
	}

	FDiceTween Tween;
	Tween.Handle = NextHandle++;
	Tween.Duration = FMath::Max(Period, KINDA_SMALL_NUMBER);
	Tween.Ease = Ease;
	Tween.bLoop = true;
	Tween.Update = MoveTemp(Update);

	const int32 Handle = Tween.Handle;
	Tweens.Add(MoveTemp(Tween));
	EnsureTicker();
	return Handle;
}

void UDiceUIAnimator::Stop(const int32 Handle)
{
	if (Handle == INDEX_NONE)
	{
		return;
	}

	Tweens.RemoveAll([Handle](const FDiceTween& Tween) { return Tween.Handle == Handle; });
	if (Tweens.Num() == 0)
	{
		ReleaseTicker();
	}
}

void UDiceUIAnimator::StopAll()
{
	Tweens.Reset();
	ReleaseTicker();
}

bool UDiceUIAnimator::IsPlaying(const int32 Handle) const
{
	return Tweens.ContainsByPredicate([Handle](const FDiceTween& Tween) { return Tween.Handle == Handle; });
}

void UDiceUIAnimator::EnsureTicker()
{
	if (!TickerHandle.IsValid())
	{
		TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UDiceUIAnimator::Tick));
	}
}

void UDiceUIAnimator::ReleaseTicker()
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
}

bool UDiceUIAnimator::Tick(const float DeltaTime)
{
	// 回调里可能 Stop/Play 别的补间，倒序遍历 + 先摘再调
	for (int32 Index = Tweens.Num() - 1; Index >= 0; --Index)
	{
		if (!Tweens.IsValidIndex(Index))
		{
			continue;
		}

		FDiceTween& Tween = Tweens[Index];

		if (Tween.Delay > 0.f)
		{
			Tween.Delay -= DeltaTime;
			if (Tween.Delay > 0.f)
			{
				continue;
			}
		}

		Tween.Elapsed += DeltaTime;

		if (Tween.bLoop)
		{
			const float Phase = FMath::Fmod(Tween.Elapsed, Tween.Duration) / Tween.Duration;
			if (Tween.Update)
			{
				Tween.Update(DiceEase::Evaluate(Tween.Ease, Phase));
			}
			continue;
		}

		const float Alpha = Tween.Duration <= KINDA_SMALL_NUMBER
			? 1.f
			: FMath::Clamp(Tween.Elapsed / Tween.Duration, 0.f, 1.f);

		if (Tween.Update)
		{
			Tween.Update(DiceEase::Evaluate(Tween.Ease, Alpha));
		}

		if (Alpha >= 1.f)
		{
			TFunction<void()> Finish = MoveTemp(Tween.Finish);
			Tweens.RemoveAt(Index);
			if (Finish)
			{
				Finish();
			}
		}
	}

	if (Tweens.Num() == 0)
	{
		TickerHandle.Reset();
		return false;
	}

	return true;
}

void UDiceUIAnimator::BeginDestroy()
{
	// 必须显式摘掉：Ticker 持有 this 的弱引用，但 UObject 已销毁时不该再被调用
	StopAll();
	Super::BeginDestroy();
}
