// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "GameManager.h"
#include "MyGameState.h"
#include "Engine/LevelStreamingDynamic.h"
#include "GameFramework/GameState.h"
#include "Kismet/GameplayStatics.h"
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
			UE_LOG(LogTemp, Error, TEXT("%s"), *SelectedLayout.ToString());
			return SelectedLayout;
		}
		
		Current += Pair.Value;
	}
	
	return *AvailableLayoutsWeighted.FindKey(1);
}

void URunManager::LoadLayout(TSoftObjectPtr<UWorld> LayoutToLoad)
{
	checkf(LevelActorsRoot != nullptr, TEXT("CRASH CAUSE: LevelActorsRoot is NULL when LoadLayout ran on client!"));
	checkf(ArenaConfig != nullptr, TEXT("CRASH CAUSE: ArenaConfig is NULL when LoadLayout ran on client!"));
	
	if (LayoutToLoad.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("NO LEVEL"));
		return;
	}
	
	NewLayoutToLoad = LayoutToLoad;
	
	UE_LOG(LogTemp, Error, TEXT("JHGSJGSJGSJGSJGSJGSJGSJJSSSGJSGJSJS Loading the layout to load %s"), *NewLayoutToLoad.ToString());
	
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
		UniqueLevelName // <-- Forces Server & Client to use the EXACT same package name!
	);
	
	/*CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		NewLayoutToLoad,
		LevelActorsRoot->GetActorLocation() - MovingDistance,
		LevelActorsRoot->GetActorRotation(),
		IsSuccessful
	);*/
	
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
				// Attach every actor in loaded level to persistent root at origo but keep placement in world
				FAttachmentTransformRules AttachmentRules(
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					EAttachmentRule::KeepWorld,
					false);
				
				if (Actor && Actor->GetRootComponent())
				{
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
	
	if (CurrentStreamingLevel == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("No CurrentStreamingLevel"));
		return;
	}
	if (LevelActorsRoot == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("No LevelActorsRoot"));
		return;
	}

	if (ShouldRise && MoveAlpha >= 1 || !ShouldRise && MoveAlpha <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(MoveLayoutTimerHandle);
		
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
	CurrentStreamingLevel->SetShouldBeLoaded(false);
	CurrentStreamingLevel->SetShouldBeVisible(false);
	CurrentStreamingLevel->SetIsRequestingUnloadAndRemoval(true);
	
	CurrentStreamingLevel = nullptr;
}

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	checkf(Root != nullptr, TEXT("CRASH CAUSE: Root passed into SetLevelActorsRoot is NULL!"));
	checkf(ArenaConfig != nullptr, TEXT("CRASH CAUSE: ArenaConfig in URunManager is NULL!"));
	
	LevelActorsRoot = Root;
	StartLocation = LevelActorsRoot->GetActorLocation();
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	EndLocation = LevelActorsRoot->GetActorLocation() + MovingDistance;
}