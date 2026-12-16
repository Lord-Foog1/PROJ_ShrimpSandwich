// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseEnemy.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "CrystalShieldComponent.h"
#include "MyCharacter.h"
#include "MyGameState.h"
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
	
	//Minns vilken spelare som skadade och när ( ingen instigator (moln traps = hoppar över)
	if (EventInstigator)
	{
		if (AMyCharacter* Player = Cast<AMyCharacter>(EventInstigator->GetPawn()))
		{
			LastDamager = Player;
			LastDamagedTime = GetWorld()->GetTimeSeconds();
		}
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
	
	const bool bShouldCombust = (StatusEffectComponent != nullptr) && StatusEffectComponent->IsBurning() && StatusEffectComponent->CanCombust();
	
	bIsDead = true;
	OnRep_IsDead(); 
	
	Cast<AMyGameState>(GetWorld()->GetGameState())->RoundManager->RegisterEnemyDeath();
	
	//Säg till alla som lyssnar att enemyn dog (spawner, bigslime)
	OnEnemyDied.Broadcast(this);
	
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Dead"));
		}
	}
	
	if (bShouldCombust)
	{
		Combust();
	}
	
	SetLifeSpan(CorpseLifeSpan);
}

void ABaseEnemy::Combust()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetActorLocation();

	if (CombustionSystem)
	{
		// TODO: Spawn Combustion Particles at Origin
	}

#if WITH_EDITOR	
	DrawDebugSphere(
		World,
		Origin,
		CombustionSphereRadius,
		16,
		FColor::Green,
		false,
		3.f
	);
#endif

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombustSweep), false);
	QueryParams.AddIgnoredActor(this);

	TArray<FHitResult> HitResults;
	if (World->SweepMultiByChannel(
			HitResults,
			Origin,
			Origin,
			GetActorQuat(),
			ECC_GameTraceChannel4,
			FCollisionShape::MakeSphere(CombustionSphereRadius),
			QueryParams))
	{
		TSet<AActor*> CombustDamagedActors;

		for (const FHitResult& Hit : HitResults)
		{
			AActor* HitActor = Hit.GetActor();
			if (!IsValid(HitActor) || HitActor == this || CombustDamagedActors.Contains(HitActor))
			{
				continue;
			}

			if (const ABaseEnemy* HitEnemy = Cast<ABaseEnemy>(HitActor))
			{
				if (HitEnemy->IsDead())
				{
					continue;
				}
			}
			else if (!HitActor->IsA<AMyCharacter>())
			{
				continue;
			}

			CombustDamagedActors.Add(HitActor);
			UGameplayStatics::ApplyDamage(
				HitActor,
				CombustionDamage,
				GetInstigatorController(),
				this,
				nullptr
			);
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

