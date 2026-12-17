// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SpellUpgradeComponent.generated.h"


class ASpell;
enum class EUpgradeTier : uint8;
enum class ESpellBehaviourUpgrade : uint8;
enum class EUpgradeModifierType : uint8;
class UNiagaraSystem;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJ_SHRIMPSANDWICH_API USpellUpgradeComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	USpellUpgradeComponent();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void ChangeBehaviour(ESpellBehaviourUpgrade BehaviourType, EUpgradeTier TierOfUpgrade);
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void ApplyStatChange(ASpell* Spell);
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Bounce();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Piercing();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Homing();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Split();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Ricochet();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Knockback();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Water();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Shield();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Fire();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Burn();
	
	UFUNCTION(BlueprintCallable, Category = "Behaviour|Spell")
	void OnRep_Stopping();
	
	UFUNCTION()
	void OnRep_Poison();
	
	UFUNCTION()
	void OnRep_Skill();

#pragma region MODIFIERS
	
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers")
	float SpellDamageModifier = 1.0f;
	
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers")
	float SpellSpeedValue = 1600.f;
	
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers")
	float SpellLifetimeValue = 2.0f;
	
#pragma region WATER_ELEMENT
	
#pragma region BOUNCE
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	bool bCanBounce = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce", meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float Bounciness = 0.6f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce", meta = (ClampMin = 0.f, UIMin = 0.0f))
	float GravityScale = 0.0f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	float Friction = 0.2f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	float MinVelocity = 5.0f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	bool bDamagePerBounce = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	float DamageBounceModifier = 1.0f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Bounce, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Bounce")
	int BounceAmount = 0;
	
#pragma endregion BOUNCE
	
#pragma region WATER_EXPLOSION
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	bool bGreaterWaterExplosion = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	float WaterExplosionRadius = 48.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	bool bWaterPuddle = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	UNiagaraSystem* BigWater = nullptr;
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	UNiagaraSystem* BiggerWater = nullptr;
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Water")
	UNiagaraSystem* BiggestWater = nullptr;
	
#pragma endregion WATER_EXPLOSION
	
#pragma region SHIELD
	
	UPROPERTY(ReplicatedUsing = OnRep_Shield, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Shield")
	bool bGivesPlayersShield = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Shield, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Shield")
	int ShieldHealth = 0;
	
#pragma endregion SHIELD
	
#pragma endregion WATER_ELEMENT
	
#pragma region NATURE_ELEMENT	
	
#pragma region HOMING
	
	UPROPERTY(ReplicatedUsing = OnRep_Homing, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Homing")
	bool bCanHome = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Homing, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Homing")
	float HomingMagnitude = 0.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Homing, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Homing")
	float HomingAngle = 15.0f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Homing, EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Homing")
	float HomingDistance = 500.0f;

#pragma endregion HOMING
	
#pragma region STOPPING
	
	UPROPERTY(ReplicatedUsing = OnRep_Stopping, VisibleAnywhere, Category = "Spell|Modifiers|Slowness")
	bool bGreaterStopping = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Stopping, VisibleAnywhere, Category = "Spell|Modifiers|Slowness")
	float StoppingTime = 2.f;
	
#pragma endregion STOPPING
	
#pragma region POISON
	
	UPROPERTY(ReplicatedUsing = OnRep_Poison, VisibleAnywhere, Category = "Spell|Modifiers|Poison")
	bool bCanPoison = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Poison, VisibleAnywhere, Category = "Spell|Modifiers|Poison")
	float PoisonDamage = 4.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Poison, VisibleAnywhere, Category = "Spell|Modifiers|Poison")
	bool bPoisonSpreads = false;
	
#pragma endregion POISON
	
#pragma endregion NATURE_ELEMENT
	
#pragma region FIRE_ELEMENT	
	
#pragma region SPLIT_RICOCHET
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, BlueprintReadWrite, Category = "Spell|Modifiers|Split")
	bool bCanSplit = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, BlueprintReadWrite, Category = "Spell|Modifiers|Split")
	bool bSplitsHome = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, VisibleAnywhere, Category = "Spell|Split", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float SplitHomingAngle = 15.0f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, VisibleAnywhere, Category = "Spell|Split", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float SplitHomingDistance = 500.f;
	
#pragma endregion SPLIT_RICOCHET
	
