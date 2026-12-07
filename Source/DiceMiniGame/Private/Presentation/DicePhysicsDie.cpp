// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Presentation/DicePhysicsDie.h"

#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Presentation/DiceMeshBuilder.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ADicePhysicsDie::ADicePhysicsDie()
{
	PrimaryActorTick.bCanEverTick = true;

	DieMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DieMesh"));
	SetRootComponent(DieMesh);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Base(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BodyMaterial = Base.Object;
	DieMesh->SetMobility(EComponentMobility::Movable);
	DieMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DieMesh->SetCollisionObjectType(ECC_PhysicsBody);
	DieMesh->SetCollisionResponseToAllChannels(ECR_Block);
	DieMesh->SetNotifyRigidBodyCollision(false);
	DieMesh->SetUseCCD(true);
	DieMesh->SetLinearDamping(0.25f);
	DieMesh->SetAngularDamping(0.45f);
	DieMesh->bUseComplexAsSimpleCollision = false;
}

int32 ADicePhysicsDie::GetFaceCount(const EDiceType Type)
{
	return DiceMesh::GetFaceCount(Type);
}

FVector ADicePhysicsDie::GetLocalFaceNormal(const EDiceType Type, const int32 Face)
{
	// 面索引 1 基 → 内部 0 基
	const int32 FaceIndex = FMath::Clamp(Face - 1, 0, FMath::Max(0, DiceMesh::GetFaceCount(Type) - 1));
	return DiceMesh::GetFaceNormal(Type, FaceIndex);
}

void ADicePhysicsDie::BuildDieGeometry(const EDiceType Type)
{
	const DiceMesh::FPolyhedron& Polyhedron = DiceMesh::SharedPolyhedron(Type);

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	DiceMesh::BuildRenderData(Polyhedron, DieRadius, Vertices, Triangles, Normals, UVs);

	DieMesh->ClearAllMeshSections();
	if (Vertices.Num() == 0 || Triangles.Num() == 0)
	{
		return;
	}

	TArray<FLinearColor> EmptyColors;
	TArray<FProcMeshTangent> Tangents;
	Tangents.Reserve(Vertices.Num());
	for (const DiceMesh::FFace& Face : Polyhedron.Faces)
	{
		const FVector Edge = Polyhedron.Vertices[Face.Indices[1]] - Polyhedron.Vertices[Face.Indices[0]];
		for (int32 Index = 0; Index < Face.Indices.Num(); ++Index)
		{
			Tangents.Emplace(Edge.GetSafeNormal(), false);
		}
	}
	DieMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, EmptyColors, Tangents, false);

	// 骰子都是凸多面体 → 用凸包当碰撞体，既准又快
	DieMesh->ClearCollisionConvexMeshes();
	DieMesh->AddCollisionConvexMesh(Vertices);
}

