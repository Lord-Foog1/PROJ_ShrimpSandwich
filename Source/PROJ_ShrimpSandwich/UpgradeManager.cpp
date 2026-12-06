// Fill out your copyright notice in the Description page of Project Settings.


#include "UpgradeManager.h"

#include "MyCharacter.h"
#include "Spell.h"

void UUpgradeManager::UpgradeBaseStat(EUpgradeModifierType StatToUpgrade, float DeltaValue, AMyCharacter* TargetCharacter)
{
	if (!TargetCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeBaseStat: TargetCharacter is null."));
		return;
	}
	
	if (StatToUpgrade == EUpgradeModifierType::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeBaseStat: StatToUpgrade is None."));
		return;
	}

	if (TargetCharacter->HasAuthority())
	{
		TargetCharacter->ApplyUpgradeStat(StatToUpgrade, DeltaValue);
	}
	else
	{
		TargetCharacter->Server_UpgradeStat(StatToUpgrade, DeltaValue);
	}
}

void UUpgradeManager::UpgradeSpellBehaviour(ESpellBehaviourUpgrade BehaviourToUpgrade, EUpgradeTier TierToUpgrade, AMyCharacter* TargetCharacter)
{
	if (!TargetCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellStat: TargetCharacter is null."));
		return;
	}
	
	if (TierToUpgrade == EUpgradeTier::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellStat: TierToUpgrade is None."));
	}
	
	if (BehaviourToUpgrade == ESpellBehaviourUpgrade::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellStat: BehaviourToUpgrade is null."));
		return;
	}
	
	if (TargetCharacter->HasAuthority())
	{
		TargetCharacter->UpgradeSpellBehaviour(BehaviourToUpgrade, TierToUpgrade);
	}
	else
	{
		TargetCharacter->Server_UpgradeSpellBehaviour(BehaviourToUpgrade, TierToUpgrade);
	}
}
