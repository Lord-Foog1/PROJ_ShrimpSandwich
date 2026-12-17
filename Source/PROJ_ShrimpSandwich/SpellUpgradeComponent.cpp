// Fill out your copyright notice in the Description page of Project Settings.


#include "SpellUpgradeComponent.h"

#include "AoeEffectComponent.h"
#include "UpgradeManager.h"
#include "Spell.h"
#include "GameFramework/ProjectileMovementComponent.h"

#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
USpellUpgradeComponent::USpellUpgradeComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);

	// ...
}

void USpellUpgradeComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(USpellUpgradeComponent, SpellDamageModifier);
	DOREPLIFETIME(USpellUpgradeComponent, SpellSpeedValue);
	DOREPLIFETIME(USpellUpgradeComponent, SpellLifetimeValue);
	
	DOREPLIFETIME(USpellUpgradeComponent, bCanBounce);
	DOREPLIFETIME(USpellUpgradeComponent, Bounciness);
	DOREPLIFETIME(USpellUpgradeComponent, GravityScale);
	DOREPLIFETIME(USpellUpgradeComponent, Friction);
	DOREPLIFETIME(USpellUpgradeComponent, MinVelocity);
	DOREPLIFETIME(USpellUpgradeComponent, bDamagePerBounce);
	DOREPLIFETIME(USpellUpgradeComponent, DamageBounceModifier);
	DOREPLIFETIME(USpellUpgradeComponent, BounceAmount);
	
	DOREPLIFETIME(USpellUpgradeComponent, bCanHome);
	DOREPLIFETIME(USpellUpgradeComponent, HomingMagnitude);
	DOREPLIFETIME(USpellUpgradeComponent, HomingAngle);
	DOREPLIFETIME(USpellUpgradeComponent, HomingDistance);
	
	DOREPLIFETIME(USpellUpgradeComponent, bCanPierce);
	DOREPLIFETIME(USpellUpgradeComponent, PierceAmount);
	
	DOREPLIFETIME(USpellUpgradeComponent, bCanRicochet);
	DOREPLIFETIME(USpellUpgradeComponent, RicochetAmount);
	DOREPLIFETIME(USpellUpgradeComponent, RicochetDistance);
	DOREPLIFETIME(USpellUpgradeComponent, RicochetSpeed);
	
	DOREPLIFETIME(USpellUpgradeComponent, bCanSplit);
	DOREPLIFETIME(USpellUpgradeComponent, bSplitsHome)
	DOREPLIFETIME(USpellUpgradeComponent, SplitHomingAngle);
	DOREPLIFETIME(USpellUpgradeComponent, SplitHomingDistance);
	
	DOREPLIFETIME(USpellUpgradeComponent, bStrongerKnockback);
	DOREPLIFETIME(USpellUpgradeComponent, KnockbackModifiedForce);
	DOREPLIFETIME(USpellUpgradeComponent, KnockbackModifiedUp);
	
	DOREPLIFETIME(USpellUpgradeComponent, bGreaterWaterExplosion);
	DOREPLIFETIME(USpellUpgradeComponent, bWaterPuddle);
	DOREPLIFETIME(USpellUpgradeComponent, WaterExplosionRadius);
	DOREPLIFETIME(USpellUpgradeComponent, BigWater);
	DOREPLIFETIME(USpellUpgradeComponent, BiggerWater);
	DOREPLIFETIME(USpellUpgradeComponent, BiggestWater);
	
	DOREPLIFETIME(USpellUpgradeComponent, bGivesPlayersShield);
	DOREPLIFETIME(USpellUpgradeComponent, ShieldHealth);
	
	DOREPLIFETIME(USpellUpgradeComponent, bFireExplosion);
	DOREPLIFETIME(USpellUpgradeComponent, FireExplosionRadius);
	DOREPLIFETIME(USpellUpgradeComponent, bHeatWave);
	DOREPLIFETIME(USpellUpgradeComponent, bCanCombust);
	DOREPLIFETIME(USpellUpgradeComponent, BigFire);
	DOREPLIFETIME(USpellUpgradeComponent, BiggerFire);
	DOREPLIFETIME(USpellUpgradeComponent, BiggestFire);
	DOREPLIFETIME(USpellUpgradeComponent, SelectedSystem);
	
	DOREPLIFETIME(USpellUpgradeComponent, bGreaterStopping);
	DOREPLIFETIME(USpellUpgradeComponent, StoppingTime);
	
	DOREPLIFETIME(USpellUpgradeComponent, FireExplosionRadiusAmount);
	DOREPLIFETIME(USpellUpgradeComponent, HeatWaveAmount);
	DOREPLIFETIME(USpellUpgradeComponent, SplitAmount);
	DOREPLIFETIME(USpellUpgradeComponent, SplitRicochetAmount);
	DOREPLIFETIME(USpellUpgradeComponent, SplitImprovedAmount);
	DOREPLIFETIME(USpellUpgradeComponent, BurnDurationAmount);
	DOREPLIFETIME(USpellUpgradeComponent, BurnEffectAmount);
	DOREPLIFETIME(USpellUpgradeComponent, CombustionAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ShieldAmount);
	DOREPLIFETIME(USpellUpgradeComponent, WaterExplosionAmount);
	DOREPLIFETIME(USpellUpgradeComponent, PuddleAmount);
	DOREPLIFETIME(USpellUpgradeComponent, BounceAbilityAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ExtraBounceAmount);
	DOREPLIFETIME(USpellUpgradeComponent, BounceDamageAmount);
	DOREPLIFETIME(USpellUpgradeComponent, KnockbackAmount);
	DOREPLIFETIME(USpellUpgradeComponent, PiercingAmount);
	DOREPLIFETIME(USpellUpgradeComponent, RicochetBoughtAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ImprovedPiercingAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ImprovedRicochetAmount);
	DOREPLIFETIME(USpellUpgradeComponent, StopAmount);
	DOREPLIFETIME(USpellUpgradeComponent, HomingAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ImprovedHomingAmount);
	DOREPLIFETIME(USpellUpgradeComponent, PoisonAmount);
	DOREPLIFETIME(USpellUpgradeComponent, ImprovedPoisonAmount);
	DOREPLIFETIME(USpellUpgradeComponent, PoisonCloudAmount);
}


