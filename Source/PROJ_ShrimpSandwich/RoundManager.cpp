// Fill out your copyright notice in the Description page of Project Settings.


#include "RoundManager.h"

#include "EnemySpawner.h"
#include "GameManager.h"
#include "MyGameState.h"
#include "TimerWidget.h"
#include "WidgetDictionary.h"


URoundManager::URoundManager()
{
	SetIsReplicatedByDefault(true);
}

void URoundManager::BeginRound(FRoundData InRoundData)
{
	RoundData = InRoundData;

	HandleWinCondition();
	AddModifiers();
}

void URoundManager::RoundWon()
{
	if (const FSurviveTimeLimit* TimeLimit = RoundData.WinCondition.GetPtr<FSurviveTimeLimit>())
	{
		Multicast_RemoveWidget("Timer");
	}
	Cast<AMyGameState>(GetOwner())->RunManager->StartSwitchLayout();

}

void URoundManager::HandleWinCondition()
{
	if (const FSurviveTimeLimit* TimeLimit = RoundData.WinCondition.GetPtr<FSurviveTimeLimit>())
	{
		Multicast_AddTimerWidget(TimeLimit->SecondsToSurvive);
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

void URoundManager::Multicast_RemoveWidget_Implementation(const FString& WidgetName)
{
	(*ActiveWidgets.Find(WidgetName))->RemoveFromParent();
	ActiveWidgets.Remove(WidgetName);
}

void URoundManager::Multicast_AddTimerWidget_Implementation(float SecondsToSurvive)
{
	UTimerWidget* TimerWidget = CreateWidget<UTimerWidget>(GetWorld(), *Cast<UGameManager>(GetWorld()->GetGameInstance())->WidgetDictionaryDataAsset->WidgetDictionary.Find("Timer"));
	if (TimerWidget)
	{
		ActiveWidgets.Add("Timer", TimerWidget);
		TimerWidget->AddToViewport();
		TimerWidget->StartTimer(SecondsToSurvive);
	}
}
