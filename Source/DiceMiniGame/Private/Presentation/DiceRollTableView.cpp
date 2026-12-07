// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Presentation/DiceRollTableView.h"

#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DiceMiniGame/Data/DiceStageConfigDataAsset.h"
#include "DiceMiniGame/Data/DiceVisualSetDataAsset.h"
#include "DiceMiniGame/Libraries/DicePaletteLibrary.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/Logging/DiceLog.h"
#include "DiceMiniGame/Presentation/DicePhysicsDie.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace DiceStagePrivate
{
	/**
	 * 竞技场尺寸：X 方向 800（左右各 400 一人一半），Y 方向 640。
	 * 机位用 (-90, 0, 0) 正上方俯视 → 屏幕横向 = 世界 Y(640)、竖向 = 世界 X(400)，
	 * 纵横比 640/400 = 1.6，正好等于 16:10 机位窗，画面不拉伸，可视范围 = 档边范围。
	 */
	static constexpr float HalfLengthX = 320.f;
	static constexpr float HalfWidthY = 240.f;
	/** 档边高度（足够挡住弹飞的骰子）。 */
	static constexpr float WallHeight = 150.f;
	/** 机位高度：FOV 60 时竖向覆盖 2*H*tan(30°) ≈ X 方向 335（半场 320，留一点边距）。 */
	static constexpr float CameraHeight = 290.f;
	static constexpr float CameraFOV = 60.f;

	/** 玩家半场中心（X < 0）。 */
	static const FVector PlayerHalfCenter(-HalfLengthX * 0.5f, 0.f, 0.f);
	/** 对手半场中心（X > 0）。 */
	static const FVector OpponentHalfCenter(HalfLengthX * 0.5f, 0.f, 0.f);
}