// Called when the game starts
void USpellUpgradeComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void USpellUpgradeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void USpellUpgradeComponent::ChangeBehaviour(ESpellBehaviourUpgrade BehaviourType, EUpgradeTier TierOfUpgrade)
{
	if (TierOfUpgrade == EUpgradeTier::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("No Tier Of Upgrade Specified"));
		return;
	}
	if (BehaviourType == ESpellBehaviourUpgrade::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("No Spell Behaviour Specified"));
		return;
	}
	
	if (TierOfUpgrade == EUpgradeTier::Tier1)
	{
		bool* TargetActivator = nullptr;
		
		switch (BehaviourType)
		{
		case ESpellBehaviourUpgrade::Bounce:
			TargetActivator = &bCanBounce;
			GravityScale = 1.0f;
			Bounciness = 0.6f;
			Friction = 0.f;
			BounceAmount = 1;
			SpellSpeedValue = 1000.f;
			SpellLifetimeValue = 30.f;
			BounceAbilityAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Homing:
			TargetActivator = &bCanHome;
			HomingMagnitude = 4000.f;
			HomingAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::SplitRicochet:
			TargetActivator = &bCanSplit;
			SpellLifetimeValue = 1.f;
			SplitAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Piercing:
			TargetActivator = &bCanPierce;
			PierceAmount = 1;
			PiercingAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Knockback:
			TargetActivator = &bStrongerKnockback;
			KnockbackModifiedForce += 133.f;
			KnockbackModifiedUp += 50.f;
			KnockbackAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::WaterExplosion:
			if (!bGreaterWaterExplosion)
			{
				TargetActivator = &bGreaterWaterExplosion;
			}
			WaterExplosionRadius += 16.f;
			WaterExplosionAmount += 1.f;
			if (SelectedSystem == nullptr)
			{
				SelectedSystem = BigWater;
			}
			else if (SelectedSystem == BigWater)
			{
				SelectedSystem = BiggerWater;
			}
			else if (SelectedSystem == BiggerWater)
			{
				SelectedSystem = BiggestWater;
			}
			break;
		case ESpellBehaviourUpgrade::Shield:
			if (!bGivesPlayersShield)
			{
				TargetActivator = &bGivesPlayersShield;
			}
			ShieldHealth += 3;
			ShieldAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::FireExplosion:
			if (!bFireExplosion)
			{
				TargetActivator = &bFireExplosion;
			}
			FireExplosionRadius += 16.f;
			FireExplosionRadiusAmount += 1.f;
			if (SelectedSystem == nullptr)
			{
				SelectedSystem = BigFire;
			}
			else if (SelectedSystem == BigFire)
			{
				SelectedSystem = BiggerFire;
			}
			else if (SelectedSystem == BiggerFire)
			{
				SelectedSystem = BiggestFire;
			}
			break;
		case ESpellBehaviourUpgrade::Burn:
			if (!bGreaterBurn)
			{
				TargetActivator = &bGreaterBurn;
			}
			BurnDuration += 1.5f;
			BurnDurationAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Stopping:
			if (!bGreaterStopping)
			{
				TargetActivator = &bGreaterStopping;
			}
			StoppingTime += 1.5f;
			StopAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Poison:
			TargetActivator = &bCanPoison;
			PoisonAmount += 1.f;
			break;
		default:
			UE_LOG(LogTemp, Warning, TEXT("Stat Chosen Does Not Have A First Tier Or Does Not Exist On '%s'"), *GetNameSafe(GetOwner()));
			break;
		}
		
		if (TargetActivator != nullptr)
		{
			*TargetActivator = true;
		}
	}
	if (TierOfUpgrade == EUpgradeTier::Tier2)
	{
		bool* TargetActivator = nullptr;
		
		switch (BehaviourType)
		{
		case ESpellBehaviourUpgrade::Bounce:
			Bounciness += 0.13f;
			BounceAmount += 1;
			ExtraBounceAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Homing:
			HomingMagnitude += 1500.f;
			HomingAngle += 10.f;
			HomingDistance += 150.f;
			ImprovedHomingAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Ricochet:
			if (!bCanPierce)
			{
				UE_LOG(LogTemp, Warning, TEXT("Ricochet: Tier 1 Of Pierce Needed For Ricochet"));
				break;
			}
			TargetActivator = &bCanRicochet;
			RicochetAmount = 1;
			RicochetDistance = 750.f;
			RicochetSpeed = 1600.f;
			RicochetBoughtAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::SplitRicochet:
			TargetActivator = &bSplitsHome;
			HomingMagnitude += 2500.f;
			SplitRicochetAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Piercing:
			PierceAmount += 1;
			ImprovedPiercingAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::WaterExplosion:
			TargetActivator = &bWaterPuddle;
			PuddleAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::FireExplosion:
			TargetActivator = &bHeatWave;
			HeatWaveAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Burn:
			if (!bGreaterBurn)
			{
				UE_LOG(LogTemp, Warning, TEXT("Burn: Tier 1 Burn Upgrade Needed For Tier 2 Burn Upgrade"))
				break;
			}
			BurnEffectAmount += 1.f;
			BurnDamage += 1.f;
			break;
		case ESpellBehaviourUpgrade::Poison:
			PoisonDamage += 2.f;
			ImprovedPoisonAmount += 1.f;
			break;
		default:
			UE_LOG(LogTemp, Warning, TEXT("Stat Chosen Does Not Have A Second Tier Or Does Not Exist On '%s's Second Tier"), *GetNameSafe(GetOwner()));
			break;
		}
		
		if (TargetActivator != nullptr)
		{
			*TargetActivator = true;
		}
	}
	if (TierOfUpgrade == EUpgradeTier::Tier3)
	{
		bool* TargetActivator = nullptr;
		
		switch (BehaviourType)
		{
		case ESpellBehaviourUpgrade::Bounce:
			bDamagePerBounce = true;
			DamageBounceModifier = 1.2f;
			BounceDamageAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Ricochet:
			RicochetAmount += 1;
			RicochetDistance += 250.f;
			ImprovedRicochetAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::SplitRicochet:
			SpellLifetimeValue += 1.f;
			SplitHomingAngle += 15.f;
			SplitHomingDistance += 300.f;
			HomingMagnitude += 1500.f;
			SplitImprovedAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Burn:
			TargetActivator = &bCanCombust;
			CombustionAmount += 1.f;
			break;
		case ESpellBehaviourUpgrade::Poison:
			TargetActivator = &bPoisonSpreads;
			PoisonCloudAmount += 1.f;
			break;
		default:
			UE_LOG(LogTemp, Warning, TEXT("Stat Chosen Does Not Have A Third Tier Or Does Not Exist On '%s's Third Tier"), *GetNameSafe(GetOwner()));
			break;
		}
		
		if (TargetActivator != nullptr)
		{
			*TargetActivator = true;
		}
	}
}

