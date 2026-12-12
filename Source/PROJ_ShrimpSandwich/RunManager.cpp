// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "GameManager.h"
#include "MyGameState.h"
#include "Engine/LevelStreamingDynamic.h"
#include "GameFramework/GameState.h"
#include "Kismet/GameplayStatics.h"
#include "LevelInstance/LevelInstanceTypes.h"
#include "Net/UnrealNetwork.h"

void URunManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UGameManager* GameManager = Cast<UGameManager>(GetGameInstance());
	GameManager->OnArenaLoaded.AddUniqueDynamic(this, &URunManager::SetupRun);
	
	ArenaConfig = GameManager->ArenaConfig;
	AllLayoutsWeighted = &ArenaConfig->AllLayoutsWeighted;
}

void URunManager::SetupRun()
{
	MoveAlpha = 0;
	AvailableLayoutsWeighted = *AllLayoutsWeighted;
	ChooseLayout();
}

void URunManager::ChooseLayout()
{
	if (UGameplayStatics::GetPlayerController(GetWorld(), 0)->HasAuthority())
	{
		TSoftObjectPtr<UWorld> Layout = DecideNewLayout();
		
		AMyGameState* GameState = Cast<AMyGameState>(GetWorld()->GetGameState());
		GameState->Multicast_SetLayout(Layout);
	}
}

TSoftObjectPtr<UWorld> URunManager::DecideNewLayout()
{
	double TotalWeight = 0.0f;
	
	if (AvailableLayoutsWeighted.IsEmpty())
	{
		AvailableLayoutsWeighted = *AllLayoutsWeighted;
	}
	
	for (const auto& Pair : AvailableLayoutsWeighted)
	{
		TotalWeight += Pair.Value;
	}
	
	double Selected = FMath::RandRange(0.0, TotalWeight);
	double Current = 0.0f;
		
	for (const auto& Pair : AvailableLayoutsWeighted)
	{
		if (Selected >= Current && Selected <= Pair.Value + Current)
		{
			TSoftObjectPtr<UWorld> SelectedLayout = Pair.Key;
			AvailableLayoutsWeighted.Remove(Pair.Key);
			return SelectedLayout;
		}
		
		Current += Pair.Value;
	}
	
	return *AvailableLayoutsWeighted.FindKey(1);
}

void URunManager::LoadLayout(TSoftObjectPtr<UWorld> LayoutToLoad)
{
	if (LayoutToLoad.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("NO LEVEL"));
		return;
	}
	
	NewLayoutToLoad = LayoutToLoad;
	
	if (CurrentStreamingLevel)
	{
		CurrentStreamingLevel->OnLevelShown.RemoveAll(this);
	}
	
	bool IsSuccessful;
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	
	LayoutInstanceCounter++;
	FString UniqueLevelName = FString::Printf(TEXT("%s_Instance_%d"), *NewLayoutToLoad.GetAssetName(), LayoutInstanceCounter);

	CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		NewLayoutToLoad,
		LevelActorsRoot->GetActorLocation() - MovingDistance,
		LevelActorsRoot->GetActorRotation(),
		IsSuccessful,
		UniqueLevelName // Forces server and clients to use the same package name
	);
	
	CurrentStreamingLevel->OnLevelShown.AddDynamic(this, &URunManager::AttachToRoot);
}

void URunManager::AttachToRoot()
{
	ULevel* LoadedLevel = CurrentStreamingLevel->GetLoadedLevel();
	StaticActorsInLayout.Empty();
	
	if (LoadedLevel)
	{
		for (AActor* Actor : LoadedLevel->Actors)
		{
			if (LevelActorsRoot)
			{
				// Attach every actor in loaded level to persistent root at origo but keep placement in world
				FAttachmentTransformRules AttachmentRules(
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					false);
				
				if (Actor && Actor->GetRootComponent())
				{
					StaticActorsInLayout.Add(Actor, Actor->GetRootComponent()->GetMobility());
					Actor->GetRootComponent()->SetMobility(EComponentMobility::Movable);
				}
				
				Actor->AttachToActor(LevelActorsRoot, AttachmentRules);
			}
		}
		
		StartMove(true);
	}
}

void URunManager::StartMove(bool InShouldRise)
{
	ShouldRise = InShouldRise;
	
	GetWorld()->GetTimerManager().SetTimer(
		MoveLayoutTimerHandle,
		this,
		&URunManager::MoveLayout,
		0.01f,
		true);
}

void URunManager::MoveLayout()
{
	float Remaining = 1 - MoveAlpha;
	Remaining = FMath::Clamp(Remaining, 0.02, 1);
	
	if (ShouldRise)
	{
		MoveAlpha += Remaining * (ArenaConfig->MovementSpeed * 0.002f);
	}
	else
	{
		MoveAlpha -= Remaining * (ArenaConfig->MovementSpeed * 0.002f);
	}
	
	MoveAlpha = FMath::Clamp(MoveAlpha, 0.0f, 1.0f);
	
	FVector NewLocation = FMath::Lerp(StartLocation, EndLocation, MoveAlpha);
	LevelActorsRoot->SetActorLocation(NewLocation);

	if (ShouldRise && MoveAlpha >= 1 || !ShouldRise && MoveAlpha <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(MoveLayoutTimerHandle);
		
		if (MoveAlpha >= 1)
		{
			for (const auto& Pair : StaticActorsInLayout)
			{
				// Resets their mobility how it should be
				Pair.Key->GetRootComponent()->SetMobility(Pair.Value);
			}
		}
		
		if (MoveAlpha <= 0)
		{
			DeloadLayout();
			ChooseLayout();
		}
	}
}

void URunManager::StartSwitchLayout()
{
	StartMove(false);
}

void URunManager::DeloadLayout()
{
	if (CurrentStreamingLevel)
	{
		CurrentStreamingLevel->SetShouldBeLoaded(false);
		CurrentStreamingLevel->SetShouldBeVisible(false);
		CurrentStreamingLevel->SetIsRequestingUnloadAndRemoval(true);
		CurrentStreamingLevel = nullptr;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Couldn't find current streaming level"));
	}
}

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	LevelActorsRoot = Root;
	StartLocation = LevelActorsRoot->GetActorLocation();
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	EndLocation = LevelActorsRoot->GetActorLocation() + MovingDistance;
}