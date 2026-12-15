// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaConfigDataAsset.h"
#include "RoundManager.h"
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
	void StartSwitchLayout();
	
	UFUNCTION(BlueprintCallable)
	void DeloadLayout();
	
	void LoadLayout(TSoftObjectPtr<UWorld> LayoutToLoad);

private:
	TMap<TSoftObjectPtr<UWorld>, FLayoutData> AvailableLayouts;
	
	TMap<TSoftObjectPtr<UWorld>, TArray<FRoundData>> AvailableRoundsForLayouts;
	
	UPROPERTY()
	ULevelStreamingDynamic* CurrentStreamingLevel = nullptr;
	
	UPROPERTY()
	TSoftObjectPtr<UWorld> CurrentLayout;
	
	UFUNCTION()
	void SetupRun();
	
	void ChooseLayout();
	
	TSoftObjectPtr<UWorld> DecideNewLayout();
	
	UFUNCTION()
	void AttachToRoot();
	
	UPROPERTY()
	TMap<AActor*, TEnumAsByte<EComponentMobility::Type>> StaticActorsInLayout;
	
	void StartMove(bool InShouldRise);
	void MoveLayout();
	
	FRoundData DecideRound();
	
	UPROPERTY()
	AActor* LevelActorsRoot; // easiest if in persistent level
	
	FTimerHandle MoveLayoutTimerHandle;
	
	UPROPERTY()
	UArenaConfigDataAsset* ArenaConfig;
	
	bool ShouldRise;
	FVector StartLocation;
	FVector EndLocation;
	float MoveAlpha;
	
	int LayoutInstanceCounter = 0;
	
	UPROPERTY()
	URoundManager* RoundManager;
};