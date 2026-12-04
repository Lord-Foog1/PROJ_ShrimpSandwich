// Fill out your copyright notice in the Description page of Project Settings.


#include "Spell.h"

#include "AoeEffectComponent.h"
#include "BaseEnemy.h"
#include "StatusEffectComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "SpellUpgradeComponent.h"
#include "Net/UnrealNetwork.h"
#include "Slate/SGameLayerManager.h"

// Sets default values
ASpell::ASpell()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ASpell::BeginPlay()
{
	Super::BeginPlay();
	
	ParticleSystem = GetComponentByClass<UNiagaraComponent>();
	Collider = GetComponentByClass<USphereComponent>();
	Movement = GetComponentByClass<UProjectileMovementComponent>();
	AOEComponent = GetComponentByClass<UAoeEffectComponent>();
	SpellUpgrade = GetComponentByClass<USpellUpgradeComponent>();
	
	const AMyCharacter* PlayerOwner = Cast<AMyCharacter>(GetOwner());
	const USpellUpgradeComponent* PlayerUpgrade = PlayerOwner ? PlayerOwner->GetSpellUpgradeComponent() : nullptr;

	if (Collider)
	{
		Collider->SetNotifyRigidBodyCollision(true);
		Collider->IgnoreActorWhenMoving(GetInstigator(), true);

		Collider->OnComponentHit.AddDynamic(this, &ASpell::OnHit);

		if (PlayerUpgrade && PlayerUpgrade->bCanPierce)
		{
			Collider->SetGenerateOverlapEvents(true);
			Collider->OnComponentBeginOverlap.AddDynamic(this, &ASpell::OnOverlap);
		}
	}

	if (SpellUpgrade)
	{
		SaveBaseStats();
		ApplyStatChange();
	}

	if (IsValid(ParticleSystem))
	{
		ParticleSystem->OnSystemFinished.AddDynamic(this, &ASpell::DestroyAfterParticles);
		ParticleSystem->SetNiagaraVariableFloat("User_Lifetime", Lifetime);
	}

	if (Movement)
	{
		Movement->InitialSpeed = SpellSpeed;
		Movement->MaxSpeed = SpellMaxSpeed;
		
		if (PlayerUpgrade && PlayerUpgrade->bCanBounce)
		{
			Movement->OnProjectileBounce.AddDynamic(this, &ASpell::OnProjectileBounce);
		}
	}

	if (IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>())
	{
		const AMyCharacter* Player = Cast<AMyCharacter>(GetOwner());

		if (GetOwner()->HasAuthority())
		{
			DamageAmount = Player->GetSpellDamage();
			Lifetime = Player->GetSpellLifetime();
			SpellSpeed = Player->GetSpellSpeed();
			SpellMaxSpeed = Player->GetSpellSpeed();

			if (Movement)
			{
				Movement->InitialSpeed = SpellSpeed;
				Movement->MaxSpeed = SpellMaxSpeed;
				Movement->UpdateComponentVelocity();
			}
		}

		if (USpellUpgradeComponent* PlayerSpellUpgrade = Player->GetSpellUpgradeComponent())
		{
			PlayerSpellUpgrade->ApplyStatChange(this);
		}
	}

	// Set Niagara lifetime and expiration timer AFTER upgrades have modified Lifetime
	if (IsValid(ParticleSystem))
	{
		ParticleSystem->OnSystemFinished.AddDynamic(this, &ASpell::DestroyAfterParticles);
		ParticleSystem->SetNiagaraVariableFloat("User_Lifetime", Lifetime);
	}

	FTimerHandle ParticleTimerHandle;
	TWeakObjectPtr<ASpell> WeakThis = this;
	TWeakObjectPtr<UNiagaraComponent> WeakParticleSystem = ParticleSystem;
	TWeakObjectPtr<USphereComponent> WeakCollider = Collider;
	TWeakObjectPtr<UProjectileMovementComponent> WeakMovement = Movement;
	GetWorldTimerManager().SetTimer(
		ParticleTimerHandle,
		[WeakThis, WeakParticleSystem, WeakCollider, WeakMovement]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->OnExpired();
			}
			if (WeakParticleSystem.IsValid())
			{
				WeakParticleSystem->Deactivate();
			}
			if (WeakCollider.IsValid())
			{
				WeakCollider->Deactivate();
			}
			if (WeakMovement.IsValid())
			{
				WeakMovement->Deactivate();
			}
		},
		Lifetime,
		false
	);
}

// Called every frame
void ASpell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ASpell::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ASpell, Lifetime);
	DOREPLIFETIME(ASpell, DamageAmount);
	DOREPLIFETIME(ASpell, SpellSpeed);
	DOREPLIFETIME(ASpell, SpellMaxSpeed);
}

