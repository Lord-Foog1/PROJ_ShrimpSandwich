// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ArenaHUD.generated.h"

/**
 * 
 */
UCLASS()
class PROJ_SHRIMPSANDWICH_API UArenaHUD : public UUserWidget
{
	GENERATED_BODY()
public:
	
	UFUNCTION(BlueprintImplementableEvent)
	void ClearHUD();
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartSurviveTimer(float Seconds);
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartKillEnemies(int Count);
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartTimeLimit(float Seconds);
	
	UFUNCTION(BlueprintImplementableEvent)
	void PlayRoundEndAnim(bool WonRound);
	
};
