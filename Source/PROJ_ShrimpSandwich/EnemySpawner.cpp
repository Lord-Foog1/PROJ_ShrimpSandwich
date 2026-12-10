// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemySpawner.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/Level.h"

//GameInstance finns på alla datorer men bara servern ska spawna fiender
bool UEnemySpawner::IsServer() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client;
}

//Start: spara settings och hitta spawn points
void UEnemySpawner::StartRound(const FEnemySpawnSettings& InSettings, ULevel* InRoundLevel)
{
	if (!IsServer())
	{
		return;
	}
	
	Settings = InSettings;
	RoundLevel = InRoundLevel;
	
	FindSpawnPoints();
	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner = inga spawn points hittades"));
		return;
	}
	
	TotalToSpawn = Settings.EnemyCount;
	
	UE_LOG(LogTemp, Warning, TEXT("EnemySpawner = hittade %d spawn points rundan får %d fiender"), SpawnPoints.Num(), TotalToSpawn);
}

//Hitta alla spawn points
void UEnemySpawner::FindSpawnPoints()
{
	SpawnPoints.Reset();
	
	if (!Settings.SpawnPointClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner = SpawnPointClass saknas"));
		return;
	}
	
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), Settings.SpawnPointClass, Found);
	
	for (AActor* Point : Found)
	{
		if (Point && (!RoundLevel || Point->GetLevel() == RoundLevel))
		{
			SpawnPoints.Add(Point);
		}
	}
}