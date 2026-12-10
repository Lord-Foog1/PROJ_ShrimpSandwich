// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EnemySpawner.generated.h"

class ULevel;
class AActor;

//Inställningar för en runda. Senare ligger den här i AC
USTRUCT(BlueprintType)
struct FEnemySpawnSettings
{
	GENERATED_BODY()

	//Hur många fiender rundan har
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemies", meta = (ClampMin = "0"))
	int32 EnemyCount = 8;

	//Spawn points som spawnern letar efter i leveln (BP_EnemySpawnPoint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Classes")
	TSubclassOf<AActor> SpawnPointClass;
};

UCLASS()
class PROJ_SHRIMPSANDWICH_API UEnemySpawner : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	//Startar en runda. RoundLevel = rundans level (None = alla spawn points bra för test for now ig)
	UFUNCTION(BlueprintCallable, Category = "Enemy Spawn")
	void StartRound(const FEnemySpawnSettings& InSettings, ULevel* InRoundLevel);

private:
	void FindSpawnPoints();
	bool IsServer() const;

	UPROPERTY()
	FEnemySpawnSettings Settings;

	UPROPERTY()
	ULevel* RoundLevel = nullptr;

	UPROPERTY()
	TArray<AActor*> SpawnPoints;

	int32 TotalToSpawn = 0;
};