// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "DiceMiniGame/Enums/DiceEase.h"
#include "UObject/Object.h"
#include "DiceUIAnimator.generated.h"

/**
 * 轻量补间器（一个控件一个，UObject 持有）。
 *
 * 为什么不用 UUserWidget::NativeTick：
 *   UMG 默认 Auto 的 Tick 判定是「整个控件树」级别的，几十个格子在场景里挂着时每帧都有虚调用开销。
 *   这里改成「只在有补间时才挂一次 FTSTicker」，补间跑完立刻摘掉，空闲时零开销。
 *
 * 用法（在 Widget 里）：
 *   Animator = NewObject<UDiceUIAnimator>(this);
 *   Animator->Play(0.22f, EDiceEase::OutBack, [WeakThis](float E) { ... });
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice UI 补间器"))
class DICEMINIGAME_API UDiceUIAnimator : public UObject
{
	GENERATED_BODY()

public:
	/** 一次性补间：Update 收到缓动后的 0–1。 */
	int32 Play(float Duration, EDiceEase Ease, TFunction<void(float)> Update, TFunction<void()> Finish = nullptr, float Delay = 0.f);

	/** 循环补间：Update 每次收到 0–1 的相位（适合呼吸/脉冲）。Stop(Handle) 结束。 */
	int32 PlayLoop(float Period, EDiceEase Ease, TFunction<void(float)> Update);

	/** 立即停掉某个补间（不触发 Finish）。 */
	void Stop(int32 Handle);

	void StopAll();

	bool IsPlaying(int32 Handle) const;

	int32 Num() const { return Tweens.Num(); }

	//~ Begin UObject
	virtual void BeginDestroy() override;
	//~ End UObject

private:
	struct FDiceTween
	{
		int32 Handle = INDEX_NONE;
		float Duration = 0.f;
		float Elapsed = 0.f;
		float Delay = 0.f;
		EDiceEase Ease = EDiceEase::OutCubic;
		bool bLoop = false;
		TFunction<void(float)> Update;
		TFunction<void()> Finish;
	};

	bool Tick(float DeltaTime);
	void EnsureTicker();
	void ReleaseTicker();

	TArray<FDiceTween> Tweens;
	int32 NextHandle = 1;
	FTSTicker::FDelegateHandle TickerHandle;
};
