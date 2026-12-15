// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "HubManagerComponent.h"
#include "UpgradeManager.h"
#include "MyPlayerState.generated.h"


class UCurrencyComponent;

UCLASS()
class PROJ_SHRIMPSANDWICH_API AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	//spelarens eget guld
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Currency")
	UCurrencyComponent* Currency;
	
	//widgeten anropar denna => körs på servern
	UFUNCTION(Server, Reliable, BlueprintCallable, Category="Hub")
	void Server_UpgradeWorkstation(EWorkstation Station);
	
	//widget köper en stat uppgradering för guld (WB_Smith)
	UFUNCTION(Server, Reliable, BlueprintCallable, Category="Shop")
	void Server_BuyStatUpgrade(EUpgradeModifierType Stat, float DeltaValue, int32 GoldCost);

	// Samma sak men för WB_MagicUpgrade
	UFUNCTION(Server, Reliable, BlueprintCallable, Category="Shop")
	void Server_BuySpellUpgrade(ESpellBehaviourUpgrade Behaviour, EUpgradeTier Tier, int32 GoldCost);
};

