// Fill out your copyright notice in the Description page of Project Settings.


#include "RoundManager.h"

#include "EnemySpawner.h"
#include "GameManager.h"
#include "MyGameState.h"
#include "WidgetDictionary.h"


URoundManager::URoundManager()
{
	SetIsReplicatedByDefault(true);
}

void URoundManager::BeginRound_Implementation(const FRoundData& InRoundData)
{
	if (!ArenaHUD)
	{
		ArenaHUD = CreateWidget<UArenaHUD>(GetWorld(), *Cast<UGameManager>(GetWorld()->GetGameInstance())->WidgetDictionaryDataAsset->WidgetDictionary.Find("ArenaHUD"));
	}
	
	ArenaHUD->AddToViewport();
	RoundData = InRoundData;

	HandleWinCondition();
	AddModifiers();
}

void URoundManager::RoundWon()
{
	if (GetOwner()->HasAuthority())
	{
		Multicast_EndRound(true);
		Cast<AMyGameState>(GetOwner())->RunManager->Multicast_RoundCompleted(true);
	}
}

void URoundManager::RoundLost()
{
	if (GetOwner()->HasAuthority())
	{
		Multicast_EndRound(false);
		Cast<AMyGameState>(GetOwner())->RunManager->Multicast_RoundCompleted(false);
	}
}

void URoundManager::RegisterEnemyDeath_Implementation()
{
	EnemyDiedInRound.Broadcast();
}

void URoundManager::HandleWinCondition()
{
	if (const FSurviveTimer* SurviveTimer = RoundData.WinCondition.GetPtr<FSurviveTimer>())
	{
		ArenaHUD->StartSurviveTimer(SurviveTimer->SecondsToSurvive);
	}
	else if (const FKillEnemies* KillEnemies = RoundData.WinCondition.GetPtr<FKillEnemies>())
	{
		ArenaHUD->StartKillEnemies(KillEnemies->Count);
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
				Spawner->StartRound(*EnemySpawnSettings);
			}
		}
		
		if (const FTimeLimit* TimeLimit = Modifier.GetPtr<FTimeLimit>())
		{
			ArenaHUD->StartTimeLimit(TimeLimit->SecondsUntilFail);
		}
	}
}

void URoundManager::Multicast_EndRound_Implementation(bool WonRound)
{
	if (ArenaHUD)
	{
		ArenaHUD->PlayRoundEndAnim(WonRound);
		ArenaHUD->ClearHUD();
	}
}
