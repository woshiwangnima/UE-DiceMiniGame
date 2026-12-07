// Copyright Epic Games, Inc. All Rights Reserved.

#include "Presentation/DiceMeshBuilder.h"

#include "Algo/Reverse.h"

namespace DiceMesh
{
	namespace Private
	{
		/** 按「面中心方向」修正顶点索引缠绕顺序，保证法线朝外。 */
		static void OrientOutward(FPolyhedron& Polyhedron, FFace& Face)
		{
			if (Face.Indices.Num() < 3)
			{
				return;
			}

			const FVector A = Polyhedron.Vertices[Face.Indices[0]];
			const FVector B = Polyhedron.Vertices[Face.Indices[1]];
			const FVector C = Polyhedron.Vertices[Face.Indices[2]];

			FVector Center = FVector::ZeroVector;
			for (const int32 Index : Face.Indices)
			{
				Center += Polyhedron.Vertices[Index];
			}
			Center /= static_cast<float>(Face.Indices.Num());

			FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
			if (FVector::DotProduct(Normal, Center) < 0.f)
			{
				// 反过来
				Algo::Reverse(Face.Indices);
				Normal = -Normal;
			}

			Face.Center = Center;
			Face.Normal = Normal;
		}

		static FPolyhedron MakeHexahedron()
		{
			FPolyhedron Poly;
			Poly.Vertices = {
				FVector(-1.f, -1.f, -1.f), FVector(1.f, -1.f, -1.f),
				FVector(1.f, 1.f, -1.f), FVector(-1.f, 1.f, -1.f),
				FVector(-1.f, -1.f, 1.f), FVector(1.f, -1.f, 1.f),
				FVector(1.f, 1.f, 1.f), FVector(-1.f, 1.f, 1.f)
			};
			for (FVector& Vertex : Poly.Vertices)
			{
				Vertex = Vertex.GetSafeNormal();
			}

			const int32 Faces[6][4] = {
				{0, 1, 2, 3},	// -Z
				{4, 5, 6, 7},	// +Z
				{0, 1, 5, 4},	// -Y
				{1, 2, 6, 5},	// +X
				{2, 3, 7, 6},	// +Y
				{3, 0, 4, 7}	// -X
			};
			for (const auto& Quad : Faces)
			{
				FFace Face;
				Face.Indices = { Quad[0], Quad[1], Quad[2], Quad[3] };
				Poly.Faces.Add(Face);
			}
			return Poly;
		}

		static FPolyhedron MakeOctahedron()
		{
			FPolyhedron Poly;
			Poly.Vertices = {
				FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f),
				FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f),
				FVector(0.f, 0.f, 1.f), FVector(0.f, 0.f, -1.f)
			};

