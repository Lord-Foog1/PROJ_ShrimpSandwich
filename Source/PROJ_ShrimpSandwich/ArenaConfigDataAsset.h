// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaRoundConfigDataAsset.h"
#include "Engine/DataAsset.h"
#include "ArenaConfigDataAsset.generated.h"

class UArenaRoundConfigDataAsset;
struct FInstancedStruct;
/**
 * 
 */
USTRUCT(BlueprintType)
struct FLayoutData
{
	GENERATED_BODY()
	
	//Cappa värdet till >=0 ?
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(UIMin = "0.0"))
	int LayoutWeight = 1.f;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FRoundData> LocalRounds;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<UArenaRoundConfigDataAsset*> PreExistingRounds;
};

UCLASS(BlueprintType)
class PROJ_SHRIMPSANDWICH_API UArenaConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere)
	float LayoutMovingDistance = 20000.f;
	
	UPROPERTY(EditAnywhere)
	float MovementSpeed = 1.f;
	
	UPROPERTY(EditAnywhere)
	int MaxRoundsPerLayout = 3;
	
	UPROPERTY(EditAnywhere)
	float PauseBetweenRounds = 3.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<TSoftObjectPtr<UWorld>, FLayoutData> AllLayouts;
};
