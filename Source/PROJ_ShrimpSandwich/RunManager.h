// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaConfigDataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RunManager.generated.h"

class ULevelStreamingDynamic;

UCLASS(Blueprintable)
class PROJ_SHRIMPSANDWICH_API URunManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	UFUNCTION(BlueprintCallable)
	void SetLevelActorsRoot(AActor* Root);
	
	UFUNCTION(BlueprintCallable)
	void DeloadLayout();

private:
	TMap<TSoftObjectPtr<UWorld>, int>* AllLayoutsWeighted;
	TMap<TSoftObjectPtr<UWorld>, int> AvailableLayoutsWeighted;
	
	UPROPERTY()
	ULevelStreamingDynamic* CurrentStreamingLevel = nullptr;
	
	TSoftObjectPtr<UWorld> ChooseNewLayout();
	
	UFUNCTION()
	void SetupRun();
	void LoadLayout();
	
	UFUNCTION()
	void AttachToRoot();
	
	void StartMove(bool InShouldRise);
	void MoveLayout();
	
	UPROPERTY()
	AActor* LevelActorsRoot; // easiest if in persistent level
	
	FTimerHandle MoveLayoutTimerHandle;
	
	UPROPERTY()
	UArenaConfigDataAsset* ArenaConfig;
	
	bool ShouldRise;
	FVector StartLocation;
	FVector EndLocation;
	float MoveAlpha;
};