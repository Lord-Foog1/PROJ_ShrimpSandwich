// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "ArenaRoundConfigDataAsset.generated.h"

/**
 * 
 */


class ABaseEnemy;

UENUM(BlueprintType)
enum class EEnemySpawnMode : uint8
{
	FixedCount,	//exakt antal / klart när alla är döda
	Infinite	//spawnar tills RM säger stopp
};

//en enemy: weight + vilka modifiers den kan få
USTRUCT(BlueprintType)
struct FEnemySpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	//komponent => chans 0-1 (0.25 av 4 slimes = exakt 1 i FixedCount)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	TMap<TSubclassOf<UActorComponent>, float> Modifiers;
};

struct FModifierCounter
{
	int32 Remaining = 0;
	
	int32 EligibleLeft = 0;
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

	//modifiers för just den här typen
	TMap<TSubclassOf<UActorComponent>, FModifierCounter> ModifierCounters;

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

USTRUCT(BlueprintType)
struct FRoundModifierBase
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct FEnemySpawnSettings : public FRoundModifierBase
{
	GENERATED_BODY()

	//FixedCount = exakt antal / Infinite = tills RM stoppar
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EEnemySpawnMode SpawnMode = EEnemySpawnMode::FixedCount;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0", EditCondition = "SpawnMode == EEnemySpawnMode::FixedCount", EditConditionHides))
	int32 TotalEnemyCount = 8;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "1"))
	int32 MaxAlive = 4;

	//Tid mellan två spawns slumpas mellan Min och Max 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0.0"))
	float MinSpawnInterval = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0.0"))
	float MaxSpawnInterval = 4.f;

	//Spawn points som spawnern letar efter i leveln (BP_EnemySpawnPoint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AActor> SpawnPointClass;

	//Fiender i rundan och deras weight
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemies")
	TMap<TSubclassOf<ABaseEnemy>, FEnemySpawnEntry> Enemies;
};
USTRUCT(BlueprintType)
struct FTimeLimit : public FRoundModifierBase
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float SecondsUntilFail = 60.f;
};

USTRUCT(BlueprintType)
struct FWinConditionBase
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct FSurviveTimer : public FWinConditionBase
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float SecondsToSurvive = 60.f;
};

USTRUCT(BlueprintType)
struct FKillEnemies : public FWinConditionBase
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int Count;
};


USTRUCT(BlueprintType)
struct FRoundData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(UIMin = "0.0"))
	int RoundWeight = 1.f;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, meta = (BaseStruct = "/Script/PROJ_ShrimpSandwich.WinConditionBase"), meta=(ExcludeBaseStruct))
	FInstancedStruct WinCondition;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, meta = (BaseStruct = "/Script/PROJ_ShrimpSandwich.RoundModifierBase"), meta=(ExcludeBaseStruct))
	TArray<FInstancedStruct> RoundModifiers;
};
UCLASS()
class PROJ_SHRIMPSANDWICH_API UArenaRoundConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	FString Tag; // ändra till enum
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, meta=(ShowOnlyInnerProperties))
	FRoundData RoundData;
};