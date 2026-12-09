// Fill out your copyright notice in the Description page of Project Settings.


#include "UpgradeManager.h"

#include "MyCharacter.h"

void UUpgradeManager::UpgradeBaseStat(EUpgradeModifierType StatToUpgrade, float DeltaValue, AMyCharacter* TargetCharacter)
{
	if (!IsValid(TargetCharacter))
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeBaseStat: TargetCharacter is invalid."));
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
	else if (TargetCharacter->IsLocallyControlled())
	{
		TargetCharacter->Server_UpgradeStat(StatToUpgrade, DeltaValue);
	}
}

void UUpgradeManager::UpgradeSpellBehaviour(ESpellBehaviourUpgrade BehaviourToUpgrade, EUpgradeTier TierToUpgrade, AMyCharacter* TargetCharacter)
{
	if (!IsValid(TargetCharacter))
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellBehaviour: TargetCharacter is invalid."));
		return;
	}

	if (TierToUpgrade == EUpgradeTier::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellBehaviour: TierToUpgrade is None."));
		return;
	}

	if (BehaviourToUpgrade == ESpellBehaviourUpgrade::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("UpgradeSpellBehaviour: BehaviourToUpgrade is None."));
		return;
	}

	if (TargetCharacter->HasAuthority())
	{
		TargetCharacter->UpgradeSpellBehaviour(BehaviourToUpgrade, TierToUpgrade);
	}
	else if (TargetCharacter->IsLocallyControlled())
	{
		TargetCharacter->Server_UpgradeSpellBehaviour(BehaviourToUpgrade, TierToUpgrade);
	}
}