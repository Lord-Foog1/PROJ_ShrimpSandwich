// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UpgradeManager.generated.h"

class AMyCharacter;

UENUM(BlueprintType)
enum class EUpgradeModifierType : uint8
{
	None				UMETA(DisplayName = "None"),	
	SpellCooldown       UMETA(DisplayName = "Spell Cooldown"),
	SpellDamage         UMETA(DisplayName = "Spell Damage"),
	SpellCost           UMETA(DisplayName = "Spell Cost"),
	SpellSpeed          UMETA(DisplayName = "Spell Speed"),
	SpellLifetime       UMETA(DisplayName = "Spell Lifetime"),
	SpellEffect         UMETA(DisplayName = "Spell Effect"),
	MeleeCooldown       UMETA(DisplayName = "Melee Cooldown"),
	MeleeDamage         UMETA(DisplayName = "Melee Damage"),
	MeleeRange          UMETA(DisplayName = "Melee Range"),
	ChargeUpTime        UMETA(DisplayName = "Charge Up Time"),
	ChargeShotCost      UMETA(DisplayName = "Charge Shot Cost"),
	ChargeDamage        UMETA(DisplayName = "Charge Damage"),
	ChargeCooldown      UMETA(DisplayName = "Charge Cooldown"),
	ManaRegenCooldown   UMETA(DisplayName = "Mana Regen Cooldown"),
	ManaRegenAmount     UMETA(DisplayName = "Mana Regen Amount"),
	ManaRegen           UMETA(DisplayName = "Mana Regen"),
	MaxMana             UMETA(DisplayName = "Max Mana"),
	MaxHealth           UMETA(DisplayName = "Max Health"),
	ExplosionRadius		UMETA(DisplayName = "Explosion Radius"),
	ExplosionStrength	UMETA(DisplayName = "Explosion Strength"),
};

UENUM(BlueprintType)
enum class ESpellBehaviourUpgrade : uint8
{
	None			UMETA(DisplayName = "None"),
	Bounce			UMETA(DisplayName = "Bounce"),
	Homing			UMETA(DisplayName = "Homing"),
	Ricochet		UMETA(DisplayName = "Ricochet"),
	SplitRicochet	UMETA(DisplayName = "Split Ricochet"),
	Piercing		UMETA(DisplayName = "Piercing"),
	Knockback		UMETA(DisplayName = "Knockback"),
	WaterExplosion	UMETA(DisplayName = "Water Explosion"),
	Shield			UMETA(DisplayName = "Shield"),
	FireExplosion	UMETA(DisplayName = "Fire Explosion"),
	Burn			UMETA(DisplayName = "Burn"),
	Stopping		UMETA(DisplayName = "Stopping"),
	Poison			UMETA(DisplayName = "Poison"),
};

UENUM(BlueprintType)
enum class EUpgradeTier : uint8
{
	None			UMETA(DisplayName = "None"),
	Tier1			UMETA(DisplayName = "Tier 1"),
	Tier2			UMETA(DisplayName = "Tier 2"),
	Tier3			UMETA(DisplayName = "Tier 3"),
};

UCLASS()
class PROJ_SHRIMPSANDWICH_API UUpgradeManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	
	/**
	 * 
	 * Upgrades the stats of the selected player
	 * 
	 * @param StatToUpgrade Which stat to upgrade
	 * @param DeltaValue How much the multiplier should increase by (ex. 0.1 == 10%)
	 * @param TargetCharacter The character that is to be upgrade
	*/
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void UpgradeBaseStat(EUpgradeModifierType StatToUpgrade, float DeltaValue, AMyCharacter* TargetCharacter = nullptr);
	
	/**
	 * Upgrades the selected players spell with special behaviour
	 * 
	 * @param BehaviourToUpgrade Which Stat to upgrade
	 * @param TierToUpgrade Which tier of the skill tree the upgrade is to change
	 * @param TargetCharacter The character that is to be upgraded
	 */
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void UpgradeSpellBehaviour(ESpellBehaviourUpgrade BehaviourToUpgrade, EUpgradeTier TierToUpgrade, AMyCharacter* TargetCharacter = nullptr);
};
