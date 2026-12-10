// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseEnemy.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "CrystalShieldComponent.h"
#include "StatusEffectComponent.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
ABaseEnemy::ABaseEnemy()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	bReplicates = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned; 

}

// Called when the game starts or when spawned
void ABaseEnemy::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority())
	{
		Health = MaxHealth;
		OnRep_Health();
	}
	
	StatusEffectComponent = GetComponentByClass<UStatusEffectComponent>();
}

//Körs precis innan fienden försvinner, dog den aldrig (t.ex ramlade ur banan)? Säg till spawnern ändå
void ABaseEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && !bIsDead && EndPlayReason == EEndPlayReason::Destroyed)
	{
		bIsDead = true;
		OnEnemyDied.Broadcast(this);
	}
	
	Super::EndPlay(EndPlayReason);
}

void ABaseEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ABaseEnemy, Health);
	DOREPLIFETIME(ABaseEnemy, bIsDead);
	DOREPLIFETIME(ABaseEnemy, MaxHealth);
}

float ABaseEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, 
	AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead )
	{
		return 0.f; 
	}
	
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}
	
	//Crystal Shield: har fienden en shield så tar den skada först
	float DamageToHealth = ActualDamage;
	if (UCrystalShieldComponent* Shield = FindComponentByClass<UCrystalShieldComponent>())
	{
		DamageToHealth = Shield->AbsorbDamage(ActualDamage);
	}
	
	// Shield tog allt = livet blir inte påverkad 
	if (DamageToHealth <= 0.f)
	{
		return ActualDamage;
	}
	
	Health = FMath::Clamp(Health - DamageToHealth, 0.f, MaxHealth);
	OnRep_Health();
	
	if (Health <= 0.f)
	{
		Die();
	}
	return ActualDamage;
}

void ABaseEnemy::Die()
{
	if (!HasAuthority() || bIsDead )
	{
		return; 
	}
	UE_LOG(LogTemp, Warning, TEXT("1"))
	
	if (StatusEffectComponent->IsBurning())
	{
		UE_LOG(LogTemp, Warning, TEXT("2"))
		
		Combust();
	}
	
	UE_LOG(LogTemp, Warning, TEXT("3"))
	
	bIsDead = true;
	OnRep_IsDead(); 
	
	//Säg till alla som lyssnar att enemyn dog (spawner, bigslime)
	OnEnemyDied.Broadcast(this);
	
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Dead"));
		}
	}
	
	SetLifeSpan(CorpseLifeSpan);
}

void ABaseEnemy::Combust()
{
	if (CombustionSystem)
	{
		// TODO: Spawn Combustion Particles
	}
	
	TArray<FHitResult> HitResults;
	
	if (GetWorld()->SweepMultiByChannel(
		HitResults, 
		GetOwner()->GetActorLocation(), 
		GetOwner()->GetActorLocation(), 
		GetActorRotation().Quaternion(), 
		ECC_Pawn, 
		FCollisionShape::MakeSphere(CombustionSphereRadius)))
	{
		TSet<AActor*> WaveDamagedActors;

		for (const FHitResult& Hit : HitResults)
		{
			AActor* HitActor = Hit.GetActor();
			if (HitActor && HitActor->IsA<ABaseEnemy>() && !WaveDamagedActors.Contains(HitActor))
			{
				WaveDamagedActors.Add(HitActor);
				UGameplayStatics::ApplyDamage(HitActor, CombustionDamage, GetInstigatorController(), this, nullptr);
			}
		}
	}
}

void ABaseEnemy::OnRep_Health()
{
	OnHealthChanged(Health, MaxHealth);
}

void ABaseEnemy::OnRep_IsDead()
{
	if (!bIsDead)
	{
		return;
	}
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	
	OnDeath();
}

//Ändrar max liv och nuvarande liv (bara server), Används av Big slime
void ABaseEnemy::SetHealthScale(float MaxHealthMultiplier, float HealthPercent)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}
	
	MaxHealth = MaxHealth * FMath::Max(MaxHealthMultiplier, 0.01f);
	Health = MaxHealth * FMath::Clamp(HealthPercent, 0.01f, 1.f);
	OnRep_Health();
}