void ADicePhysicsDie::BuildFaceNumbers()
{
	for (UTextRenderComponent* Old : FaceNumberTexts)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	FaceNumberTexts.Reset();

	if (!bShowFaceNumbers)
	{
		return;
	}

	const DiceMesh::FPolyhedron& Polyhedron = DiceMesh::SharedPolyhedron(Roll.Type);
	for (int32 FaceIndex = 0; FaceIndex < Polyhedron.Faces.Num(); ++FaceIndex)
	{
		const DiceMesh::FFace& Face = Polyhedron.Faces[FaceIndex];
		const FVector Normal = Face.Normal;
		const FVector Center = Face.Center * DieRadius;

		// 文字朝向 = 面法线；文字「上」= 世界上方向在该面内的投影（俯视时数字是正的）
		FVector TextUp = FVector::UpVector - Normal * FVector::DotProduct(FVector::UpVector, Normal);
		if (TextUp.SizeSquared() < KINDA_SMALL_NUMBER)
		{
			TextUp = FVector::ForwardVector - Normal * FVector::DotProduct(FVector::ForwardVector, Normal);
		}
		TextUp.Normalize();

		UTextRenderComponent* Number = NewObject<UTextRenderComponent>(this);
		if (!Number)
		{
			continue;
		}
		Number->SetupAttachment(DieMesh);
		Number->RegisterComponent();
		// 数字贴近面并限制在各多边形的内切圆中，避免跨棱悬空。
		double Inradius = DieRadius;
		for (int32 I = 0; I < Face.Indices.Num(); ++I)
		{
			const FVector A = Polyhedron.Vertices[Face.Indices[I]] * DieRadius;
			const FVector B = Polyhedron.Vertices[Face.Indices[(I + 1) % Face.Indices.Num()]] * DieRadius;
			Inradius = FMath::Min(Inradius, FVector::CrossProduct(Center - A, (B - A).GetSafeNormal()).Size());
		}
		Number->SetRelativeLocation(Center + Normal * (DieRadius * 0.008f));
		Number->SetRelativeRotation(FRotationMatrix::MakeFromXZ(Normal, TextUp).Rotator());
		Number->SetVisibility(false); // Reveal the numbering only after the landing face is known.
		Number->SetTextRenderColor(FaceNumberColor.ToFColor(true));
		Number->SetWorldSize(Inradius * 1.35f);
		Number->SetHorizontalAlignment(EHTA_Center);
		Number->SetVerticalAlignment(EVRTA_TextCenter);
		Number->SetCastShadow(false);
		FaceNumberTexts.Add(Number);
	}
}

void ADicePhysicsDie::ApplyDieColor(const FLinearColor& Color)
{
	if (BodyMaterial)
	{
		if (!DieMaterial)
		{
			DieMaterial = UMaterialInstanceDynamic::Create(BodyMaterial, this);
		}
		if (DieMaterial)
		{
			DieMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			DieMesh->SetMaterial(0, DieMaterial);
		}
	}
}

void ADicePhysicsDie::ApplyPresentationConfig(const float InDieRadius, const float InSettleAngularSpeed, const float InMinRollTime, const float InMaxRollTime, const float InSettleBlendTime)
{
	DieRadius = FMath::Max(2.f, InDieRadius);
	SettleAngularSpeedThreshold = FMath::Max(1.f, InSettleAngularSpeed);
	MinRollTime = FMath::Max(0.f, InMinRollTime);
	MaxRollTime = FMath::Max(MinRollTime, InMaxRollTime);
	SettleBlendTime = FMath::Clamp(InSettleBlendTime, 0.05f, 0.6f);
}