void ASpell::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor) || GetOwner() == OtherActor || OtherActor == GetInstigator())
	{
		return;
	}

	if (!OtherActor->IsA<ABaseEnemy>())
	{
		// Only consume if the sweep actually blocked or hit blocking world geometry
		if (SweepResult.bBlockingHit || (OtherComp && OtherComp->GetCollisionObjectType() == ECC_WorldStatic))
		{
			ConsumeSpell(OtherActor, SweepResult, true);
		}
		return;
	}

	OnPierce(OtherActor, SweepResult);
}

void ASpell::OnPierce(AActor* PiercedActor, FHitResult HitInfo)
{
	if (!IsValid(PiercedActor) || GetOwner() == PiercedActor)
	{
		return;
	}

	if (!PiercedActor->IsA<ABaseEnemy>())
	{
		ConsumeSpell(PiercedActor, HitInfo, true);
		return;
	}

	AMyCharacter* PlayerOwner = Cast<AMyCharacter>(GetOwner());
	USpellUpgradeComponent* PlayerSpellUpgrade = PlayerOwner ? PlayerOwner->GetSpellUpgradeComponent() : nullptr;

	if (!PlayerSpellUpgrade || !PlayerSpellUpgrade->bCanPierce)
	{
		DoHit(PiercedActor, HitInfo);
		return;
	}

	// Prevent firing twice on the same enemy if both Hit and Overlap trigger
	if (DamagedActors.Contains(PiercedActor))
	{
		return;
	}
	DamagedActors.Add(PiercedActor);

	if (Collider)
	{
		Collider->IgnoreActorWhenMoving(PiercedActor, true);
		if (UPrimitiveComponent* EnemyPrim = Cast<UPrimitiveComponent>(PiercedActor->GetRootComponent()))
		{
			EnemyPrim->IgnoreActorWhenMoving(this, true);
		}
	}

	PiercedAmount++;
	const bool bStopPierce = PiercedAmount > PlayerSpellUpgrade->PierceAmount;

	const bool bCanDamage = !bOnlyDamagePlayers || PiercedActor->IsA<AMyCharacter>();
	if (HasAuthority() && bCanDamage)
	{
		DealDamage(PiercedActor);

		if (!(PiercedActor->IsA<AMyCharacter>() && PlayerOwner))
		{
			if (UStatusEffectComponent* Status = PiercedActor->FindComponentByClass<UStatusEffectComponent>())
			{
				Status->ApplyElementEffect(SpellType, GetInstigatorController(), this);
			}
		}
	}

	if (bStopPierce)
	{
		ConsumeSpell(PiercedActor, HitInfo, true);
	}
}

void ASpell::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                   FVector NormalImpulse, const FHitResult& Hit)
{
	if (IsValid(OtherActor) && OtherActor->IsA<ABaseEnemy>())
	{
		if (const AMyCharacter* PlayerOwner = Cast<AMyCharacter>(GetOwner()))
		{
			if (const USpellUpgradeComponent* Upgrade = PlayerOwner->GetSpellUpgradeComponent())
			{
				if (Upgrade->bCanPierce)
				{
					return;
				}
			}
		}
	}

	DoHit(OtherActor, Hit);
}

void ASpell::OnProjectileBounce(const FHitResult& HitResult, const FVector& ImpactPoint)
{
	BouncedAmount += 1;
}

