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

	if (Collider)
	{
		Collider->SetNotifyRigidBodyCollision(true);
		Collider->OnComponentHit.AddDynamic(this, &ASpell::OnHit);
		Collider->OnComponentBeginOverlap.AddDynamic(this, &ASpell::OnOverlap);
		Collider->IgnoreActorWhenMoving(GetInstigator(), true);
	}

	if (SpellUpgrade)
	{
		SaveBaseStats();
		ApplyStatChange();
	}

	if (ParticleSystem)
	{
		ParticleSystem->OnSystemFinished.AddDynamic(this, &ASpell::DestroyAfterParticles);
		ParticleSystem->SetNiagaraVariableFloat("User_Lifetime", Lifetime);
	}

	if (Movement)
	{
		Movement->InitialSpeed = SpellSpeed;
		Movement->MaxSpeed = SpellMaxSpeed;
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
			
			PreHitVelocity = Movement ? Movement->Velocity : FVector::ZeroVector;
		}

		if (USpellUpgradeComponent* PlayerSpellUpgrade = Player->GetSpellUpgradeComponent())
		{
			PlayerSpellUpgrade->ApplyStatChange(this);
		}
	}

	// Handles the object after its lifetime is over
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
	DoHit(OtherActor, SweepResult);
}

void ASpell::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	DoHit(OtherActor, Hit);
}

void ASpell::DoHit(AActor* HitActor, FHitResult HitInfo)
{
	// Checks that it didn't hit the owner
	if (GetOwner() == HitActor)
	{
		return;
	}
	
	// If we don't want spells to collide
	// if (HitActor->IsA<ASpell>()) return;

	// Create the impact VFX
	if (SpellImpactSystem)
	{
		CreateExplosionParticles(HitInfo);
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
	
	//Creates AOE damage bara om spellen har en AOE komponent :p 
	if (AOEComponent && HitInfo.bBlockingHit)
	{
		AOEComponent->Explode(HitActor);
	}
	
	bool bSpellCanBounce = false;
	bool bSpellCanPierce = false;

	if (IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>())
	{
		if (const USpellUpgradeComponent* PlayerSpellUpgrade = Cast<AMyCharacter>(GetOwner())->GetSpellUpgradeComponent())
		{
			bSpellCanBounce = PlayerSpellUpgrade->bCanBounce;
			bSpellCanPierce = PlayerSpellUpgrade->bCanPierce && IsValid(HitActor) && HitActor->IsA<ABaseEnemy>();

			if (PlayerSpellUpgrade->bDamagePerBounce)
			{
				DamageAmount = DamageAmount * PlayerSpellUpgrade->DamageBounceModifier;
			}

			if (bSpellCanPierce && PiercedAmount < PlayerSpellUpgrade->PierceAmount)
			{
				PiercedAmount++;
				if (Collider)
				{
					Collider->IgnoreActorWhenMoving(HitActor, true);
				}
			}
			else
			{
				bSpellCanPierce = false;
			}
		}
	}

	// Restore velocity when piercing without bouncing so movement isn't killed by the hit
	if (bSpellCanPierce && !bSpellCanBounce && Movement)
	{
		Movement->Velocity = PreHitVelocity;
	}

	if (!bSpellCanBounce && !bSpellCanPierce)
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
	Lifetime = FMath::Max(0.1f, SpellUpgrade->BaseSpellLifetime * SpellUpgrade->SpellLifetimeModifier);

	const float NewSpeed = FMath::Max(0.f, SpellUpgrade->BaseSpellSpeed * SpellUpgrade->SpellSpeedModifier);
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