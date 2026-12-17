 // Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BaseEnemy.generated.h"

class UNiagaraSystem;
class UStatusEffectComponent;
class ABaseEnemy;
class AMyCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDied, ABaseEnemy*, DeadEnemy);

UCLASS(Abstract)
class PROJ_SHRIMPSANDWICH_API ABaseEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABaseEnemy();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,AController* EventInstigator, 
		AActor* DamageCauser) override;  

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsDead() const { return bIsDead; }
	
	UFUNCTION(BlueprintPure, Category = "Enemy")
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	
	UFUNCTION(BlueprintPure, Category = "Enemy") 
	float GetAttackDamage() const { return AttackDamage; }
	
	UPROPERTY(BlueprintAssignable, Category = "Enemy")
	FOnEnemyDied OnEnemyDied;
	
	//Ändrar livet efter spawn (bara server), Big slime: 3x liv, rebound Big slime: lägre HealthPercent
	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void SetHealthScale(float MaxHealthMultiplier, float HealthPercent = 1.f);

	UPROPERTY(BlueprintReadOnly, Category = "Enemy|AI")
		AMyCharacter* LastDamager = nullptr;
		
	UPROPERTY(BlueprintReadOnly, Category = "Enemy|AI")
	float LastDamagedTime = -1000.f;
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	//Om fienden försvinner utan att ha dött så räknas den som död ändå
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Stats")
	float MaxHealth = 50.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Stats")
	float AttackDamage = 10.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Stats")
	float CorpseLifeSpan = 0.2f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Enemy")
	float Health = 0.f; 
	
	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "Enemy")
	bool bIsDead = false;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Enemy|Combustion")
	float CombustionSphereRadius = 256.f;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Enemy|Combustion")
	float CombustionDamage = 15.f;
	
	UFUNCTION()
	void OnRep_Health();
	
	UFUNCTION()
	void OnRep_IsDead();
	
	void Die();
	
	void Combust();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnHealthChanged(float NewHealth, float InMaxHealth);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnDeath();
	
	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess))
	UStatusEffectComponent* StatusEffectComponent;
	
	UPROPERTY()
	UNiagaraSystem* CombustionSystem;
};
	