ADiceRollTableView::ADiceRollTableView()
{
	PrimaryActorTick.bCanEverTick = false;

	StageRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StageRoot"));
	SetRootComponent(StageRoot);

	// ---- 台面 ----
	TableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TableMesh"));
	TableMesh->SetupAttachment(StageRoot);
	TableMesh->SetMobility(EComponentMobility::Movable);
	TableMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TableMesh->SetCollisionObjectType(ECC_WorldStatic);
	TableMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	TableMesh->SetRelativeScale3D(FVector(6.4f, 4.8f, 0.2f));

	// ---- 挡边（防止骰子飞出机位） ----
	auto MakeWall = [this](const TCHAR* Name, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Wall = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Wall->SetupAttachment(StageRoot);
		Wall->SetMobility(EComponentMobility::Movable);
		Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Wall->SetRelativeLocation(Location);
		Wall->SetRelativeScale3D(Scale);
		return Wall;
	};
	const float WallZ = DiceStagePrivate::WallHeight * 0.5f;
	const float WallScaleZ = DiceStagePrivate::WallHeight / 100.f;
	WallMeshes.Add(MakeWall(TEXT("WallXPos"), FVector(DiceStagePrivate::HalfLengthX, 0.f, WallZ), FVector(0.2f, 5.0f, WallScaleZ)));
	WallMeshes.Add(MakeWall(TEXT("WallXNeg"), FVector(-DiceStagePrivate::HalfLengthX, 0.f, WallZ), FVector(0.2f, 5.0f, WallScaleZ)));
	WallMeshes.Add(MakeWall(TEXT("WallYPos"), FVector(0.f, DiceStagePrivate::HalfWidthY, WallZ), FVector(6.6f, 0.2f, WallScaleZ)));
	WallMeshes.Add(MakeWall(TEXT("WallYNeg"), FVector(0.f, -DiceStagePrivate::HalfWidthY, WallZ), FVector(6.6f, 0.2f, WallScaleZ)));

	// ---- 灯光（SceneCapture 需要自己照亮，不然截出来是黑的） ----
	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
	KeyLight->SetupAttachment(StageRoot);
	KeyLight->SetRelativeLocation(FVector(DiceStagePrivate::PlayerHalfCenter.X, 0.f, 250.f));
	KeyLight->SetIntensity(2600.f);
	KeyLight->SetCastShadows(false);
	KeyLight->SetAttenuationRadius(1600.f);
	KeyLight->SetLightColor(FLinearColor(1.f, 0.88f, 0.72f));
	KeyLight->SetMobility(EComponentMobility::Movable);

	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLight"));
	RimLight->SetupAttachment(StageRoot);
	RimLight->SetRelativeLocation(FVector(DiceStagePrivate::OpponentHalfCenter.X, 0.f, 250.f));
	RimLight->SetIntensity(2200.f);
	RimLight->SetCastShadows(false);
	RimLight->SetAttenuationRadius(1600.f);
	RimLight->SetLightColor(FLinearColor(0.62f, 0.74f, 1.f));
	RimLight->SetMobility(EComponentMobility::Movable);

	// 灯光说明：不加方向光（关卡已有 Sun，多个方向光会互相竞争并报警告）。
	// 顶光用两盏「垂直向下 + 不投影」的聚光灯：骰子上表面均匀受光、没有斜投影把数字压黑。
	auto MakeTopLight = [this](const TCHAR* Name, const FVector& Location)
	{
		USpotLightComponent* Spot = CreateDefaultSubobject<USpotLightComponent>(Name);
		Spot->SetupAttachment(StageRoot);
		Spot->SetRelativeLocation(Location);
		Spot->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
		Spot->SetIntensity(30000.f);
		Spot->SetAttenuationRadius(1600.f);
		Spot->SetInnerConeAngle(50.f);
		Spot->SetOuterConeAngle(80.f);
		Spot->SetLightColor(FLinearColor(1.f, 0.98f, 0.95f));
		Spot->SetCastShadows(false);
		Spot->SetMobility(EComponentMobility::Movable);
		return Spot;
	};

	PlayerTopLight = MakeTopLight(TEXT("PlayerTopLight"), FVector(DiceStagePrivate::PlayerHalfCenter.X, 0.f, 430.f));
	OpponentTopLight = MakeTopLight(TEXT("OpponentTopLight"), FVector(DiceStagePrivate::OpponentHalfCenter.X, 0.f, 430.f));

	// ---- 双机位 ----
	PlayerCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PlayerCapture"));
	PlayerCapture->SetupAttachment(StageRoot);
	// 正上方俯视（不歪头）：屏幕横向 = 世界 Y(640)、竖向 = 世界 X(400) = 16:10
	// 正交投影：可视范围只由 OrthoWidth 决定，两台机位完全一致（与 FOV / 高度无关）
	PlayerCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	PlayerCapture->OrthoWidth = (DiceStagePrivate::HalfWidthY * 2.f) * 1.08f;
	PlayerCapture->SetRelativeLocation(FVector(DiceStagePrivate::PlayerHalfCenter.X, 0.f, DiceStagePrivate::CameraHeight));
	PlayerCapture->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	PlayerCapture->FOVAngle = DiceStagePrivate::CameraFOV;
	PlayerCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	PlayerCapture->bCaptureEveryFrame = false;
	PlayerCapture->bCaptureOnMovement = false;

	OpponentCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("OpponentCapture"));
	OpponentCapture->SetupAttachment(StageRoot);
	OpponentCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	OpponentCapture->OrthoWidth = (DiceStagePrivate::HalfWidthY * 2.f) * 1.08f;
	OpponentCapture->SetRelativeLocation(FVector(DiceStagePrivate::OpponentHalfCenter.X, 0.f, DiceStagePrivate::CameraHeight));
	OpponentCapture->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	OpponentCapture->FOVAngle = DiceStagePrivate::CameraFOV;
	OpponentCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	OpponentCapture->bCaptureEveryFrame = false;
	OpponentCapture->bCaptureOnMovement = false;

	// ---- 默认网格 ----
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		TableMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ADiceRollTableView::BeginPlay()
{
	Super::BeginPlay();
	ResolveStageConfig();
	ApplyStageConfig();
	EnsureRenderTargets();
	UpdateCaptureTextures();
	ApplyStageMaterials();
}