void ADicePhysicsDie::InitDie(const FDiceRoll& InRoll, const FDiceVisualConfig& Visual)
{
	const bool bRebuild = BuiltRadius != DieRadius || Roll.Type != InRoll.Type;
	Roll = InRoll;
	if (bRebuild)
	{
		BuildDieGeometry(Roll.Type);
		BuiltRadius = DieRadius;
	}
	if (bRebuild || bShowFaceNumbers != !FaceNumberTexts.IsEmpty()) BuildFaceNumbers();
	for (UTextRenderComponent* Number : FaceNumberTexts) Number->SetVisibility(false);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	ApplyDieColor(Visual.Color);

	SetActorScale3D(Visual.Scale);
	DieMesh->SetMassOverrideInKg(NAME_None, Visual.Mass, true);
	DieMesh->SetLinearDamping(1.f - FMath::Clamp(Visual.Restitution, 0.f, 1.f));
	DieMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
	DieMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ADicePhysicsDie::Park()
{
	DieMesh->SetSimulatePhysics(false);
	SetActorTickEnabled(false);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	RollState = ERollState::Settled;
}

void ADicePhysicsDie::LaunchRoll(const FVector& Impulse, const FVector& TorqueImpulse)
{
	SetActorTickEnabled(true);
	DieMesh->SetSimulatePhysics(true);
	DieMesh->AddImpulse(Impulse, NAME_None, true);
	DieMesh->AddTorqueInRadians(TorqueImpulse, NAME_None, true);
	RollState = ERollState::Rolling;
	ElapsedTime = 0.f;
	SettleElapsed = 0.f;
}

void ADicePhysicsDie::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (RollState == ERollState::Rolling)
	{
		ElapsedTime += DeltaSeconds;

		const float AngularSpeed = DieMesh->GetPhysicsAngularVelocityInDegrees().Size();
		const bool bSlowEnough = ElapsedTime >= MinRollTime && AngularSpeed <= SettleAngularSpeedThreshold
			&& DieMesh->GetPhysicsLinearVelocity().SizeSquared() < FMath::Square(15.f);
		const bool bTimedOut = ElapsedTime >= MaxRollTime;

		if (bSlowEnough || bTimedOut)
		{
			StartSettle();
		}
		return;
	}

	if (RollState == ERollState::Settling)
	{
		SettleElapsed += DeltaSeconds;
		const float Alpha = SettleBlendTime > 0.f ? FMath::Clamp(SettleElapsed / SettleBlendTime, 0.f, 1.f) : 1.f;
		SetActorRotation(FQuat::Slerp(SettleStartQuat, SettleTargetQuat, FMath::SmoothStep(0.f, 1.f, Alpha)).GetNormalized());

		if (Alpha >= 1.f)
		{
			FinishSettle();
		}
	}
}

int32 ADicePhysicsDie::FindLandingFace(const DiceMesh::FPolyhedron& Poly) const
{
	const FVector LocalUp = GetActorQuat().UnrotateVector(FVector::UpVector);
	int32 Best = 0;
	for (int32 I = 1; I < Poly.Faces.Num(); ++I)
	{
		if (FVector::DotProduct(LocalUp, Poly.Faces[I].Normal) > FVector::DotProduct(LocalUp, Poly.Faces[Best].Normal)) Best = I;
	}
	return Best;
}

FQuat ADicePhysicsDie::ComputeTargetQuat() const
{
	const auto& Poly = DiceMesh::SharedPolyhedron(Roll.Type);
	const FVector UpFace = GetActorQuat().RotateVector(Poly.Faces[FindLandingFace(Poly)].Normal);
	return (FQuat::FindBetweenNormals(UpFace, FVector::UpVector) * GetActorQuat()).GetNormalized();
}

void ADicePhysicsDie::RevealFaceNumbers()
{
	const auto& Poly = DiceMesh::SharedPolyhedron(Roll.Type);
	const int32 N = Poly.Faces.Num();
	const int32 Offset = Roll.Face - 1 - FindLandingFace(Poly) + N;
	for (int32 I = 0; I < FaceNumberTexts.Num(); ++I)
	{
		FaceNumberTexts[I]->SetText(FText::AsNumber(1 + (I + Offset) % N));
		FaceNumberTexts[I]->SetVisibility(true);
	}
}

void ADicePhysicsDie::StartSettle()
{
	RollState = ERollState::Settling;
	SettleElapsed = 0.f;

	SettleStartQuat = GetActorQuat();
	SettleTargetQuat = ComputeTargetQuat();

	DieMesh->SetSimulatePhysics(false);
	DieMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
	DieMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ADicePhysicsDie::FinishSettle()
{
	RollState = ERollState::Settled;
	SetActorRotation(SettleTargetQuat);
	RevealFaceNumbers();
	SetActorTickEnabled(false);
	OnDieSettled.Broadcast(this);
}

void ADicePhysicsDie::SnapToResultImmediately()
{
	if (IsSettled()) return;
	ElapsedTime = MaxRollTime;
	if (RollState != ERollState::Settling) SettleTargetQuat = ComputeTargetQuat();
	DieMesh->SetSimulatePhysics(false);
	FinishSettle();
}
