// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaRoundConfigDataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RoundManager.generated.h"


/**
 *  
 */
UCLASS()
class PROJ_SHRIMPSANDWICH_API URoundManager : public UActorComponent
{
	GENERATED_BODY()
	
public:
	URoundManager();
	
	//Only happens for host
	void BeginRound(FRoundData RoundData);
	
	UFUNCTION(BlueprintCallable)
	void RoundWon();
	
private:
	void HandleWinCondition();
	
	void AddModifiers();
	
	FRoundData RoundData;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_AddTimerWidget(float SecondsToSurvive);
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_RemoveWidget(const FString& WidgetName);
	
	UPROPERTY()
	TMap<FString, UUserWidget*> ActiveWidgets;
	
};
