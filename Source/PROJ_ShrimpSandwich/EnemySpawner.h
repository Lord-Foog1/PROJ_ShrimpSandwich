// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaRoundConfigDataAsset.h"
#include "RoundStructs.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EnemySpawner.generated.h"

class ABaseEnemy;
class ULevel;
class AActor;
class UActorComponent;



//Alla fiender i rundan är spawnade och döda
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemiesCleared);

UCLASS()
class PROJ_SHRIMPSANDWICH_API UEnemySpawner : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void StartRound(const FEnemySpawnSettings& InSettings, ULevel* InRoundLevel);
	
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void StopRound();

	//+1 levande och lyssna på dead. Används av spawnern och av Big slimes små
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void RegisterEnemy(ABaseEnemy* Enemy);

	UPROPERTY(BlueprintAssignable, Category = "Enemy Spawn")
	FOnEnemiesCleared OnEnemiesCleared;

	UFUNCTION(BlueprintPure, Category = "Enemy Spawn")
	int32 GetAliveCount() const { return AliveCount; }

	UFUNCTION(BlueprintPure, Category = "Enemy Spawn")
	bool IsRoundActive() const { return bRoundActive; }

private:
	
	void ConvertWeightsToCounts();
	void EnsureCountsMatchTotal();
	void SetupModifiers();
	TSubclassOf<ABaseEnemy> ConstructEnemy(TArray<EEnemyModifier>& OutModifiers);
	TSubclassOf<ABaseEnemy> PickEnemyClass();
	bool RollForModifier(int32& Remaining, int32 EnemiesLeft);
	bool IsAllowed(const FEnemyModifierSettings& Modifier, TSubclassOf<ABaseEnemy> EnemyClass) const;

	//Spawning
	void FindSpawnPoints();
	void ScheduleNextSpawn();
	void SpawnTick();
	ABaseEnemy* SpawnEnemy(TSubclassOf<ABaseEnemy> EnemyClass, const TArray<EEnemyModifier>& InModifiers);
	void CheckAllCleared();
	bool IsServer() const;

	UFUNCTION()
	void HandleEnemyDied(ABaseEnemy* DeadEnemy);

	UPROPERTY()
	FEnemySpawnSettings Settings;

	UPROPERTY()
	ULevel* RoundLevel = nullptr;

	UPROPERTY()
	TArray<AActor*> SpawnPoints;

	UPROPERTY()
	TArray<FEnemySpawnInfo> SpawnInfos;

	TMap<EEnemyModifier, FModifierCounter> ModifierCounters;

	FTimerHandle SpawnTimer;

	int32 TotalToSpawn = 0;
	int32 SpawnedCount = 0;
	int32 AliveCount = 0;

	bool bRoundActive = false;
	bool bCleared = false;
};