void ADiceRollTableView::ResolveStageConfig()
{
	if (StageConfig)
	{
		return;
	}
	// 没手动指定就找默认数据资产（策划可在 DA_DiceStageConfig 里调尺寸/机位/手势）
	StageConfig = LoadObject<UDiceStageConfigDataAsset>(nullptr, UDiceStageConfigDataAsset::GetDefaultAssetPath());
}

void ADiceRollTableView::ApplyStageConfig()
{
	if (!StageConfig)
	{
		return;
	}

	const float HalfLength = FMath::Max(100.f, StageConfig->HalfLengthX);
	const float HalfWidth = FMath::Max(100.f, StageConfig->HalfWidthY);
	const float WallZ = StageConfig->WallHeight * 0.5f;
	const float WallScaleZ = StageConfig->WallHeight / 100.f;

	// 台面：基本体是 100x100x100
	if (TableMesh)
	{
		TableMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
		TableMesh->SetRelativeScale3D(FVector(HalfLength * 2.f / 100.f, HalfWidth * 2.f / 100.f, 0.2f));
	}

	// 档边：贴住机位可见范围
	const float WallThickness = 0.2f;
	if (WallMeshes.IsValidIndex(0) && WallMeshes[0])
	{
		WallMeshes[0]->SetRelativeLocation(FVector(HalfLength, 0.f, WallZ));
		WallMeshes[0]->SetRelativeScale3D(FVector(WallThickness, (HalfWidth * 2.f + 20.f) / 100.f, WallScaleZ));
	}
	if (WallMeshes.IsValidIndex(1) && WallMeshes[1])
	{
		WallMeshes[1]->SetRelativeLocation(FVector(-HalfLength, 0.f, WallZ));
		WallMeshes[1]->SetRelativeScale3D(FVector(WallThickness, (HalfWidth * 2.f + 20.f) / 100.f, WallScaleZ));
	}
	if (WallMeshes.IsValidIndex(2) && WallMeshes[2])
	{
		WallMeshes[2]->SetRelativeLocation(FVector(0.f, HalfWidth, WallZ));
		WallMeshes[2]->SetRelativeScale3D(FVector((HalfLength * 2.f + 20.f) / 100.f, WallThickness, WallScaleZ));
	}
	if (WallMeshes.IsValidIndex(3) && WallMeshes[3])
	{
		WallMeshes[3]->SetRelativeLocation(FVector(0.f, -HalfWidth, WallZ));
		WallMeshes[3]->SetRelativeScale3D(FVector((HalfLength * 2.f + 20.f) / 100.f, WallThickness, WallScaleZ));
	}

	// 机位：正上方俯视（屏幕横向 = 世界 Y，竖向 = 世界 X）
	// 两台机位参数必须完全一致：正交投影 + 同一个 OrthoWidth，只有水平位置相反
	const float OrthoWidth = (HalfWidth * 2.f) * 1.08f;
	if (PlayerCapture)
	{
		PlayerCapture->ProjectionType = ECameraProjectionMode::Orthographic;
		PlayerCapture->OrthoWidth = OrthoWidth;
		PlayerCapture->SetRelativeLocation(FVector(-HalfLength * 0.5f, 0.f, StageConfig->CameraHeight));
		PlayerCapture->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
		PlayerCapture->FOVAngle = StageConfig->CameraFOV;
	}
	if (OpponentCapture)
	{
		OpponentCapture->ProjectionType = ECameraProjectionMode::Orthographic;
		OpponentCapture->OrthoWidth = OrthoWidth;
		OpponentCapture->SetRelativeLocation(FVector(HalfLength * 0.5f, 0.f, StageConfig->CameraHeight));
		OpponentCapture->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
		OpponentCapture->FOVAngle = StageConfig->CameraFOV;
	}
	if (PlayerTopLight)
	{
		PlayerTopLight->SetRelativeLocation(FVector(-HalfLength * 0.5f, 0.f, StageConfig->CameraHeight + 140.f));
		PlayerTopLight->SetIntensity(StageConfig->TopLightIntensity);
	}
	if (OpponentTopLight)
	{
		OpponentTopLight->SetRelativeLocation(FVector(HalfLength * 0.5f, 0.f, StageConfig->CameraHeight + 140.f));
		OpponentTopLight->SetIntensity(StageConfig->TopLightIntensity);
	}
	if (KeyLight)
	{
		KeyLight->SetIntensity(StageConfig->AmbientLightIntensity);
	}
	if (RimLight)
	{
		RimLight->SetIntensity(StageConfig->AmbientLightIntensity * 0.85f);
	}

	// 其它可覆盖项
	RenderTargetSize = StageConfig->RenderTargetSize;
	MaxPresentationTime = StageConfig->MaxPresentationTime;
	if (StageConfig->VisualSet)
	{
		VisualSet = StageConfig->VisualSet;
	}
	if (StageConfig->DieActorClass)
	{
		DieActorClass = StageConfig->DieActorClass;
	}
}

