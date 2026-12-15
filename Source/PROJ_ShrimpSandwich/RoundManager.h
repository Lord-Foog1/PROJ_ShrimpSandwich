// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaHUD.h"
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
	
	UFUNCTION(NetMulticast, Reliable)
	void BeginRound(const FRoundData& InRoundData);
	
	UFUNCTION(BlueprintCallable)
	void RoundWon();
	
	UFUNCTION(BlueprintCallable)
	void RoundLost();
	
private:
	void HandleWinCondition();
	
	void AddModifiers();
	
	FRoundData RoundData;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_EndRound(bool WonRound);
	
	UPROPERTY()
	UArenaHUD* ArenaHUD;
	
};
