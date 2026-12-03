// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RunManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldRise);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldFall);

UCLASS()
class PROJ_SHRIMPSANDWICH_API URunManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	FPlatformShouldRise PlatformShouldRise;
	FPlatformShouldFall PlatformShouldFall;
	
	void SwitchLayout(TSoftObjectPtr<UWorld> NewLayoutToLoad);
	
private:
	UPROPERTY(EditAnywhere)
	TArray<TSoftObjectPtr<UWorld>> AllLayouts;
	
	TArray<TSoftObjectPtr<UWorld>> UsedLayouts;
	
	TSoftObjectPtr<UWorld> CurrentLayout;
};