void ADiceRollTableView::ApplyStageMaterials()
{
	// 暗色石质调（GDD 11.1）：台面与挡边统一染色，避免相机截出来是默认灰格子
	static const FLinearColor TableColor(0.085f, 0.075f, 0.080f, 1.f);
	static const FLinearColor WallColor(0.150f, 0.130f, 0.120f, 1.f);

	TArray<UStaticMeshComponent*> Meshes;
	GetComponents<UStaticMeshComponent>(Meshes);
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		UMaterialInterface* Base = Mesh ? Mesh->GetMaterial(0) : nullptr;
		if (!Base)
		{
			continue;
		}

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Mesh);
		if (!MID)
		{
			continue;
		}
		MID->SetVectorParameterValue(TEXT("Color"), Mesh == TableMesh ? TableColor : WallColor);
		Mesh->SetMaterial(0, MID);
	}
}

void ADiceRollTableView::EnsureRenderTargets()
{
	const int32 Size = FMath::Max(128, RenderTargetSize);

	if (!PlayerRenderTarget)
	{
		PlayerRenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("PlayerRenderTarget"));
		PlayerRenderTarget->ClearColor = FLinearColor(0.02f, 0.02f, 0.03f, 1.f);
		PlayerRenderTarget->InitAutoFormat(Size, FMath::RoundToInt(Size * 0.625f));
		PlayerRenderTarget->UpdateResourceImmediate(true);
	}

	if (!OpponentRenderTarget)
	{
		OpponentRenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("OpponentRenderTarget"));
		OpponentRenderTarget->ClearColor = FLinearColor(0.02f, 0.02f, 0.03f, 1.f);
		OpponentRenderTarget->InitAutoFormat(Size, FMath::RoundToInt(Size * 0.625f));
		OpponentRenderTarget->UpdateResourceImmediate(true);
	}
}

void ADiceRollTableView::UpdateCaptureTextures()
{
	if (PlayerCapture)
	{
		PlayerCapture->TextureTarget = PlayerRenderTarget;
	}
	if (OpponentCapture)
	{
		OpponentCapture->TextureTarget = OpponentRenderTarget;
	}
}

