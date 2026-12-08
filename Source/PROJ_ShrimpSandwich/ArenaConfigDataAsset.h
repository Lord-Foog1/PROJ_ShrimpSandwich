// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ArenaConfigDataAsset.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class PROJ_SHRIMPSANDWICH_API UArenaConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere)
	float LayoutMovingDistance = 20000.f;
	
	UPROPERTY(EditAnywhere)
	float MovementSpeed = 1.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<TSoftObjectPtr<UWorld>, int> AllLayoutsWeighted;
};
