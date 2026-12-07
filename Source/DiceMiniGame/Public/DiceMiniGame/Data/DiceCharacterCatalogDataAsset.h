// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DiceMiniGame/Types/DiceCharacterDefinition.h"
#include "DiceCharacterCatalogDataAsset.generated.h"

/** 角色目录（数据驱动）：开局界面从这里列出可选角色。 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 角色目录"))
class DICEMINIGAME_API UDiceCharacterCatalogDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UDiceCharacterCatalogDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Catalog")
	TArray<FDiceCharacterDefinition> Characters;

	UFUNCTION(BlueprintPure, Category = "Catalog")
	int32 Num() const { return Characters.Num(); }

	UFUNCTION(BlueprintPure, Category = "Catalog")
	const FDiceCharacterDefinition& Get(int32 Index) const;

	/** 索引夹紧到有效范围。 */
	UFUNCTION(BlueprintPure, Category = "Catalog")
	int32 ClampIndex(int32 Index) const { return Characters.Num() > 0 ? FMath::Clamp(Index, 0, Characters.Num() - 1) : 0; }

	static const TCHAR* GetDefaultAssetPath()
	{
		return TEXT("/Game/Data/DA_DiceCharacters.DA_DiceCharacters");
	}
};
