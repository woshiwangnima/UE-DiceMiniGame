// Copyright Epic Games, Inc. All Rights Reserved.
// 模块内部：按骰型生成多面体几何（单位半径，居中，凸体）。

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceType.h"

namespace DiceMesh
{
	/** 单个面：3 或 4 个顶点索引（凸多边形，扇形三角化）。 */
	struct FFace
	{
		TArray<int32> Indices;

		/** 面中心 + 朝外法线（构建时已保证朝向外部）。 */
		FVector Center = FVector::ZeroVector;
		FVector Normal = FVector::UpVector;
	};

	/** 多面体数据（半径 = 1，包围盒中心在原点）。 */
	struct FPolyhedron
	{
		TArray<FVector> Vertices;
		TArray<FFace> Faces;

		int32 GetFaceCount() const { return Faces.Num(); }
	};

	/** 该骰型应有的面数：D6=6、D8=8、D10=10、D12=12、D20=20。 */
	int32 GetFaceCount(EDiceType Type);

	/** 生成该骰型的多面体（单位半径）。 */
	FPolyhedron BuildPolyhedron(EDiceType Type);
	const FPolyhedron& SharedPolyhedron(EDiceType Type);

	/** 展开成渲染用的平铺三角形（每个面独立顶点 → 平面着色 + 每面正确法线）。 */
	void BuildRenderData(
		const FPolyhedron& Polyhedron,
		float Radius,
		TArray<FVector>& OutVertices,
		TArray<int32>& OutTriangles,
		TArray<FVector>& OutNormals,
		TArray<FVector2D>& OutUVs);

	/** 第 FaceIndex 面（0 基）的朝外法线；越界返回朝上。 */
	FVector GetFaceNormal(EDiceType Type, int32 FaceIndex);
}
