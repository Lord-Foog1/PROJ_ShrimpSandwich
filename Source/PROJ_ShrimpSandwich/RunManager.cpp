// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "GameManager.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

void URunManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UGameManager* GameManager = Cast<UGameManager>(GetWorld()->GetGameInstance());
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
		NewLayoutToLoad = DecideNewLayout();
		LoadLayout();
	}
}

void URunManager::OnRep_ChooseLayout()
{
	LoadLayout();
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

void URunManager::LoadLayout()
{
	if (NewLayoutToLoad.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("NO LEVEL"));
		return;
	}
	
	UE_LOG(LogTemp, Warning, TEXT("Loading the layout to load %s"), *NewLayoutToLoad.ToString());
	
	if (CurrentStreamingLevel)
	{
		CurrentStreamingLevel->OnLevelShown.RemoveAll(this);
	}
	
	bool IsSuccessful;
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	
	CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		NewLayoutToLoad,
		LevelActorsRoot->GetActorLocation() - MovingDistance,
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

	if (ShouldRise && MoveAlpha >= 1 || !ShouldRise && MoveAlpha <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(MoveLayoutTimerHandle);
		
		if (MoveAlpha <= 0)
		{
			CurrentStreamingLevel->SetShouldBeLoaded(false);
			CurrentStreamingLevel->SetShouldBeVisible(false);
			CurrentStreamingLevel->SetIsRequestingUnloadAndRemoval(true);
	
			CurrentStreamingLevel = nullptr;
	
			ChooseLayout();
		}
	}
}

void URunManager::DeloadLayout()
{
	StartMove(false);
}

void URunManager::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(URunManager, NewLayoutToLoad);
}

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	LevelActorsRoot = Root;
	StartLocation = LevelActorsRoot->GetActorLocation();
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	EndLocation = LevelActorsRoot->GetActorLocation() + MovingDistance;
}