FDiceVisualConfig ADiceRollTableView::ResolveVisualConfig(const EDiceType Type) const
{
	if (VisualSet)
	{
		if (const FDiceVisualConfig* Found = VisualSet->Find(Type))
		{
			return *Found;
		}
	}

	// 内置默认：颜色统一取色阶（D6 白 / D8 绿 / D10 蓝 / D12 紫 / D20 橙），质量按骰型区分（GDD 11.2）
	FDiceVisualConfig Config;
	Config.Color = UDicePaletteLibrary::GetDiceColor(Type);
	switch (Type)
	{
	case EDiceType::D6:		Config.Mass = 1.5f; Config.Scale = FVector(0.42f); break;
	case EDiceType::D8:		Config.Mass = 2.0f; Config.Scale = FVector(0.46f); break;
	case EDiceType::D10:	Config.Mass = 2.5f; Config.Scale = FVector(0.5f); break;
	case EDiceType::D12:	Config.Mass = 2.8f; Config.Scale = FVector(0.52f); break;
	case EDiceType::D20:	Config.Mass = 3.f; Config.Scale = FVector(0.56f); break;
	default:				break;
	}
	return Config;
}

void ADiceRollTableView::BeginRoll(const TArray<FDicePoolState>& Pools, const int32 Seed, int32 Side)
{
	SetLiveCapture(false);
	RemoveDice(Side);
	PresentingSide = Side;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UClass* DieClass = DieActorClass ? DieActorClass.Get() : ADicePhysicsDie::StaticClass();
	FRandomStream Stream(Seed);

	SetLiveCapture(true);
	bRolling = true;
	PendingSettleCount = 0;

	for (int32 PoolIndex = 0; PoolIndex < Pools.Num(); ++PoolIndex)
	{
		const FDicePoolState& Pool = Pools[PoolIndex];
		if (Side != INDEX_NONE && Pool.OwnerIndex != Side) continue;
		const bool bIsPlayer = (Pool.OwnerIndex == 0);
		const FVector HalfCenter = bIsPlayer ? DiceStagePrivate::PlayerHalfCenter : DiceStagePrivate::OpponentHalfCenter;

		for (int32 DieIndex = 0; DieIndex < Pool.Dice.Num(); ++DieIndex)
		{
			const FDiceRoll& Roll = Pool.Dice[DieIndex];

			const float SpreadY = (DieIndex - (Pool.Dice.Num() - 1) * 0.5f) * 100.f;
			const FVector SpawnLocation = GetActorLocation() + HalfCenter + FVector(
				Stream.FRandRange(-90.f, 90.f),
				SpreadY + Stream.FRandRange(-25.f, 25.f),
				190.f + DieIndex * 18.f);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const int32 Spare = SpareDice.IndexOfByPredicate([&](const auto& Item){ return IsValid(Item.Get()) && Item->GetClass() == DieClass && Item->GetRoll().Type == Roll.Type; });
			ADicePhysicsDie* Die = nullptr;
			if (Spare != INDEX_NONE)
			{
				Die = SpareDice[Spare];
				SpareDice.RemoveAtSwap(Spare);
				Die->SetActorLocationAndRotation(SpawnLocation, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			}
			else Die = World->SpawnActor<ADicePhysicsDie>(DieClass, SpawnLocation, FRotator::ZeroRotator, Params);
			if (!Die)
			{
				continue;
			}

			if (StageConfig)
			{
				Die->ApplyPresentationConfig(
					StageConfig->DieRadius,
					StageConfig->SettleAngularSpeedThreshold,
					StageConfig->MinRollTime,
					StageConfig->MaxRollTime,
					StageConfig->SettleBlendTime);
			}
			Die->InitDie(Roll, ResolveVisualConfig(Roll.Type));
			Die->OnDieSettled.AddDynamic(this, &ADiceRollTableView::HandleDieSettled);
			SpawnedDice.Add(Die);
			++PendingSettleCount;

			// 朝本方半场中心抛（保证留在自己的机位里）：世界空间冲量 + 随机扭矩
			const FVector ToCenter = (GetActorLocation() + HalfCenter) - SpawnLocation;
			const FVector Impulse = (ToCenter.GetSafeNormal() * 260.f + FVector(0.f, 0.f, -120.f)) * ResolveVisualConfig(Roll.Type).Mass;
			const FVector Torque = FVector(
				Stream.FRandRange(-1.f, 1.f),
				Stream.FRandRange(-1.f, 1.f),
				Stream.FRandRange(-1.f, 1.f)) * 900.f;

			Die->LaunchRoll(Impulse, Torque);
		}
	}

	UE_LOG(LogDice, Log, TEXT("掷骰台：抛掷 %d 枚骰子（Seed=%d）"), PendingSettleCount, Seed);

	if (PendingSettleCount <= 0)
	{
		FinishPresentation(false);
		return;
	}

	// 表演总时长上限，到点强制定格
	World->GetTimerManager().SetTimer(PresentationTimeoutHandle, this, &ADiceRollTableView::SkipPresentation, FMath::Max(0.5f, MaxPresentationTime), false);
}

void ADiceRollTableView::HandleDieSettled(ADicePhysicsDie* /*Die*/)
{
	if (!bRolling)
	{
		return;
	}

	PendingSettleCount = FMath::Max(0, PendingSettleCount - 1);
	if (PendingSettleCount == 0)
	{
		FinishPresentation(false);
	}
}

void ADiceRollTableView::FinishPresentation(const bool bSkipped)
{
	if (!bRolling)
	{
		return;
	}

	bRolling = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PresentationTimeoutHandle);
	}

	UE_LOG(LogDice, Log, TEXT("掷骰表演结束（跳过=%s）"), bSkipped ? TEXT("是") : TEXT("否"));
	SetLiveCapture(false, true);
	OnRollFinished.Broadcast(bSkipped);
}

