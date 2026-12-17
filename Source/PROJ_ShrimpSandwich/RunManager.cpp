// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"
#include "GameManager.h"
#include "LevelActorRoot.h"
#include "MyGameState.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Kismet/GameplayStatics.h"

URunManager::URunManager()
{
	SetIsReplicatedByDefault(true);
}

void URunManager::BeginPlay()
{
	Super::BeginPlay();
	UGameManager* GameManager = Cast<UGameManager>(GetWorld()->GetGameInstance());
	GameManager->OnArenaLoaded.AddUniqueDynamic(this, &URunManager::SetupRun);
	ArenaConfig = GameManager->ArenaConfig;
	
	SetLevelActorsRoot();
}

void URunManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UGameManager* GameManager = Cast<UGameManager>(GI))
		{
			GameManager->OnArenaLoaded.RemoveDynamic(this, &URunManager::SetupRun);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void URunManager::SetupRun(int InTotalRounds)
{
	AvailableLayouts = ArenaConfig->AllLayouts;
	CompletedRounds = 0;
	TotalRounds = InTotalRounds;
	
	//Fill map that keeps track of available rounds for each layout
	for (const auto& Pair : ArenaConfig->AllLayouts)
	{
		RefillRoundsForLayout(Pair.Key);
	}
	
	ChooseLayout();
}

void URunManager::ChooseLayout()
{
	if (GetOwner()->HasAuthority())
	{
		LayoutRoundCounter = 0;
		TSoftObjectPtr<UWorld> Layout = DecideNewLayout();
		Multicast_LoadLayout(Layout);
	}
}

TSoftObjectPtr<UWorld> URunManager::DecideNewLayout()
{
	if (AvailableLayouts.IsEmpty())
	{
		AvailableLayouts = ArenaConfig->AllLayouts;
	}
	
	double TotalWeight = 0.0f;
	
	for (const auto& Pair : AvailableLayouts)
	{
		TotalWeight += Pair.Value.LayoutWeight;
	}
	
	double Selected = FMath::RandRange(0.0, TotalWeight);
	double Current = 0.0f;
		
	for (const auto& Pair : AvailableLayouts)
	{
		if (Selected >= Current && Selected <= Pair.Value.LayoutWeight + Current)
		{
			TSoftObjectPtr<UWorld> SelectedLayout = Pair.Key;
			AvailableLayouts.Remove(Pair.Key);
			return SelectedLayout;
		}
		
		Current += Pair.Value.LayoutWeight;
	}
	
	return nullptr;
	
}

void URunManager::Multicast_LoadLayout_Implementation(const TSoftObjectPtr<UWorld>& LayoutToLoad)
{
	if (LayoutToLoad.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("NO LEVEL"));
		return;
	}
	
	CurrentLayout = LayoutToLoad;
	MoveAlpha = 0.0f;
	LevelActorsRoot->SetActorLocation(StartLocation);
	
	if (CurrentStreamingLevel)
	{
		CurrentStreamingLevel->OnLevelShown.RemoveAll(this);
	}
	
	bool IsSuccessful;
	
	FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
	
	LayoutInstanceCounter++;
	FString UniqueLevelName = FString::Printf(TEXT("%s_Instance_%d"), *CurrentLayout.GetAssetName(), LayoutInstanceCounter);

	CurrentStreamingLevel = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(),
		CurrentLayout,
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
	OnLayoutSwitching.Broadcast(true);
	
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
				AActor* Actor = Pair.Key;
				
				if (IsValid(Actor))
				{
					if (USceneComponent* RootComp = Actor->GetRootComponent())
					{
						RootComp->SetMobility(Pair.Value);
					}
				}
			}
			
			OnLayoutSwitching.Broadcast(false);
			StartRound();
		}
		
		if (MoveAlpha <= 0 && GetOwner()->HasAuthority())
		{
			Multicast_DeloadLayout();
			ChooseLayout();
		}
	}
}
void URunManager::StartRound()
{
	if (GetOwner()->HasAuthority())
	{
		FRoundData RoundData = DecideRound();
		Cast<AMyGameState>(GetOwner())->RoundManager->BeginRound(RoundData);
	}
}

FRoundData URunManager::DecideRound()
{
	TArray<FRoundData>* Rounds = AvailableRoundsForLayouts.Find(CurrentLayout);
	
	if (Rounds->IsEmpty())
	{
		//Slumpa med tags
	}
	
	double TotalWeight = 0.0f;
	
	for (const FRoundData& RoundData : *Rounds)
	{
		TotalWeight += RoundData.RoundWeight;
	}
	
	double Selected = FMath::RandRange(0.0, TotalWeight);
	double Current = 0.0f;
		
	for (int i = 0; i < Rounds->Num(); i++)
	{
		if (Selected >= Current && Selected <= (*Rounds)[i].RoundWeight + Current)
		{
			FRoundData SelectedRound = (*Rounds)[i];
			Rounds->RemoveAt(i);
			
			if (Rounds->IsEmpty())
			{
				RefillRoundsForLayout(CurrentLayout);
			}
			
			return SelectedRound;
		}
		
		Current += (*Rounds)[i].RoundWeight;
	}
	
	return Rounds->Last();
}

void URunManager::StartSwitchLayout_Implementation()
{
	StartMove(false);
}

void URunManager::Multicast_DeloadLayout_Implementation()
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

void URunManager::SetLevelActorsRoot()
{
	LevelActorsRoot = UGameplayStatics::GetActorOfClass(GetWorld(), ALevelActorRoot::StaticClass());
    
	if (LevelActorsRoot)
	{
		StartLocation = LevelActorsRoot->GetActorLocation();
		FVector MovingDistance = FVector(0, 0, ArenaConfig->LayoutMovingDistance);
		EndLocation = StartLocation + MovingDistance;
	}
}

void URunManager::RefillRoundsForLayout(const TSoftObjectPtr<UWorld>& Layout)
{
		AvailableRoundsForLayouts.Add(Layout, GetAllRoundDataForLayout(Layout));
}

TArray<FRoundData> URunManager::GetAllRoundDataForLayout(const TSoftObjectPtr<UWorld>& Layout) const
{
	const FLayoutData* LayoutData = ArenaConfig->AllLayouts.Find(Layout);
	
	TArray<FRoundData> AllRoundData = LayoutData->LocalRounds;

	for (UArenaRoundConfigDataAsset* RoundDataAsset : LayoutData->PreExistingRounds)
	{
		if (RoundDataAsset)
		{
			AllRoundData.Add(RoundDataAsset->RoundData);
		}
	}

	return AllRoundData;
}

void URunManager::Multicast_RoundCompleted_Implementation(bool WonRound)
{
	OnRoundCompleted.Broadcast(CompletedRounds, WonRound);
	
	CompletedRounds++;
	LayoutRoundCounter++;
	
	if (!GetOwner()->HasAuthority())
		return;
	
	if (CompletedRounds >= TotalRounds)
	{
		OnRunCompleted.Broadcast(true);
	}
	else if (LayoutRoundCounter >= ArenaConfig->MaxRoundsPerLayout || LayoutRoundCounter >= GetAllRoundDataForLayout(CurrentLayout).Num())
	{
		OnLayoutCompleted.Broadcast();
	}
	else
	{
		FTimerHandle StartNextRoundHandle;
		
		GetWorld()->GetTimerManager().SetTimer(
			StartNextRoundHandle,
			this,
			&URunManager::StartRound,
			ArenaConfig->PauseBetweenRounds,
			false);
	}
}