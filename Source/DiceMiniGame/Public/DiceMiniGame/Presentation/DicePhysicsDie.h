// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceMiniGame/Data/DiceVisualConfig.h"
#include "DiceMiniGame/Types/DiceRoll.h"
#include "DicePhysicsDie.generated.h"

namespace DiceMesh { struct FPolyhedron; }
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceDieSettledSignature, ADicePhysicsDie*, Die);

/**
 * 一枚物理骰子。几何体按骰型生成（D4 四面体 / D6 立方体 / D8 八面体 / D10 五角双锥），
 * 碰撞用凸包，结果由后端给定（GDD 6.2 / 16.4）：
 *   - 先拿到目标点数，再让它在真实场景里碰撞、弹跳；
 *   - 角速度低于阈值后，用 0.15–0.25 秒的四元数插值吸附到「目标点数那一面朝上」；
 *   - 表演失败（超时）也强制定格到目标朝向，结果永远不改。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 物理骰子"))
class DICEMINIGAME_API ADicePhysicsDie : public AActor
{
	GENERATED_BODY()

public:
	ADicePhysicsDie();

	/** 程序化网格 + 凸包碰撞体。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Die")
	TObjectPtr<UProceduralMeshComponent> DieMesh;

	/** 吸附/定格完成后广播。 */
	UPROPERTY(BlueprintAssignable, Category = "Die")
	FDiceDieSettledSignature OnDieSettled;

	/** 基础半径（世界单位，缩放前）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Die", meta = (ClampMin = "2.0"))
	float DieRadius = 62.f;

	/** 是否在每个面上绘制点数数字（黑色，压在骰体染色之上）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Die")
	bool bShowFaceNumbers = true;

	/** 数字颜色（黑）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Die")
	FLinearColor FaceNumberColor = FLinearColor::Black;

	/** 一次性应用表现/物理参数（来自 UDiceStageConfigDataAsset）。 */
	UFUNCTION(BlueprintCallable, Category = "Die")
	void ApplyPresentationConfig(float InDieRadius, float InSettleAngularSpeed, float InMinRollTime, float InMaxRollTime, float InSettleBlendTime);

	/** 初始化：按骰型生成几何体、上色、绑定后端结果。 */
	UFUNCTION(BlueprintCallable, Category = "Die")
	void InitDie(const FDiceRoll& InRoll, const FDiceVisualConfig& Visual);

	/** 抛出去（世界空间冲量 + 扭矩）。 */
	UFUNCTION(BlueprintCallable, Category = "Die")
	void LaunchRoll(const FVector& Impulse, const FVector& TorqueImpulse);

	/** 立刻定格到目标点数朝向（跳过表演用）。 */
	UFUNCTION(BlueprintCallable, Category = "Die")
	void SnapToResultImmediately();

	UFUNCTION(BlueprintPure, Category = "Die")
	const FDiceRoll& GetRoll() const { return Roll; }

	UFUNCTION(BlueprintPure, Category = "Die")
	bool IsSettled() const { return RollState == ERollState::Settled; }

	/** 该骰型的面数。 */
	UFUNCTION(BlueprintPure, Category = "Die")
	static int32 GetFaceCount(EDiceType Type);

	/** 该骰型第 Face 面（1 基）对应的本地朝外法线。 */
	UFUNCTION(BlueprintPure, Category = "Die")
	static FVector GetLocalFaceNormal(EDiceType Type, int32 Face);

	/** 保留当前航向，只扶正最接近朝上的面；数字在定格时揭示。 */
	UFUNCTION(BlueprintPure, Category = "Die")
	FQuat ComputeTargetQuat() const;

void Park();

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	FDiceRoll Roll;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BodyMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DieMaterial;

	/** 每面一个数字（TextRenderComponent，随骰子一起转）。 */
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> FaceNumberTexts;

	/** 角速度低于该值（度/秒）即可开始吸附。 */
	UPROPERTY(EditAnywhere, Category = "Die", meta = (ClampMin = "1"))
	float SettleAngularSpeedThreshold = 45.f;

	/** 抛出去后至少飞这么久才允许吸附。 */
	UPROPERTY(EditAnywhere, Category = "Die", meta = (ClampMin = "0"))
	float MinRollTime = 1.1f;

	/** 超时强制定格。 */
	UPROPERTY(EditAnywhere, Category = "Die", meta = (ClampMin = "0"))
	float MaxRollTime = 3.f;

	/** 吸附插值时长（GDD 16.4：0.15–0.25s）。 */
	UPROPERTY(EditAnywhere, Category = "Die", meta = (ClampMin = "0.05", ClampMax = "0.6"))
	float SettleBlendTime = 0.22f;

	float ElapsedTime = 0.f;
	float SettleElapsed = 0.f;
	enum class ERollState : uint8 { Idle, Rolling, Settling, Settled };
	ERollState RollState = ERollState::Idle;
	FQuat SettleStartQuat = FQuat::Identity;
	FQuat SettleTargetQuat = FQuat::Identity;

	float BuiltRadius = -1.f;
	void BuildDieGeometry(EDiceType Type);
	void BuildFaceNumbers();
	int32 FindLandingFace(const DiceMesh::FPolyhedron& Poly) const;
	void RevealFaceNumbers();
	void ApplyDieColor(const FLinearColor& Color);
	void StartSettle();
	void FinishSettle();
};