#pragma region FIRE_EXPLOSION
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	bool bFireExplosion = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	bool bHeatWave = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	float FireExplosionRadius = 48.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	UNiagaraSystem* BigFire;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	UNiagaraSystem* BiggerFire;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, EditAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	UNiagaraSystem* BiggestFire;
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Fire")
	UNiagaraSystem* SelectedSystem = nullptr;
	
#pragma endregion FIRE_EXPLOSION
	
#pragma region BURNING
	
	UPROPERTY(ReplicatedUsing = OnRep_Burn, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Burn")
	bool bGreaterBurn = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Burn, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Burn")
	float BurnDuration = 3.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Burn, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Burn")
	float BurnDamage = 3.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Burn, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Burn")
	bool bCanCombust = false;
	
#pragma endregion BURNING
	
#pragma endregion FIRE_ELEMENT
	
#pragma region AIR_ELEMENT	
	
#pragma region RICOCHET
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, BlueprintReadWrite, Category = "Spell|Modifers|Ricochet")
	bool bCanRicochet = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, BlueprintReadWrite, Category = "Spell|Modifers|Ricochet")
	int RicochetAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, BlueprintReadWrite, Category = "Spell|Modifers|Ricochet")
	float RicochetDistance = 750.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, BlueprintReadWrite, Category = "Spell|Modifers|Ricochet")
	float RicochetSpeed = 1600.f;
	
#pragma endregion RICOCHET
	
#pragma region PIERCE
	
	UPROPERTY(ReplicatedUsing = OnRep_Piercing, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Piercing")
	bool bCanPierce = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Piercing, VisibleAnywhere, BlueprintReadWrite, Category = "Spell|Modifers|Piercing")
	int PierceAmount = 0;
	
#pragma endregion PIERCE
	
#pragma region KNOCKBACK

	UPROPERTY(ReplicatedUsing = OnRep_Knockback, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Knockback")
	bool bStrongerKnockback = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Knockback, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Knockback")
	float KnockbackModifiedForce = 800.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Knockback, VisibleAnywhere, BlueprintReadOnly, Category = "Spell|Modifiers|Knockback")
	float KnockbackModifiedUp = 300.f;
	
#pragma endregion KNOCKBACK
	
#pragma endregion AIR_ELEMENT
	
#pragma endregion MODIFIERS	
	
#pragma region BASE_STATS
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Spell")
	float BaseSpellDamage;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Spell")
	float BaseSpellSpeed;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Spell")
	float BaseSpellLifetime;
	
#pragma region BOUNCE
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	bool bBaseCanBounce;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	bool bBaseDamagePerBounce;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	float BaseDamageBounceModifier;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	float BaseBounciness;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	float BaseGravityScale;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	float BaseFriction;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Bounce")
	float BaseMinVelocity;

#pragma endregion BOUNCE
	
#pragma region HOMING
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Homing")
	bool bBaseCanHome;
	
#pragma endregion HOMING
	
#pragma region RICOCHET
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Ricochet")
	bool bBaseCanRicochet;
	
#pragma endregion RICOCHET
	
#pragma region PIERCING
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Piercing")
	bool bBaseCanPierce;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Base Stats|Piercing")
	int BasePierceAmount;
	
#pragma endregion PIERCING
	
#pragma region AFTER_EFFECT
	
#pragma endregion AFTER_EFFECT	
	
#pragma endregion BASE_STATS	
	
#pragma region SKILL_UPGRADES_AMOUNT
	
#pragma region FIRE	
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float FireExplosionRadiusAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float HeatWaveAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SplitAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SplitRicochetAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SplitImprovedAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float BurnDurationAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float BurnEffectAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float CombustionAmount = 0;

#pragma endregion FIRE
	
#pragma region WATER
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ShieldAmount = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float WaterExplosionAmount = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float PuddleAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float BounceAbilityAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ExtraBounceAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float BounceDamageAmount = 0;
	
#pragma endregion WATER
	
#pragma region WIND
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float KnockbackAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float PiercingAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float RicochetBoughtAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ImprovedPiercingAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ImprovedRicochetAmount = 0;
	
#pragma endregion WIND
	
#pragma region NATURE
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float StopAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float HomingAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ImprovedHomingAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float PoisonAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ImprovedPoisonAmount = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Skill, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float PoisonCloudAmount = 0;
	
#pragma endregion NATURE	
	
#pragma endregion SKILL_UPGRADES_AMOUNT
};
