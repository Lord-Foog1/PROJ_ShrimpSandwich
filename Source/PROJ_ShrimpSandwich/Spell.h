// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MagicType.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"
#include "Spell.generated.h"

class UNiagaraSystem;
class UProjectileMovementComponent;
class UAoeEffectComponent;

UCLASS()
class PROJ_SHRIMPSANDWICH_API ASpell : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ASpell();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION()
	void OnRep_Split();
	
	UFUNCTION()
	void OnRep_Ricochet();
	
	UFUNCTION()
	void OnRep_Knockback();
	
	UFUNCTION()
	void OnRep_VFX();

#pragma region GETTER_SETTER
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetDamageAmount(const float NewDamageAmount) { DamageAmount = NewDamageAmount; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	float GetDamageAmount() { return DamageAmount; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetSpellSpeed(float NewSpellSpeed) { SpellSpeed = NewSpellSpeed; SpellMaxSpeed = NewSpellSpeed; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	float GetSpellSpeed() { return SpellSpeed; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	UProjectileMovementComponent* GetMovement() const { return Movement; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	UAoeEffectComponent* GetAOE() const { return AOEComponent; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetLifetime(const float NewLifetime) { Lifetime = NewLifetime; }

	UFUNCTION(BlueprintCallable, Category = "Spell")
	float GetLifetime() const { return Lifetime; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetHomingAngle(float NewHomingAngle) { ConeHalfAngle = NewHomingAngle; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetHomingDistance(float NewHomingDistance) { ConeDistance = NewHomingDistance; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetCanSplit(bool isCanSplit) { bSpellSplits = isCanSplit; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetSplitsHome(bool Homes);
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetActorSplitFrom(AActor* NewActorSplitFrom);
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void AddRicochetAmount(int PrevAmount) { TimesRicocheted = PrevAmount; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetRicochetDistance(float Distance) { RicochetCollisionDistance = Distance; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetRicochetSpeed(float NewSpeed) { RicochetSpellSpeed = NewSpeed; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetKnockback(float Force, float Up) { KnockbackForce = Force; KnockbackUp = Up; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetBlockAmount(float NewBlockAmount) { BlockAmount = NewBlockAmount; }
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void SetExplosionParticles(UNiagaraSystem* NewSystem) { SpellImpactSystem = NewSystem; }

#pragma endregion GETTER_SETTER	

	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	
	UFUNCTION()
	void OnProjectileBounce(const FHitResult& HitResult, const FVector& ImpactPoint);
	
	UFUNCTION(BlueprintCallable, Category = "Spell")
	void DoHit(AActor* HitActor, FHitResult HitInfo);
	
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(Blueprintable, Category = "Spell")
	void OnPierce(AActor* PiercedActor, FHitResult HitInfo);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Audio")
	void OnExpired();
	
	UFUNCTION(Blueprintable, Category = "Spell")
	void Dissipate() const;
	
	UFUNCTION()
	void DealDamage(AActor* DamagedActor);
	
	UFUNCTION()
	void CreateExplosionParticles(FHitResult Hit);
	
	UFUNCTION()
	void DestroyAfterParticles(class UNiagaraComponent* PSystem);
	
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void ApplyStatChange();
	
	UFUNCTION()
	void SaveBaseStats() const;
	
	UFUNCTION()
	void ConsumeSpell(AActor* HitActor, const FHitResult& HitInfo, bool bSpawnImpactVFX = true, bool bSpawnPuddle = false);
	
	UFUNCTION(BlueprintCallable, Category = "Collision", Meta = (bIgnoreSelf = "true", WorldContext = "WorldContextObject", AutoCreateRefTerm = "ActorsToIgnore", DisplayName = "Multi Cone Trace By Channel", AdvancedDisplay = "TraceColor, TraceHitColor, DrawTime", Keywords = "sweep"))
	static bool ConeTraceMulti(const UObject* WorldContextObject, const FVector Start, const FRotator Direction, float ConeHeight, float ConeHalfAngle, ETraceTypeQuery TraceChannel, bool bTraceComplex, const TArray<AActor*>& ActorsToIgnore, EDrawDebugTrace::Type DrawDebugType, TArray<FHitResult>& OutHits, bool bIgnoreSelf, FLinearColor TraceColor = FLinearColor::Red, FLinearColor TraceHitColor = FLinearColor::Green, float DrawTime = 5.0f);
	
	UFUNCTION()
	void FindClosestHomingTarget();
	
	UFUNCTION()
	AActor* FindClosestRicochetTarget(AActor* HitActor);
	
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_SpawnImpactEffects(const FVector_NetQuantize& ImpactPoint, const FVector_NetQuantizeNormal& ImpactNormal);
	
	UFUNCTION()
	bool IsShooter(const AActor* Actor) const;
	
private:
	
#pragma region STATS	
	UPROPERTY(Replicated, EditAnywhere, Category = "Spell", meta = (ClampMin = 0, UIMin = 0, AllowPrivateAccess), BlueprintReadWrite)
	float DamageAmount = 25;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Spell", meta = (ClampMin = 0, UIMin = 0, AllowPrivateAccess), BlueprintReadWrite)
	float SpellSpeed = 1400;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Spell", meta = (ClampMin = 0, UIMin = 0, AllowPrivateAccess), BlueprintReadWrite)
	float SpellMaxSpeed = 1400;
	
	UPROPERTY(EditAnywhere, Category = "Spell", meta = (AllowPrivateAccess), BlueprintReadWrite)
	EMagicType SpellType;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Spell", meta = (AllowPrivateAccess, ClampMin = 0.1f, UIMin = 0.1f), BlueprintReadWrite)
	float Lifetime = 1.5f;
	
#pragma region PIERCE
	
	UPROPERTY(VisibleAnywhere, Category = "Spell|Pierce", meta = (AllowPrivateAccess), BlueprintReadWrite)
	int PiercedAmount = 0;
	
#pragma endregion PIERCE
	
#pragma region BOUNCE	
	
	UPROPERTY(VisibleAnywhere, Category = "Spell|Bounce", meta = (AllowPrivateAccess), BlueprintReadWrite)
	int BouncedAmount = 0;
	
#pragma endregion BOUNCE
	
#pragma region HOMING	
	
	UPROPERTY(EditAnywhere, Category = "Spell|Homing", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float ConeHalfAngle = 15.0f;
	
	UPROPERTY(EditAnywhere, Category = "Spell|Homing", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float ConeDistance = 500.f;
	
#pragma endregion HOMING
	
#pragma region SPLIT	
	
	UPROPERTY(EditAnywhere, Category = "Spell|Split", meta = (AllowPrivateAccess), BlueprintReadWrite)
	int SplitAmount = 5;
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, VisibleAnywhere, Category = "Spell|Split", meta = (AllowPrivateAccess), BlueprintReadWrite)
	bool bSpellSplits = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Split, VisibleAnywhere, Category = "Spell|Split", meta = (AllowPrivateAccess), BlueprintReadWrite)
	bool bSplitsHomes = false;

	UPROPERTY(EditAnywhere, Category = "Spell|Split")
	TSubclassOf<ASpell> SpellToSplit = nullptr;
	
	UPROPERTY()
	AActor* ActorSplitFrom = nullptr;
	
	UPROPERTY()
	FRotator Rotation = FRotator(0.0f, 0.0f, 0.0f);
	
#pragma endregion SPLIT
	
#pragma region RICOCHET
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, VisibleAnywhere, Category = "Spell|Ricochet", meta = (AllowPrivateAccess), BlueprintReadWrite)
	int TimesRicocheted = 0;
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, VisibleAnywhere, Category = "Spell|Ricochet", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float RicochetCollisionDistance = 0.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Ricochet, VisibleAnywhere, Category = "Spell|Ricochet", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float RicochetSpellSpeed = 0.f;
	
	UPROPERTY(EditAnywhere, Category = "Spell|Ricochet")
	TSubclassOf<ASpell> SpellToRicochet = nullptr;
	
#pragma endregion RICOCHET
	
#pragma region KNOCKBACK
	
	UPROPERTY(ReplicatedUsing = OnRep_Knockback, VisibleAnywhere, Category = "Spell|Knockback", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float KnockbackForce = 0.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Knockback, VisibleAnywhere, Category = "Spell|Knockback", meta = (AllowPrivateAccess), BlueprintReadWrite)
	float KnockbackUp = 0.f;
	
#pragma endregion KNOCKBACK
	
#pragma region WATER
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spell|Modifiers|Water", meta = (AllowPrivateAccess))
	TSubclassOf<AActor> WaterPuddle;
	
#pragma endregion WATER	
	
#pragma region SHIELD
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Spell|Modifiers|Shield", meta = (AllowPrivateAccess), BlueprintReadWrite)
	int BlockAmount = 0;

#pragma endregion SHIELD	
	
#pragma endregion STATS
	
	TSet<TWeakObjectPtr<AActor>> DamagedActors;
	
	UPROPERTY()
	UNiagaraComponent* ParticleSystem;
	
	UPROPERTY(EditAnywhere, Category = "Spell|VFX", meta = (AllowPrivateAccess), BlueprintReadWrite, ReplicatedUsing = OnRep_VFX)
	UNiagaraSystem* SpellImpactSystem;
	
	UPROPERTY(EditAnywhere, Category = "Spell|VFX", meta = (AllowPrivateAccess), BlueprintReadWrite)
	UNiagaraSystem* SpellDissipateSystem;
	
	UPROPERTY(EditAnywhere, Category = "Spell", meta = (AllowPrivateAccess), BlueprintReadWrite)
	bool bOnlyDamagePlayers = false;
	
	UPROPERTY()
	class USphereComponent* Collider;
	
	UPROPERTY()
	UProjectileMovementComponent* Movement;
	
	UPROPERTY()
	UAoeEffectComponent* AOEComponent;
	
	UPROPERTY()
	USpellUpgradeComponent* SpellUpgrade;
	
	UPROPERTY()
	FTimerHandle HomingTimer;
	
};