void ASpell::DoHit(AActor* HitActor, FHitResult HitInfo)
{
	// Checks that it didn't hit the owner
	if (GetOwner() == HitActor)
	{
		return;
	}
	
	const bool bIsEnemy = HitActor && HitActor->IsA<ABaseEnemy>();
	const bool bIsPlayerSpell = IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>();

	if (bIsPlayerSpell && !bIsEnemy && !Movement->bShouldBounce)
	{
		ConsumeSpell(HitActor, HitInfo, true);
		return;
	}
	
	// Damage hit actor if possible
	//EnemySPells skadar bara spelare, så slime inte skadar varandra
	const bool bCanDamage = !bOnlyDamagePlayers || (HitActor && HitActor->IsA<AMyCharacter>());
	
	if (IsValid(HitActor) && HasAuthority() && bCanDamage)
	{
		DealDamage(HitActor);
		
		if (!(HitActor->IsA<AMyCharacter>() && GetOwner()->IsA<AMyCharacter>()))
		{
			//ElementEffekt (eld, vatten, natur, vind) om målet kan ta emot effekter
			if (UStatusEffectComponent* Status = HitActor->FindComponentByClass<UStatusEffectComponent>())
			{
				Status->ApplyElementEffect(SpellType, GetInstigatorController(), this);
			}
		}
	}
	
	bool bSpellCanBounce = false;

	if (IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>())
	{
		if (const USpellUpgradeComponent* PlayerSpellUpgrade = Cast<AMyCharacter>(GetOwner())->GetSpellUpgradeComponent())
		{
			bSpellCanBounce = PlayerSpellUpgrade->bCanBounce;

			if (PlayerSpellUpgrade->bDamagePerBounce)
			{
				DamageAmount = DamageAmount * PlayerSpellUpgrade->DamageBounceModifier;
			}
			
			if (PlayerSpellUpgrade->bCanBounce && PlayerSpellUpgrade->BounceAmount <= BouncedAmount)
			{
				bSpellCanBounce = false;
			}
		}
	}

	// Create the impact VFX
	if (SpellImpactSystem && !bSpellCanBounce)
	{
		CreateExplosionParticles(HitInfo);
	}
	
	//Creates AOE damage bara om spellen har en AOE komponent :p 
	if (AOEComponent && HitInfo.bBlockingHit && !bSpellCanBounce)
	{
		AOEComponent->Explode(HitActor);
	}
	
	if (!bSpellCanBounce)
	{
		if (ParticleSystem) { ParticleSystem->Deactivate(); }
		if (Collider)
		{
			Collider->Deactivate();
			Collider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (Movement) { Movement->Deactivate(); }
	}
}

void ASpell::DealDamage(AActor* DamagedActor)
{
	if (DamagedActor->IsA<AMyCharacter>() && GetOwner()->IsA<AMyCharacter>()) return;
	
	UGameplayStatics::ApplyDamage(
		DamagedActor,
		DamageAmount,
		GetInstigatorController(),
		this,
		nullptr
		);
}

void ASpell::CreateExplosionParticles(FHitResult Hit)
{
	UNiagaraComponent* SpawnedParticle = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		SpellImpactSystem,
		Hit.ImpactPoint,
		FRotator::ZeroRotator,
		FVector(1.0f, 1.0f, 1.0f),
		true,
		false,
		ENCPoolMethod::None,
		true
		);
		
	if (SpawnedParticle)
	{
		SpawnedParticle->SetRenderCustomDepth(true);
		SpawnedParticle->SetCustomDepthStencilValue(1);
		SpawnedParticle->SetNiagaraVariableVec3(FString(TEXT("User_ImpactNormal")), Hit.ImpactNormal);
		SpawnedParticle->Activate();
	}
}

void ASpell::DestroyAfterParticles(class UNiagaraComponent* PSystem)
{
	this->Destroy();
}

void ASpell::ApplyStatChange()
{
	if (!SpellUpgrade) return;
	
	if (!HasAuthority()) return;
	
	if (!GetOwner()->IsA<AMyCharacter>()) return;

	DamageAmount = FMath::Max(0.f, SpellUpgrade->BaseSpellDamage * SpellUpgrade->SpellDamageModifier);
	Lifetime = FMath::Max(0.1f, SpellUpgrade->SpellLifetimeValue);

	const float NewSpeed = FMath::Max(0.f, SpellUpgrade->SpellSpeedValue);
	SpellSpeed = NewSpeed;
	SpellMaxSpeed = NewSpeed;

	if (Movement)
	{
		Movement->InitialSpeed = SpellSpeed;
		Movement->MaxSpeed = SpellMaxSpeed;
		Movement->UpdateComponentVelocity();
	}

	if (ParticleSystem)
	{
		ParticleSystem->SetNiagaraVariableFloat("User_Lifetime", Lifetime);
	}
}

void ASpell::SaveBaseStats() const
{
	SpellUpgrade->BaseSpellDamage = DamageAmount;
	SpellUpgrade->BaseSpellSpeed = SpellMaxSpeed;
	SpellUpgrade->BaseSpellLifetime = Lifetime;
}

void ASpell::ConsumeSpell(AActor* HitActor, const FHitResult& HitInfo, bool bSpawnImpactVFX)
{
	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->Deactivate();
	}

	if (Collider)
	{
		Collider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Collider->Deactivate();
	}

	if (bSpawnImpactVFX && SpellImpactSystem)
	{
		CreateExplosionParticles(HitInfo);
	}

	if (AOEComponent && IsValid(HitActor))
	{
		AOEComponent->Explode(HitActor);
	}

	if (IsValid(ParticleSystem) && ParticleSystem->IsActive())
	{
		ParticleSystem->Deactivate();
		// Fallback in case OnSystemFinished never fires (e.g., looping or already-finished system)
		SetLifeSpan(0.05f);
	}
	else
	{
		Destroy();
	}
}
