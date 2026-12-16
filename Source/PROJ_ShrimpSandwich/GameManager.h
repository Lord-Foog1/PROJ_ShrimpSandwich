// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AdvancedFriendsGameInstance.h"
#include "GameManager.generated.h"

class UWidgetDictionary;
class UArenaConfigDataAsset;
class UWidget;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHUBLoaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnArenaLoaded, int, TotalRounds);

UCLASS()
class PROJ_SHRIMPSANDWICH_API UGameManager : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FOnHUBLoaded OnHUBLoaded;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FOnArenaLoaded OnArenaLoaded;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena Layout")
	UArenaConfigDataAsset* ArenaConfig;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UWidgetDictionary* WidgetDictionaryDataAsset;
	
	//FLYTTA TILL EN DATA ASSET SEN?
	//Spawn points som spawnern letar efter i leveln (BP_EnemySpawnPoint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AActor> SpawnPointClass;
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PauseGame();
};