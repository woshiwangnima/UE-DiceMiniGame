// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceMiniGame/Data/DiceVisualConfig.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceRollTableView.generated.h"

class ADicePhysicsDie;
class UDiceStageConfigDataAsset;
class UDiceVisualSetDataAsset;
class UPointLightComponent;
class USpotLightComponent;
class USceneCaptureComponent2D;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceRollPresentationFinished, bool, bSkipped);

/**
 * 掷骰台 + 双机位（GDD 6.1 / 11.3）。
 *
 * - 台面是一块真实碰撞体，骰子在这里被真实抛掷、弹跳、互相碰撞；
 * - PlayerCapture 从台面中心看向玩家半场（HUD 左下角镜头），
 *   OpponentCapture 看向对手半场（HUD 右上角镜头）；
 * - 两台相机各自输出一张 RenderTarget，由 UDiceCameraPaneWidget 显示；
 * - 每枚骰子的最终点数由后端（UDiceRollDirector / UDiceRollLibrary）给定，
 *   物理只负责表演，结束时吸附到「目标点数朝上」（GDD 6.2）。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 掷骰台"))
class DICEMINIGAME_API ADiceRollTableView : public AActor
{
	GENERATED_BODY()

public:
	ADiceRollTableView();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<USceneComponent> StageRoot;

	/** 台面（带碰撞，骰子在上面弹跳）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<UStaticMeshComponent> TableMesh;

	/** 玩家机位（HUD 左下角）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USceneCaptureComponent2D> PlayerCapture;

	/** 对手机位（HUD 右上角）。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USceneCaptureComponent2D> OpponentCapture;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<UPointLightComponent> RimLight;

	/** 正上方顶光（每方一盏，垂直向下、不投影）：骰子上表面均匀受光，数字读得清。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<USpotLightComponent> PlayerTopLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage")
	TObjectPtr<USpotLightComponent> OpponentTopLight;


	/** 输出给 UMG 的渲染目标（留空则运行时按 RenderTargetSize 创建）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<UTextureRenderTarget2D> PlayerRenderTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<UTextureRenderTarget2D> OpponentRenderTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "128"))
	int32 RenderTargetSize = 512;

	/** 骰子 Actor 类（默认 ADicePhysicsDie）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	TSubclassOf<ADicePhysicsDie> DieActorClass;

	/** 骰型表现配置表（数据驱动，留空用内置默认）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	TObjectPtr<UDiceVisualSetDataAsset> VisualSet;

	/** 掷骰台 / 机位 / 投掷参数（留空自动加载 DA_DiceStageConfig）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	TObjectPtr<UDiceStageConfigDataAsset> StageConfig;

	/** 表演总时长上限，到点强制定格（GDD 6.2「表演失败不改变结果」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice", meta = (ClampMin = "0.5"))
	float MaxPresentationTime = 4.5f;

	UPROPERTY(BlueprintAssignable, Category = "Dice")
	FDiceRollPresentationFinished OnRollFinished;

	/** 开始一轮掷骰表演（Pools 是后端已经算好的结果）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void BeginRoll(const TArray<FDicePoolState>& Pools, int32 Seed, int32 Side = -1);

	/** 跳过表演：全部定格并立即完成。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void SkipPresentation();

	/** 清场（换轮/重开）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void ClearStage();

	UFUNCTION(BlueprintPure, Category = "Camera")
	UTextureRenderTarget2D* GetPlayerRenderTarget() const { return PlayerRenderTarget; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	UTextureRenderTarget2D* GetOpponentRenderTarget() const { return OpponentRenderTarget; }

	UFUNCTION(BlueprintPure, Category = "Dice")
	bool IsRolling() const { return bRolling; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<ADicePhysicsDie>> SpawnedDice;

	/** 四面档边（顺序：+X / -X / +Y / -Y），按配置重排。 */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WallMeshes;

	UPROPERTY(Transient) TArray<TObjectPtr<ADicePhysicsDie>> SpareDice;
	FTimerHandle PresentationTimeoutHandle;
	int32 PendingSettleCount = 0;
	bool bRolling = false;

	UFUNCTION()
	void HandleDieSettled(ADicePhysicsDie* Die);

	void ResolveStageConfig();
	void ApplyStageConfig();
	void EnsureRenderTargets();
	void UpdateCaptureTextures();
	void ApplyStageMaterials();
	void FinishPresentation(bool bSkipped);
	void SetLiveCapture(bool bLive, bool bCaptureFinal = false);
	void RemoveDice(int32 Side);
	int32 PresentingSide = INDEX_NONE;
	FDiceVisualConfig ResolveVisualConfig(EDiceType Type) const;
};