			const int32 Faces[8][3] = {
				{4, 0, 2}, {4, 2, 1}, {4, 1, 3}, {4, 3, 0},
				{5, 2, 0}, {5, 1, 2}, {5, 3, 1}, {5, 0, 3}
			};
			for (const auto& Tri : Faces)
			{
				FFace Face;
				Face.Indices = { Tri[0], Tri[1], Tri[2] };
				Poly.Faces.Add(Face);
			}
			return Poly;
		}

		/**
		 * 正十二面体（d12）：20 个顶点、12 个正五边形面。
		 * 面心方向 = 二十面体的 12 个顶点方向；每个面取「在该方向上投影最大的 5 个顶点」再按角度排序。
		 * 这样不用手写 12 组面索引，也不容易写错。
		 */
		static FPolyhedron MakeDodecahedron()
		{
			FPolyhedron Poly;

			const float Phi = (1.f + FMath::Sqrt(5.f)) * 0.5f;
			const float InvPhi = 1.f / Phi;

			// 8 个 (±1, ±1, ±1)
			for (int32 X = -1; X <= 1; X += 2)
			{
				for (int32 Y = -1; Y <= 1; Y += 2)
				{
					for (int32 Z = -1; Z <= 1; Z += 2)
					{
						Poly.Vertices.Add(FVector(X, Y, Z));
					}
				}
			}
			// 12 个循环置换：(0, ±1/φ, ±φ) / (±1/φ, ±φ, 0) / (±φ, 0, ±1/φ)
			for (int32 SignA = -1; SignA <= 1; SignA += 2)
			{
				for (int32 SignB = -1; SignB <= 1; SignB += 2)
				{
					Poly.Vertices.Add(FVector(0.f, SignA * InvPhi, SignB * Phi));
					Poly.Vertices.Add(FVector(SignA * InvPhi, SignB * Phi, 0.f));
					Poly.Vertices.Add(FVector(SignB * Phi, 0.f, SignA * InvPhi));
				}
			}

			// 与上述顶点排列对偶的面心方向；每个方向恰有五个共面的支撑点。
			TArray<FVector> FaceDirections;
			for (int32 SignA = -1; SignA <= 1; SignA += 2)
			{
				for (int32 SignB = -1; SignB <= 1; SignB += 2)
				{
					FaceDirections.Add(FVector(0.f, SignA * Phi, SignB));
					FaceDirections.Add(FVector(SignA * Phi, SignB, 0.f));
					FaceDirections.Add(FVector(SignB, 0.f, SignA * Phi));
				}
			}

			for (const FVector& Direction : FaceDirections)
			{
				const FVector Axis = Direction.GetSafeNormal();

				// 取投影最大的 5 个顶点
				TArray<int32> FaceVertices;
				FaceVertices.Reserve(5);
				TArray<bool> Used;
				Used.Init(false, Poly.Vertices.Num());
				for (int32 Slot = 0; Slot < 5; ++Slot)
				{
					int32 BestIndex = INDEX_NONE;
					float BestDot = -FLT_MAX;
					for (int32 Index = 0; Index < Poly.Vertices.Num(); ++Index)
					{
						if (Used[Index])
						{
							continue;
						}
						const float Dot = FVector::DotProduct(Poly.Vertices[Index].GetSafeNormal(), Axis);
						if (Dot > BestDot)
						{
							BestDot = Dot;
							BestIndex = Index;
						}
					}
					if (BestIndex == INDEX_NONE)
					{
						break;
					}
					Used[BestIndex] = true;
					FaceVertices.Add(BestIndex);
				}

				if (FaceVertices.Num() != 5)
				{
					continue;
				}

				// 按绕面心的角度排序，形成五边形回路
				FVector TangentX = FVector::CrossProduct(Axis, FVector::UpVector);
				if (TangentX.SizeSquared() < KINDA_SMALL_NUMBER)
				{
					TangentX = FVector::CrossProduct(Axis, FVector::RightVector);
				}
				TangentX.Normalize();
				const FVector TangentY = FVector::CrossProduct(Axis, TangentX);

				FaceVertices.Sort([&](const int32 A, const int32 B)
				{
					const FVector VA = Poly.Vertices[A] - Axis * FVector::DotProduct(Poly.Vertices[A], Axis);
					const FVector VB = Poly.Vertices[B] - Axis * FVector::DotProduct(Poly.Vertices[B], Axis);
					const float AngleA = FMath::Atan2(FVector::DotProduct(VA, TangentY), FVector::DotProduct(VA, TangentX));
					const float AngleB = FMath::Atan2(FVector::DotProduct(VB, TangentY), FVector::DotProduct(VB, TangentX));
					return AngleA < AngleB;
				});

				FFace Face;
				Face.Indices = FaceVertices;
				Poly.Faces.Add(Face);
			}

			// 归一化到单位球
			float MaxLen = 0.f;
			for (const FVector& Vertex : Poly.Vertices)
			{
				MaxLen = FMath::Max(MaxLen, static_cast<float>(Vertex.Size()));
			}
			if (MaxLen > KINDA_SMALL_NUMBER)
			{
				for (FVector& Vertex : Poly.Vertices)
				{
					Vertex /= MaxLen;
				}
			}
			return Poly;
		}

		/**
		 * 正二十面体（d20）：12 个顶点、20 个三角面。
		 * 顶点取 (0, ±1, ±φ) 及其循环置换；面 = 三个两两为最短边的顶点，
		 * 自动识别 20 个三角面，不手写面索引。
		 */
		static FPolyhedron MakeIcosahedron()
		{
			FPolyhedron Poly;

			const float Phi = (1.f + FMath::Sqrt(5.f)) * 0.5f;
			for (int32 SignA = -1; SignA <= 1; SignA += 2)
			{
				for (int32 SignB = -1; SignB <= 1; SignB += 2)
				{
					Poly.Vertices.Add(FVector(0.f, SignA, SignB * Phi));
					Poly.Vertices.Add(FVector(SignA, SignB * Phi, 0.f));
					Poly.Vertices.Add(FVector(SignB * Phi, 0.f, SignA));
				}
			}

			float MinEdge = FLT_MAX;
			for (int32 A = 0; A < Poly.Vertices.Num(); ++A)
			{
				for (int32 B = A + 1; B < Poly.Vertices.Num(); ++B)
				{
					MinEdge = FMath::Min(MinEdge, static_cast<float>(FVector::Dist(Poly.Vertices[A], Poly.Vertices[B])));
				}
			}
			const float EdgeTolerance = MinEdge * 1.05f;

			auto IsEdge = [&](const int32 A, const int32 B)
			{
				return FVector::Dist(Poly.Vertices[A], Poly.Vertices[B]) <= EdgeTolerance;
			};

			for (int32 A = 0; A < Poly.Vertices.Num(); ++A)
			{
				for (int32 B = A + 1; B < Poly.Vertices.Num(); ++B)
				{
					if (!IsEdge(A, B))
					{
						continue;
					}
					for (int32 C = B + 1; C < Poly.Vertices.Num(); ++C)
					{
						if (IsEdge(A, C) && IsEdge(B, C))
						{
							FFace Face;
							Face.Indices = { A, B, C };
							Poly.Faces.Add(Face);
						}
					}
				}
			}

			float MaxLen = 0.f;
			for (const FVector& Vertex : Poly.Vertices)
			{
				MaxLen = FMath::Max(MaxLen, static_cast<float>(Vertex.Size()));
			}
			if (MaxLen > KINDA_SMALL_NUMBER)
			{
				for (FVector& Vertex : Poly.Vertices)
				{
					Vertex /= MaxLen;
				}
			}
			return Poly;
		}

		/** 五角双锥（d10）：上下两个五边形 + 两个顶点，10 个风筝面。 */
		static FPolyhedron MakePentagonalTrapezohedron()
		{
			FPolyhedron Poly;

			constexpr int32 Sides = 5;
			// 上下顶点拉高、赤道收窄：从正上方看是十边形轮廓，而不是一个圆球
			constexpr float RingRadius = 0.88f;
			constexpr float ApexZ = 1.35f;
			// 共面条件：(ApexZ - UpperZ) / cos(π/5) = ApexZ + UpperZ。
			const float HalfStepCos = FMath::Cos(PI / Sides);
			const float UpperZ = ApexZ * (1.f - HalfStepCos) / (1.f + HalfStepCos);
			const float LowerZ = -UpperZ;

			// 0 = 上顶点，1 = 下顶点
			Poly.Vertices.Add(FVector(0.f, 0.f, ApexZ));
			Poly.Vertices.Add(FVector(0.f, 0.f, -ApexZ));

			// 上环 2..6，下环 7..11（下环错开 36°）
			for (int32 Index = 0; Index < Sides; ++Index)
			{
				const float Angle = 2.f * PI * static_cast<float>(Index) / static_cast<float>(Sides);
				Poly.Vertices.Add(FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, UpperZ));
			}
			for (int32 Index = 0; Index < Sides; ++Index)
			{
				const float Angle = 2.f * PI * (static_cast<float>(Index) + 0.5f) / static_cast<float>(Sides);
				Poly.Vertices.Add(FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, LowerZ));
			}

			const int32 TopApex = 0;
			const int32 BottomApex = 1;
			const int32 UpperBase = 2;
			const int32 LowerBase = 7;

			for (int32 Index = 0; Index < Sides; ++Index)
			{
				const int32 UpperCur = UpperBase + Index;
				const int32 UpperNext = UpperBase + (Index + 1) % Sides;
				const int32 LowerCur = LowerBase + Index;
				const int32 LowerNext = LowerBase + (Index + 1) % Sides;

				FFace TopKite;
				TopKite.Indices = { TopApex, UpperCur, LowerCur, UpperNext };
				Poly.Faces.Add(TopKite);

				FFace BottomKite;
				BottomKite.Indices = { BottomApex, LowerCur, UpperNext, LowerNext };
				Poly.Faces.Add(BottomKite);
			}

			// 归一化到单位球，避免个别顶点超过 1
			float MaxLen = 0.f;
			for (const FVector& Vertex : Poly.Vertices)
			{
				MaxLen = FMath::Max(MaxLen, static_cast<float>(Vertex.Size()));
			}
			if (MaxLen > KINDA_SMALL_NUMBER)
			{
				for (FVector& Vertex : Poly.Vertices)
				{
					Vertex /= MaxLen;
				}
			}
			return Poly;
		}
	}

	int32 GetFaceCount(const EDiceType Type)
	{
		switch (Type)
		{
		case EDiceType::D6:		return 6;
		case EDiceType::D8:		return 8;
		case EDiceType::D10:	return 10;
		case EDiceType::D12:	return 12;
		case EDiceType::D20:	return 20;
		default:				return 6;
		}
	}

	FPolyhedron BuildPolyhedron(const EDiceType Type)
	{
		FPolyhedron Poly;
		switch (Type)
		{
		case EDiceType::D6:		Poly = Private::MakeHexahedron(); break;
		case EDiceType::D8:		Poly = Private::MakeOctahedron(); break;
		case EDiceType::D10:	Poly = Private::MakePentagonalTrapezohedron(); break;
		case EDiceType::D12:	Poly = Private::MakeDodecahedron(); break;
		case EDiceType::D20:	Poly = Private::MakeIcosahedron(); break;
		default:				Poly = Private::MakeHexahedron(); break;
		}

		for (FFace& Face : Poly.Faces)
		{
			Private::OrientOutward(Poly, Face);
		}
		return Poly;
	}

	const FPolyhedron& SharedPolyhedron(EDiceType Type)
	{
		static const TMap<EDiceType,FPolyhedron> Shapes = [] {
			TMap<EDiceType,FPolyhedron> Result;
			for (auto T : DiceType::GetCanonicalTypes()) Result.Add(T, BuildPolyhedron(T));
			return Result;
		}();
		const auto* Found = Shapes.Find(Type);
		return Found ? *Found : Shapes.FindChecked(EDiceType::D6);
	}

	void BuildRenderData(
		const FPolyhedron& Polyhedron,
		const float Radius,
		TArray<FVector>& OutVertices,
		TArray<int32>& OutTriangles,
		TArray<FVector>& OutNormals,
		TArray<FVector2D>& OutUVs)
	{
		OutVertices.Reset();
		OutTriangles.Reset();
		OutNormals.Reset();
		OutUVs.Reset();

		for (const FFace& Face : Polyhedron.Faces)
		{
			if (Face.Indices.Num() < 3)
			{
				continue;
			}

			const int32 BaseIndex = OutVertices.Num();
			const FVector Normal = Face.Normal;
			const FVector Tangent = (Polyhedron.Vertices[Face.Indices[1]] - Polyhedron.Vertices[Face.Indices[0]]).GetSafeNormal();
			const FVector Bitangent = FVector::CrossProduct(Normal, Tangent).GetSafeNormal();

			for (const int32 VertexIndex : Face.Indices)
			{
				const FVector Local = Polyhedron.Vertices[VertexIndex] * Radius;
				OutVertices.Add(Local);
				OutNormals.Add(Normal);

				// 平面投影 UV（够用于纯色 / 骰面贴图）
				const FVector Relative = Local - Face.Center * Radius;
				OutUVs.Add(FVector2D(
					FVector::DotProduct(Relative, Tangent) / (Radius * 2.f) + 0.5f,
					FVector::DotProduct(Relative, Bitangent) / (Radius * 2.f) + 0.5f));
			}

			// 扇形三角化。UE 的正面是「顺时针」绕序（左手系），
			// 所以这里按 (0, i+1, i) 出三角形，否则面会被背面剔除，骰子看起来是黑的。
			for (int32 Index = 1; Index + 1 < Face.Indices.Num(); ++Index)
			{
				OutTriangles.Add(BaseIndex);
				OutTriangles.Add(BaseIndex + Index + 1);
				OutTriangles.Add(BaseIndex + Index);
			}
		}
	}

	FVector GetFaceNormal(const EDiceType Type, const int32 FaceIndex)
	{
		const FPolyhedron& Polyhedron = SharedPolyhedron(Type);
		if (!Polyhedron.Faces.IsValidIndex(FaceIndex))
		{
			return FVector::UpVector;
		}
		return Polyhedron.Faces[FaceIndex].Normal;
	}
}