void USpellUpgradeComponent::ApplyStatChange(ASpell* Spell)
{
	if (!Spell) return;

	if (Spell->HasAuthority())
	{
		Spell->SetSpellSpeed(SpellSpeedValue);
		Spell->SetLifetime(SpellLifetimeValue);
		Spell->SetCanSplit(bCanSplit);
		Spell->SetSplitsHome(bSplitsHome);
		Spell->SetLifetime(SpellLifetimeValue);
		Spell->SetRicochetDistance(RicochetDistance);
		
		if (bStrongerKnockback)
		{
			Spell->SetKnockback(KnockbackModifiedForce, KnockbackModifiedUp);
		}
		
		if (bGreaterWaterExplosion)
		{
			Spell->GetAOE()->SetExplosionRadius(WaterExplosionRadius);
			Spell->SetExplosionParticles(SelectedSystem);
		}
		
		if (bGivesPlayersShield)
		{
			Spell->SetBlockAmount(ShieldHealth);
		}
		
		if (bFireExplosion)
		{
			Spell->GetAOE()->SetExplosionRadius(FireExplosionRadius);
			Spell->SetExplosionParticles(SelectedSystem);
		}
	}

	if (UProjectileMovementComponent* Move = Spell->GetMovement())
	{
		Move->InitialSpeed = SpellSpeedValue;
		Move->MaxSpeed = SpellSpeedValue;
		Move->bShouldBounce = bCanBounce;

		if (bCanBounce)
		{
			Move->ProjectileGravityScale = GravityScale;
			Move->Bounciness = Bounciness;
			Move->Friction = Friction;
		}

		Move->bIsHomingProjectile = bCanHome;
		if (bCanHome)
		{
			Move->HomingAccelerationMagnitude = HomingMagnitude;
			Spell->SetHomingAngle(HomingAngle);
			Spell->SetHomingDistance(HomingDistance);
		}
		else
		{
			Move->HomingTargetComponent = nullptr;
		}

		if (!Move->Velocity.IsNearlyZero())
		{
			Move->Velocity = Move->Velocity.GetSafeNormal() * SpellSpeedValue;
		}
		Move->UpdateComponentVelocity();
	}
}

void USpellUpgradeComponent::OnRep_Bounce()
{
}

void USpellUpgradeComponent::OnRep_Piercing()
{
}

void USpellUpgradeComponent::OnRep_Homing()
{
}

void USpellUpgradeComponent::OnRep_Split()
{
}

void USpellUpgradeComponent::OnRep_Ricochet()
{
}

void USpellUpgradeComponent::OnRep_Knockback()
{
}

void USpellUpgradeComponent::OnRep_Water()
{
}

void USpellUpgradeComponent::OnRep_Shield()
{
}

void USpellUpgradeComponent::OnRep_Fire()
{
}

void USpellUpgradeComponent::OnRep_Burn()
{
}

void USpellUpgradeComponent::OnRep_Stopping()
{
}

void USpellUpgradeComponent::OnRep_Poison()
{
}

void USpellUpgradeComponent::OnRep_Skill()
{
}

