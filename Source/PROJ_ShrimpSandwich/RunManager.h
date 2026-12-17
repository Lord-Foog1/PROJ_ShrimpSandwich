// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ArenaConfigDataAsset.h"
#include "RoundManager.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RunManager.generated.h"

class ULevelStreamingDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRoundCompleted, int, RoundNumber, bool, WonRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLayoutCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunCompleted, bool, CompletedRun);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLayoutSwitching, bool, IsMoving);

UCLASS(Blueprintable)
class PROJ_SHRIMPSANDWICH_API URunManager : public UActorComponent
{
	GENERATED_BODY()
	
public:
	URunManager();
	
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable, NetMulticast, Reliable)
	void StartSwitchLayout();
	
	UFUNCTION(BlueprintCallable, NetMulticast, Reliable)
	void Multicast_DeloadLayout();
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_RoundCompleted(bool WonRound);
	
	UPROPERTY(BLueprintAssignable)
	FOnRoundCompleted OnRoundCompleted;
	
	UPROPERTY(BLueprintAssignable)
	FOnLayoutCompleted OnLayoutCompleted;
	
	UPROPERTY(BLueprintAssignable, BlueprintCallable)
	FOnRunCompleted OnRunCompleted;
	
	UPROPERTY(BLueprintAssignable)
	FOnLayoutSwitching OnLayoutSwitching;

	UPROPERTY()
	TSoftObjectPtr<UWorld> CurrentLayout;
	
private:
	TMap<TSoftObjectPtr<UWorld>, FLayoutData> AvailableLayouts;
	
	TMap<TSoftObjectPtr<UWorld>, TArray<FRoundData>> AvailableRoundsForLayouts;
	
	UPROPERTY()
	ULevelStreamingDynamic* CurrentStreamingLevel = nullptr;
	
	void SetLevelActorsRoot();
	
	UFUNCTION()
	void SetupRun(int InTotalRounds);
	
	void ChooseLayout();
	
	TSoftObjectPtr<UWorld> DecideNewLayout();
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_LoadLayout(const TSoftObjectPtr<UWorld>& LayoutToLoad);
	
	UFUNCTION()
	void AttachToRoot();
	
	UPROPERTY()
	TMap<AActor*, TEnumAsByte<EComponentMobility::Type>> StaticActorsInLayout;
	
	void StartMove(bool InShouldRise);
	void MoveLayout();
	
	FRoundData DecideRound();
	
	void StartRound();
	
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
	
	int LayoutRoundCounter = 0;
	int CompletedRounds = 0;
	int TotalRounds;
	
	void RefillRoundsForLayout(const TSoftObjectPtr<UWorld>& Layout);
	
	TArray<FRoundData> GetAllRoundDataForLayout(const TSoftObjectPtr<UWorld>& Layout) const;
};