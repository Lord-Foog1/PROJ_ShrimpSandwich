// Fill out your copyright notice in the Description page of Project Settings.

#include "MyPlayerState.h"
#include "CurrencyComponent.h"
#include "GameFramework/GameStateBase.h"
#include "MyCharacter.h"

AMyPlayerState::AMyPlayerState()
{
	//guld per spelare
	Currency = CreateDefaultSubobject<UCurrencyComponent>(TEXT("Currency"));
}

void AMyPlayerState::Server_UpgradeWorkstation_Implementation(EWorkstation Station)
{
	AGameStateBase* GS = GetWorld()->GetGameState();
	if (!GS) return;

	UHubManagerComponent* Hub = GS->FindComponentByClass<UHubManagerComponent>();
	if (!Hub) return;

	//this = köparen / behövs om det kostar guld
	Hub->TryUpgradeWorkstation(Station, this);
}

void AMyPlayerState::Server_BuyStatUpgrade_Implementation(EUpgradeModifierType Stat, float DeltaValue, int32 GoldCost)
{
	AMyCharacter* Character = Cast<AMyCharacter>(GetPawn());
	if (!Character) return;

	//har inte råd => inget händer
	if (!Currency->TrySpend(ECurrencyType::Gold, GoldCost))
	{
		UE_LOG(LogTemp, Log, TEXT("Shop: har inte råd, kostar %d guld"), GoldCost);
		return;
	}

	//betalt => uppgradera
	if (UUpgradeManager* UM = GetGameInstance()->GetSubsystem<UUpgradeManager>())
	{
		UM->UpgradeBaseStat(Stat, DeltaValue, Character);
	}
}

void AMyPlayerState::Server_BuySpellUpgrade_Implementation(ESpellBehaviourUpgrade Behaviour, EUpgradeTier Tier, int32 GoldCost)
{
	AMyCharacter* Character = Cast<AMyCharacter>(GetPawn());
	if (!Character) return;

	if (!Currency->TrySpend(ECurrencyType::Gold, GoldCost))
	{
		UE_LOG(LogTemp, Log, TEXT("Shop: har inte råd, kostar %d guld"), GoldCost);
		return;
	}

	if (UUpgradeManager* UM = GetGameInstance()->GetSubsystem<UUpgradeManager>())
	{
		UM->UpgradeSpellBehaviour(Behaviour, Tier, Character);
	}
}
