// Fill out your copyright notice in the Description page of Project Settings.


#include "RunManager.h"

#include "Engine/LevelStreamingDynamic.h"

void URunManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	ReceiveInitialize();
}

TSoftObjectPtr<UWorld> URunManager::ChooseNewLayout()
{
	if (AllLayoutsWeighted.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not receive levels"));
		return nullptr;
	}
	
	float TotalWeight = 0.0f;
	TPair<TSoftObjectPtr<UWorld>, int>* FallbackPair = nullptr;
	
	for (auto& Pair : AllLayoutsWeighted)
	{
		int Count = FMath::Max(0, Pair.Value);
		TotalWeight += 1.0f / (Count + 1.0f);
		FallbackPair = &Pair;
	}
	
	float Roll = FMath::FRandRange(0.0f, TotalWeight);
	
	for (auto& Pair : AllLayoutsWeighted)
	{
		int Count = FMath::Max(0, Pair.Value);
		float Weight = 1.0f / (Count + 1.0f);

		Roll -= Weight;
		if (Roll <= 0.0f)
		{
			Pair.Value += 1;
			return Pair.Key;
		}
	}
	
	FallbackPair->Value += 1;
	return FallbackPair->Key;
	
	/*TArray<float> Weights;
	Weights.Reserve(AllLayouts.Num());
	float TotalWeight = 0.0f;
	
	for (int i = 0; i < AllLayouts.Num(); ++i)
	{
		int Count = FMath::Max(0, AllLayoutsWeighted[AllLayouts[i]]);
		float Weight = 1.0f / (Count + 1.0f);

		Weights.Add(Weight);
		TotalWeight += Weight;
	}
	
	float Roll = FMath::FRandRange(0.0f, TotalWeight);
	
	for (int i = 0; i < AllLayouts.Num(); ++i)
	{
		Roll -= Weights[i];
		if (Roll <= 0.0f)
		{
			TSoftObjectPtr<UWorld> ChosenLevel = AllLayouts[i];
			AllLayoutsWeighted[ChosenLevel] += 1;
			return ChosenLevel;
		}
	}

	// Fallback for floating-point rounding edge cases
	TSoftObjectPtr<UWorld> LastLevel = AllLayouts.Last();
	AllLayoutsWeighted[LastLevel] += 1;
	return LastLevel;*/
}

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

void URunManager::SetLevelActorsRoot(AActor* Root)
{
	LevelActorsRoot = Root;
}