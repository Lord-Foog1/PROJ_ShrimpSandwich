// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EnemySpawner.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "ArenaRoundConfigDataAsset.generated.h"

/**
 * 
 */



UCLASS()
class PROJ_SHRIMPSANDWICH_API UArenaRoundConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
	//UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="Default", EditFixedSize, meta=(UIMin = "0.0", UIMax = "100.0"), meta=(ReadOnlyKeys), meta=(ShowOnlyInnerProperties))
	UPROPERTY(BlueprintReadOnly, meta = (BaseStruct = ))
	TArray<FInstancedStruct> RoundModifiers{FEnemySpawnSettings};
};