void ADiceRollTableView::SkipPresentation()
{
	if (!bRolling)
	{
		return;
	}

	// 先置位，避免 SnapToResultImmediately 里的广播重入触发重复结束
	bRolling = false;
	PendingSettleCount = 0;

	for (ADicePhysicsDie* Die : SpawnedDice)
	{
		if (Die && !Die->IsSettled())
		{
			Die->SnapToResultImmediately();
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PresentationTimeoutHandle);
	}

	SetLiveCapture(false, true);
	OnRollFinished.Broadcast(true);
}

void ADiceRollTableView::SetLiveCapture(bool bLive, bool bCaptureFinal)
{
 for (int32 Side : {0,1})
 {
  if (PresentingSide != INDEX_NONE && PresentingSide != Side) continue;
  auto* Capture = Side == 0 ? PlayerCapture.Get() : OpponentCapture.Get();
  if (!Capture) continue;
  Capture->bCaptureOnMovement = false;
  Capture->bCaptureEveryFrame = bLive;
  if (bCaptureFinal && Capture->TextureTarget) Capture->CaptureSceneDeferred();
 }
}

void ADiceRollTableView::RemoveDice(int32 Side)
{
 for (int32 I = SpawnedDice.Num()-1; I >= 0; --I)
 {
  auto* Die = SpawnedDice[I].Get();
  if (IsValid(Die) && Side != INDEX_NONE && Die->GetRoll().OwnerIndex != Side) continue;
  if (IsValid(Die))
  {
   Die->OnDieSettled.RemoveDynamic(this, &ADiceRollTableView::HandleDieSettled);
   if (SpareDice.Num() < 32) { Die->Park(); SpareDice.Add(Die); }
   else Die->Destroy();
  }
  SpawnedDice.RemoveAtSwap(I);
 }
}

void ADiceRollTableView::ClearStage()
{
 if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(PresentationTimeoutHandle);
 bRolling = false;
 PendingSettleCount = 0;
 PresentingSide = INDEX_NONE;
 SetLiveCapture(false);
 RemoveDice(INDEX_NONE);
 for (ADicePhysicsDie* Die : SpareDice) if (IsValid(Die)) Die->Destroy();
 SpareDice.Reset();
}

void ADiceRollTableView::EndPlay(const EEndPlayReason::Type Reason)
{
 ClearStage();
 Super::EndPlay(Reason);
}
