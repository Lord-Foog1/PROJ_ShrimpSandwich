// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RunManager.generated.h"

class ULevelStreamingDynamic;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldRise);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldFall);

UCLASS()
class PROJ_SHRIMPSANDWICH_API URunManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	FPlatformShouldRise PlatformShouldRise;
	FPlatformShouldFall PlatformShouldFall;
	
	void LoadLayout(TSoftObjectPtr<UWorld> NewLayoutToLoad);
	
	UFUNCTION()
	void AttachToRoot();
	void StartMove(bool InShouldRise);
	void MoveLayout();
	void DeloadOldLayout();
	
	void SetLevelActorsRoot(AActor* Root);
	
private:
	UPROPERTY(EditAnywhere)
	TArray<TSoftObjectPtr<UWorld>> AllLayouts;
	TArray<TSoftObjectPtr<UWorld>> UsedLayouts;
	
	UPROPERTY()
	ULevelStreamingDynamic* CurrentStreamingLevel = nullptr;
	
	AActor* LevelActorsRoot; // easiest if in persistent level
	
	FTimerHandle MoveLayoutTimerHandle;
	
	bool ShouldRise;
	float SinkDistance;
};