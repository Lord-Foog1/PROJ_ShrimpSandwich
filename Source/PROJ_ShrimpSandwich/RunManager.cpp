// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "Engine/LevelStreamingDynamic.h"

void URunManager::LoadLayout(TSoftObjectPtr<UWorld> NewLayoutToLoad)
{
	CurrentStreamingLevel->OnLevelShown.RemoveAll(this);
	
	bool IsSuccessful;
	
	CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		NewLayoutToLoad,
		LevelActorsRoot->GetActorLocation(),
		LevelActorsRoot->GetActorRotation(),
		IsSuccessful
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
				// Attach every actor in loaded level to persistent root at origo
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
	
	TargetLocation = LevelActorsRoot->GetActorLocation();
	MoveAlpha = FMath::Clamp(MovementSpeed, 0.01f, 1.0f);
	
	if (ShouldRise)
	{
		// first time ??
		LevelActorsRoot->SetActorLocation(FVector(LevelActorsRoot->GetActorLocation().X, LevelActorsRoot->GetActorLocation().Y, LevelActorsRoot->GetActorLocation().Z - LayoutMovingDistance));
		TargetLocation.Z += LayoutMovingDistance;
	}
	else
	{
		TargetLocation.Z -= LayoutMovingDistance;
	}
	
	GetWorld()->GetTimerManager().SetTimer(
		MoveLayoutTimerHandle,
		this,
		&URunManager::MoveLayout,
		0.01f,
		true);
}

void URunManager::MoveLayout()
{
	FVector CurrentLocation = LevelActorsRoot->GetActorLocation();
	
	FVector NewLocation = FMath::Lerp(CurrentLocation, TargetLocation, MoveAlpha);
	LevelActorsRoot->SetActorLocation(NewLocation);

	// Stop moving and snap to loaction once close enough
	if (FVector::DistSquared(NewLocation, TargetLocation) <= FMath::Square(1.0f))
	{
		LevelActorsRoot->SetActorLocation(TargetLocation);
		GetWorld()->GetTimerManager().ClearTimer(MoveLayoutTimerHandle);
	}
}

void URunManager::DeloadLayout()
{
	StartMove(false);
	
	CurrentStreamingLevel->SetShouldBeLoaded(false);
	CurrentStreamingLevel->SetShouldBeVisible(false);
	CurrentStreamingLevel->SetIsRequestingUnloadAndRemoval(true);
	
	CurrentStreamingLevel = nullptr;
	
	LoadLayout(ChooseNewLayout());
}

TSoftObjectPtr<UWorld> URunManager::ChooseNewLayout()
{
	// annan level lol
	return CurrentStreamingLevel;
}

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	LevelActorsRoot = Root;
}