// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaRoundConfigDataAsset.h"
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
	void StartRound(const FEnemySpawnSettings& InSettings);
	
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void StopRound();
	
	//RM kallar denna: sluta spawna + döda alla som lever
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void EndRound(int RoundNumber, bool WonRound);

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
	TSubclassOf<ABaseEnemy> PickEnemyClass();
	bool RollForModifier(int32& Remaining, int32 EnemiesLeft);
	TSubclassOf<ABaseEnemy> PickEnemyClassInfinite() const;
	TSubclassOf<ABaseEnemy> ConstructEnemy(TArray<TSubclassOf<UActorComponent>>& OutModifiers);

	//Spawning
	void FindSpawnPoints();
	void ScheduleNextSpawn();
	void SpawnTick();
	
	ABaseEnemy* SpawnEnemy(TSubclassOf<ABaseEnemy> EnemyClass, const TArray<TSubclassOf<UActorComponent>>& InModifiers);
	
	void CheckAllCleared();
	void KillAllEnemies();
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
	
	UPROPERTY()
	TArray<TWeakObjectPtr<ABaseEnemy>> AliveEnemies;

	FTimerHandle SpawnTimer;

	int32 TotalToSpawn = 0;
	int32 SpawnedCount = 0;
	int32 AliveCount = 0;

	bool bRoundActive = false;
	bool bCleared = false;
	bool bRoundEnded = false;
};