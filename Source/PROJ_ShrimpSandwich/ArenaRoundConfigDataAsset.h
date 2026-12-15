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
struct FRoundModifierBase
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct FEnemySpawnSettings : public FRoundModifierBase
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
