// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RunManager.h"
#include "GameFramework/GameStateBase.h"
#include "MyGameState.generated.h"

/**
 * 
 */
UCLASS()
class PROJ_SHRIMPSANDWICH_API AMyGameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	AMyGameState();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Managers")
	URunManager* RunManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Managers")
	URoundManager* RoundManager;
};