// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WidgetDictionary.generated.h"

/**
 * 
 */
UCLASS()
class PROJ_SHRIMPSANDWICH_API UWidgetDictionary : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<FString, TSubclassOf<UUserWidget>> WidgetDictionary;
	
};
