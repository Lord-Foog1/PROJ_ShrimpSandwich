// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AdvancedFriendsGameInstance.h"
#include "GameManager.generated.h"

class UWidgetDictionary;
class UArenaConfigDataAsset;
class UWidget;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHUBLoaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnArenaLoaded);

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
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PauseGame();
};