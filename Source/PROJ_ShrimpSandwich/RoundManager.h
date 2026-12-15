// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaRoundConfigDataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RoundManager.generated.h"


DECLARE_MULTICAST_DELEGATE_OneParam(FOnTimerBegin, float SecondsToSurvive)
/**
 * 
 */
UCLASS()
class PROJ_SHRIMPSANDWICH_API URoundManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	
	void BeginRound(FRoundData RoundData);
	
	void HandleWinCondition();
	
	void AddModifiers();
	
	FRoundData RoundData;
	
	FOnTimerBegin OnTimerBegin;
};
