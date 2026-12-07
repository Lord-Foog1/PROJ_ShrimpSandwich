// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "Engine/LevelStreamingDynamic.h"

void URunManager::LoadLayout(TSoftObjectPtr<UWorld> NewLayoutToLoad)
{
	CurrentStreamingLevel->OnLevelShown.RemoveAll(this);
	
	bool Success;
	
	CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		NewLayoutToLoad,
		LevelActorsRoot->GetActorLocation(),
		LevelActorsRoot->GetActorRotation(),
		Success
	);
	
	CurrentStreamingLevel->OnLevelShown.AddDynamic(this, &URunManager::AttachToRoot);
}

void URunManager::AttachToRoot()
{
	ULevel* LoadedLevel = CurrentStreamingLevel->GetLoadedLevel();
	
	if (LoadedLevel)
	{
		for (AActor* Actor : LoadedLevel->Actors)
		{
			if (LevelActorsRoot)
			{
				FAttachmentTransformRules AttachmentRules(
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					false);
				
				Actor->AttachToActor(LevelActorsRoot, AttachmentRules);
			}
		}
		
		StartMove(true);
	}
}

void URunManager::StartMove(bool InShouldRise)
{
	ShouldRise = InShouldRise;
	
	FVector LowerLocation = LevelActorsRoot->GetActorLocation();
	LowerLocation.Y = LowerLocation.Y - SinkDistance;
	
	GetWorld()->GetTimerManager().SetTimer(
		MoveLayoutTimerHandle,
		this,
		&URunManager::MoveLayout,
		0.01f,
		true);
}

void URunManager::MoveLayout()
{
	if (ShouldRise)
	{
		// lerp
	}
	else
	{
		// lerp
	}
}

void URunManager::DeloadOldLayout()
{
	
}

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	LevelActorsRoot = Root;
}