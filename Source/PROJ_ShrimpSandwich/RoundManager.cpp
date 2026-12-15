// Fill out your copyright notice in the Description page of Project Settings.


#include "RoundManager.h"

#include "EnemySpawner.h"


void URoundManager::BeginRound(FRoundData InRoundData)
{
	RoundData = InRoundData;

	HandleWinCondition();
	AddModifiers();
}

void URoundManager::HandleWinCondition()
{
	if (const FSurviveTimeLimit* TimeLimit = RoundData.WinCondition.GetPtr<FSurviveTimeLimit>())
	{
		OnTimerBegin.Broadcast(TimeLimit->SecondsToSurvive);
	}
}

void URoundManager::AddModifiers()
{
	for (const FInstancedStruct& Modifier : RoundData.RoundModifiers)
	{
		if (const FEnemySpawnSettings* EnemySpawnSettings = Modifier.GetPtr<FEnemySpawnSettings>())
		{
			if (UEnemySpawner* Spawner = GetWorld()->GetGameInstance()->GetSubsystem<UEnemySpawner>())
			{
				Spawner->StartRound(*EnemySpawnSettings, GetWorld()->GetCurrentLevel());
			}
		}
	}
}
