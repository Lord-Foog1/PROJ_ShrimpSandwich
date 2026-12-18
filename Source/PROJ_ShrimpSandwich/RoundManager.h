// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaHUD.h"
#include "ArenaRoundConfigDataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RoundManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyDiedInRound);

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
	
	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void Multicast_EndRound(bool WonRound);
	
	UFUNCTION(NetMulticast, Reliable)
	void RegisterEnemyDeath();
	
	UPROPERTY(BlueprintAssignable)
	FEnemyDiedInRound EnemyDiedInRound;
	
private:
	void HandleWinCondition();
	
	void AddModifiers();
	
	FRoundData RoundData;
	
	UPROPERTY()
	UArenaHUD* ArenaHUD;
};