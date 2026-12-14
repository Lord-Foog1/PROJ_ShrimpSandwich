// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RoundStructs.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EnemySpawner.generated.h"

class ABaseEnemy;
class ULevel;
class AActor;
class UActorComponent;

//Modifiers en enemy kan få
UENUM(BlueprintType)
enum class EEnemyModifier : uint8
{
	Crystal,
	Big
};

//En fiende och hur stor weight den har 
USTRUCT(BlueprintType)
struct FEnemyWeight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	TSubclassOf<ABaseEnemy> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (ClampMin = "0.0"))
	float Weight = 1.f;
};

//Settings för en modifier: komponent, chans och vilka enemies som får den
USTRUCT(BlueprintType)
struct FEnemyModifierSettings
{
	GENERATED_BODY()

	//Komponenten som läggs på enemyn (BPC_CrystalShield, BPC_BigSlime)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	TSubclassOf<UActorComponent> ComponentClass;

	//Andel av fienderna som får den (0.25 av 8 = exakt 2)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 0.f;

	//Bara den här klassen (och barn) kan få den, tom = alla
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	TSubclassOf<ABaseEnemy> AllowedClass;
};

USTRUCT()
struct FEnemySpawnInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TSubclassOf<ABaseEnemy> EnemyClass;

	//Hur många av typen som är kvar att spawna
	int32 RemainingCount = 0;
	
	//Hur många spawns sedan typen valdes senast
	int32 CountSinceLastSpawn = 0;

	void DecrementCount()
	{
		RemainingCount--;
		CountSinceLastSpawn = 0;
	}

	void IncreaseCounter()
	{
		CountSinceLastSpawn++;
	}
};


struct FModifierCounter
{
	//Hur många som ska få modifiern
	int32 Remaining = 0;
	
	//Hur många kvar att spawna som kan få den
	int32 EligibleLeft = 0;
};

USTRUCT(BlueprintType)
struct FEnemySpawnSettings : FRoundModifierBase
{
	GENERATED_BODY()

	//Fiender i rundan och deras weight
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemies")
	TArray<FEnemyWeight> EnemyWeights;

	//Hur många fiender rundan har
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemies", meta = (ClampMin = "0"))
	int32 EnemyCount = 8;

	//Max antal levande samtidigt
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemies", meta = (ClampMin = "1"))
	int32 MaxAlive = 4;

	//Tid mellan två spawns slumpas mellan Min och Max 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0"))
	float MinSpawnInterval = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0"))
	float MaxSpawnInterval = 4.f;

	//Modifier -> komponent, chans och vem som får den
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	TMap<EEnemyModifier, FEnemyModifierSettings> Modifiers;

	//Spawn points som spawnern letar efter i leveln (BP_EnemySpawnPoint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Classes")
	TSubclassOf<AActor> SpawnPointClass;
};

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