// Fill out your copyright notice in the Description page of Project Settings.


#include "Spell.h"

#include "AoeEffectComponent.h"
#include "BaseEnemy.h"
#include "KismetTraceUtils.h"
#include "StatusEffectComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "SpellUpgradeComponent.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Slate/SGameLayerManager.h"

// Sets default values
ASpell::ASpell()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

}

// Called when the game starts or when spawned
void ASpell::BeginPlay()
{
	Super::BeginPlay();
	
	ParticleSystem = GetComponentByClass<UNiagaraComponent>();
	Collider = GetComponentByClass<USphereComponent>();
	Movement = GetComponentByClass<UProjectileMovementComponent>();
	AOEComponent = GetComponentByClass<UAoeEffectComponent>();
	
	const AMyCharacter* PlayerOwner = IsValid(GetOwner()) ? Cast<AMyCharacter>(GetOwner()) : nullptr;
	const USpellUpgradeComponent* PlayerUpgrade = PlayerOwner ? PlayerOwner->GetSpellUpgradeComponent() : nullptr;
	if (PlayerOwner)
	{
		SpellUpgrade = PlayerOwner->GetSpellUpgradeComponent();
	}
	else
	{
		SpellUpgrade = GetComponentByClass<USpellUpgradeComponent>();
	}

	Rotation = IsValid(GetOwner()) ? GetOwner()->GetActorRotation() : GetActorRotation();
	
	if (SpellUpgrade)
	{
		SaveBaseStats();
		ApplyStatChange();
	}
	
	if (IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>())
	{
		if (GetOwner()->HasAuthority())
		{
			DamageAmount = PlayerOwner->GetSpellDamage();
			Lifetime = PlayerOwner->GetSpellLifetime();
			SpellSpeed = PlayerOwner->GetSpellSpeed();
			SpellMaxSpeed = PlayerOwner->GetSpellSpeed();

			if (Movement)
			{
				Movement->InitialSpeed = SpellSpeed;
				Movement->MaxSpeed = SpellMaxSpeed;
				Movement->UpdateComponentVelocity();
			}
		}

		if (USpellUpgradeComponent* PlayerSpellUpgrade = PlayerOwner->GetSpellUpgradeComponent())
		{
			PlayerSpellUpgrade->ApplyStatChange(this);
		}
	}
	
	if (Collider)
	{
		Collider->SetNotifyRigidBodyCollision(true);
		Collider->IgnoreActorWhenMoving(GetInstigator(), true);
		
		Collider->SetNotifyRigidBodyCollision(true);

		Collider->SetNotifyRigidBodyCollision(true);

		TArray<AActor*> IgnoredActors;
		if (IsValid(GetOwner())) { IgnoredActors.AddUnique(GetOwner()); }
		if (IsValid(GetInstigator())) { IgnoredActors.AddUnique(GetInstigator()); }

		for (AActor* Ignored : IgnoredActors)
		{
			Collider->IgnoreActorWhenMoving(Ignored, true);

			if (UPrimitiveComponent* IgnoredPrim = Cast<UPrimitiveComponent>(Ignored->GetRootComponent()))
			{
				IgnoredPrim->IgnoreActorWhenMoving(this, true);
			}
		}

		Collider->OnComponentHit.AddDynamic(this, &ASpell::OnHit);

		if (PlayerUpgrade && (PlayerUpgrade->bCanPierce || PlayerUpgrade->bCanRicochet))
		{
			Collider->SetGenerateOverlapEvents(true);
			Collider->OnComponentBeginOverlap.AddDynamic(this, &ASpell::OnOverlap);
		}
		
		if (IsValid(ActorSplitFrom))
		{
			Collider->IgnoreActorWhenMoving(ActorSplitFrom, true);
			
			if (UPrimitiveComponent* EnemyPrim = Cast<UPrimitiveComponent>(ActorSplitFrom->GetRootComponent()))
			{
				EnemyPrim->IgnoreActorWhenMoving(this, true);
			}
			
			if (Movement && bSplitsHomes)
			{
				Movement->bIsHomingProjectile = true;
				Movement->HomingAccelerationMagnitude = PlayerUpgrade->HomingMagnitude;
				SetHomingAngle(PlayerUpgrade->SplitHomingAngle);
				SetHomingDistance(PlayerUpgrade->SplitHomingDistance);
				
				GetWorldTimerManager().SetTimer(
					HomingTimer,
					this,
					&ASpell::FindClosestHomingTarget,
					0.1f,
					true
				);
			}
		}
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

		if (PlayerUpgrade && PlayerUpgrade->bCanHome)
		{
			Movement->bIsHomingProjectile = true;
			Movement->HomingAccelerationMagnitude = PlayerUpgrade->HomingMagnitude;

			GetWorldTimerManager().SetTimer(
				HomingTimer,
				this,
				&ASpell::FindClosestHomingTarget,
				0.1f,
				true
			);
		}
	}

	if (GetOwner()->IsA<AMyCharacter>())
	{
		if (PlayerUpgrade->bHeatWave)
		{
			TArray<AActor*> ActorsToIgnore;
			ActorsToIgnore.Add(this);
			if (GetOwner())
			{
				ActorsToIgnore.Add(GetOwner());
			}
			if (GetInstigator())
			{
				ActorsToIgnore.Add(GetInstigator());
			}

			TArray<FHitResult> OutHits;
		
			// TODO: Spawn Fire Wave Effect
		
			if (ConeTraceMulti(
				GetWorld(), 
				GetOwner()->GetActorLocation(), 
				GetOwner()->GetActorForwardVector().Rotation(), 
				200.f, 
				40.f, 
				static_cast<ETraceTypeQuery>(ECC_GameTraceChannel3), 
				true, 
				ActorsToIgnore, 
				EDrawDebugTrace::ForDuration,
				OutHits,
				true
			))
			{
				TSet<AActor*> WaveDamagedActors;

				for (const FHitResult& Hit : OutHits)
				{
					AActor* HitActor = Hit.GetActor();
					if (HitActor && HitActor->IsA<ABaseEnemy>() && !WaveDamagedActors.Contains(HitActor))
					{
						WaveDamagedActors.Add(HitActor);
						DealDamage(HitActor);
					}
				}
			}
		}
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
				WeakThis->Dissipate();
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

void ASpell::OnRep_Split() {}

void ASpell::OnRep_Ricochet() {}

void ASpell::OnRep_Knockback() {}

void ASpell::OnRep_VFX() {}

void ASpell::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ASpell, Lifetime);
	DOREPLIFETIME(ASpell, DamageAmount);
	DOREPLIFETIME(ASpell, SpellSpeed);
	DOREPLIFETIME(ASpell, SpellMaxSpeed);
	DOREPLIFETIME(ASpell, bSpellSplits);
	DOREPLIFETIME(ASpell, bSplitsHomes);
	DOREPLIFETIME(ASpell, TimesRicocheted);
	DOREPLIFETIME(ASpell, RicochetCollisionDistance);
	DOREPLIFETIME(ASpell, RicochetSpellSpeed);
	DOREPLIFETIME(ASpell, BlockAmount);
	DOREPLIFETIME(ASpell, SpellImpactSystem);
}

void ASpell::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority()) return;
	
	if (!IsValid(OtherActor) || IsShooter(OtherActor))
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

	if (GetOwner()->IsA<AMyCharacter>() && Cast<AMyCharacter>(GetOwner())->GetSpellUpgradeComponent()->bCanRicochet)
	{
		DoHit(OtherActor, SweepResult);
	}
	else
	{
		OnPierce(OtherActor, SweepResult);
	}
}

void ASpell::OnPierce(AActor* PiercedActor, FHitResult HitInfo)
{
	if (!IsValid(PiercedActor) || IsShooter(PiercedActor))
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
	if (!HasAuthority()) return;
	
	if (IsShooter(OtherActor)) return;
	
	if (IsValid(OtherActor) && OtherActor->IsA<ABaseEnemy>())
	{
		if (const AMyCharacter* PlayerOwner = Cast<AMyCharacter>(GetOwner()))
		{
			if (const USpellUpgradeComponent* Upgrade = PlayerOwner->GetSpellUpgradeComponent())
			{
				if (Upgrade->bCanPierce && !Upgrade->bCanRicochet)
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
	UE_LOG(LogTemp, Warning, TEXT("[%s] HitActor: %s | Comp: %s | Bone: %s"),
	*GetNameSafe(this),
	*GetNameSafe(HitActor),
	*GetNameSafe(HitInfo.GetComponent()),
	*HitInfo.BoneName.ToString());
	
	// Checks that it didn't hit the owner
	if (IsShooter(HitActor) || !IsValid(GetOwner()) || !GetOwner()->HasAuthority())
	{
		return;
	}
	
	if (IsValid(HitActor) && HitActor == ActorSplitFrom) return;
	
	bool bSpellCanBounce = false;
	bool bSpellCanRicochet = false;
	bool bSpellCreatesPuddles = false;
	bool bCanShield = false;

	if (IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>())
	{
		if (const USpellUpgradeComponent* PlayerSpellUpgrade = Cast<AMyCharacter>(GetOwner())->GetSpellUpgradeComponent())
		{
			bSpellCanBounce = PlayerSpellUpgrade->bCanBounce;
			
			bSpellCreatesPuddles = PlayerSpellUpgrade->bWaterPuddle;
			
			bCanShield = PlayerSpellUpgrade->bGivesPlayersShield;

			if (PlayerSpellUpgrade->bDamagePerBounce)
			{
				DamageAmount = DamageAmount * PlayerSpellUpgrade->DamageBounceModifier;
			}
			
			if (PlayerSpellUpgrade->bCanBounce && PlayerSpellUpgrade->BounceAmount <= BouncedAmount)
			{
				bSpellCanBounce = false;
			}
			
			if (PlayerSpellUpgrade->bCanRicochet && PlayerSpellUpgrade->bCanPierce && TimesRicocheted < PlayerSpellUpgrade->RicochetAmount)
			{
				bSpellCanRicochet = true;
			}
		}
	}
	
	// TODO: Code for shielding player
	if (IsValid(HitActor) && HitActor->IsA<AMyCharacter>() && GetOwner()->IsA<AMyCharacter>() && bCanShield)
	{
		AMyCharacter* ShieldedPlayer = Cast<AMyCharacter>(HitActor);
		
		ShieldedPlayer->SetShieldAmount(BlockAmount);
		ShieldedPlayer->GetCharacterMovement()->GroundFriction /= 100.f;
		ShieldedPlayer->GetCharacterMovement()->BrakingDecelerationWalking /= 100.f;
	}
	
	const bool bIsEnemy = HitActor && HitActor->IsA<ABaseEnemy>();
	const bool bIsPlayerSpell = IsValid(GetOwner()) && GetOwner()->IsA<AMyCharacter>();

	if (bIsPlayerSpell && !bIsEnemy && !Movement->bShouldBounce)
	{
		ConsumeSpell(HitActor, HitInfo, true, bSpellCreatesPuddles);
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
				if (SpellUpgrade->bStrongerKnockback)
				{
					Status->SetKnockbackForce(KnockbackForce, KnockbackUp);
				}
				
				if (SpellUpgrade->bGreaterBurn)
				{
					Status->SetBurnDamage(SpellUpgrade->BurnDamage);
					Status->SetBurnTime(SpellUpgrade->BurnDuration);
					Status->SetCanCombust(SpellUpgrade->bCanCombust);
				}
				
				if (SpellUpgrade->bGreaterStopping)
				{
					Status->SetStopDuration(SpellUpgrade->StoppingTime);
				}
				
				if (SpellUpgrade->bCanPoison)
				{
					Status->SetPoisonDamage(SpellUpgrade->PoisonDamage);
					Status->SetCanPoison(SpellUpgrade->bCanPoison);
					Status->SetPoisonSpreads(SpellUpgrade->bPoisonSpreads);
				}
				
				Status->ApplyElementEffect(SpellType, GetInstigatorController(), this);
			}
		}
	}
	
	// Create the impact VFX
	if (HasAuthority() && SpellImpactSystem && !bSpellCanBounce)
	{
		Multicast_SpawnImpactEffects(HitInfo.ImpactPoint, HitInfo.ImpactNormal);
	}
	
	if (bSpellCreatesPuddles)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Owner = GetOwner();
		SpawnInfo.Instigator = GetInstigator();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		
		AActor* Puddle = GetWorld()->SpawnActor<AActor>(WaterPuddle, HitInfo.ImpactPoint, HitInfo.ImpactPoint.Rotation(), SpawnInfo);
		
		UE_LOG(LogTemp, Warning, TEXT("SpawnPuddle -> Class: %s | Puddle: %s | Loc: %s"),
		*GetNameSafe(WaterPuddle),
		*GetNameSafe(Puddle),
		*HitInfo.ImpactPoint.ToString());
	}
	
	//Creates AOE damage bara om spellen har en AOE komponent :p 
	if (AOEComponent && HitInfo.bBlockingHit && !bSpellCanBounce)
	{
		AOEComponent->Explode(HitActor);
	}
	
	if (bSpellCanRicochet && IsValid(SpellToRicochet))
	{
		AActor* ClosestEnemy = FindClosestRicochetTarget(HitActor);
		
		if (IsValid(ClosestEnemy))
		{
			FActorSpawnParameters SpawnInfo;
			SpawnInfo.Owner = GetOwner();
			SpawnInfo.Instigator = GetInstigator();
			SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			
			FRotator SplitRotation = (ClosestEnemy->GetActorLocation() - HitActor->GetActorLocation()).GetSafeNormal().Rotation();

			const FVector SpawnLocation = HitActor->GetActorLocation() + (SplitRotation.Vector() * 110.f);
			
			ASpell* RicochetSpell = GetWorld()->SpawnActor<ASpell>(SpellToRicochet, SpawnLocation, SplitRotation, SpawnInfo);
			
			if (RicochetSpell)
			{
				TimesRicocheted++;
				RicochetSpell->DamagedActors.Append(DamagedActors);
				RicochetSpell->DamagedActors.Add(HitActor);
				RicochetSpell->AddRicochetAmount(TimesRicocheted);
				RicochetSpell->SetSpellSpeed(RicochetSpellSpeed);
				RicochetSpell->SetRicochetSpeed(RicochetSpellSpeed);
			}
		}
	}
	
	if (bSpellSplits && IsValid(HitActor) && HitActor->IsA<ABaseEnemy>() && SpellToSplit != nullptr)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Owner = GetOwner();
		SpawnInfo.Instigator = GetInstigator();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		const float SpreadStep = 30.f;
		const float StartOffset = -0.5f * SpreadStep * (SplitAmount - 1);
		const FRotator BaseRotation = GetActorRotation();

		for (int32 i = 0; i < SplitAmount; i++)
		{
			FRotator SplitRotation = BaseRotation;
			SplitRotation.Yaw += StartOffset + (SpreadStep * i);

			const FVector SpawnLocation = HitActor->GetActorLocation() + (SplitRotation.Vector() * 110.f);

			ASpell* SplitSpell = GetWorld()->SpawnActor<ASpell>(SpellToSplit, SpawnLocation, SplitRotation, SpawnInfo);
			if (SplitSpell)
			{
				SplitSpell->SetActorSplitFrom(HitActor);
				SplitSpell->SetCanSplit(false);
				SplitSpell->SetSplitsHome(bSplitsHomes);
				SplitSpell->SetActorScale3D(FVector(0.75f, 0.75f, 0.75f));
			}
		}
	}
	
	if (!bSpellCanBounce)
	{
		OnExpired();
		if (ParticleSystem) { ParticleSystem->Deactivate(); }
		if (Collider)
		{
			Collider->Deactivate();
			Collider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (Movement) { Movement->Deactivate(); }
		
		SetActorHiddenInGame(true);
	}
}

void ASpell::Dissipate() const
{
	if (!SpellDissipateSystem) return;
	
	UNiagaraComponent* SpawnedParticle = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		SpellDissipateSystem,
		GetActorLocation(),
		FRotator::ZeroRotator,
		FVector(1.f, 1.f, 1.f),
		true,
		false,
		ENCPoolMethod::None,
		true
		);
	
	if (SpawnedParticle)
	{
		SpawnedParticle->SetRenderCustomDepth(true);
		SpawnedParticle->SetCustomDepthStencilValue(1);
		SpawnedParticle->SetNiagaraVariableVec3("User_ProjectileVelocity", GetActorForwardVector() * SpellSpeed);
		SpawnedParticle->Activate();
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

void ASpell::ConsumeSpell(AActor* HitActor, const FHitResult& HitInfo, bool bSpawnImpactVFX, bool bSpawnPuddle)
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

	if (HasAuthority() && bSpawnImpactVFX && SpellImpactSystem)
	{
		Multicast_SpawnImpactEffects(HitInfo.ImpactPoint, HitInfo.ImpactNormal);
	}

	if (AOEComponent && IsValid(HitActor))
	{
		AOEComponent->Explode(HitActor);
	}
	
	if (bSpawnPuddle)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Owner = GetOwner();
		SpawnInfo.Instigator = GetInstigator();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		
		AActor* Puddle = GetWorld()->SpawnActor<AActor>(WaterPuddle, HitInfo.ImpactPoint, HitInfo.ImpactPoint.Rotation(), SpawnInfo);
		
		UE_LOG(LogTemp, Warning, TEXT("SpawnPuddle -> Class: %s | Puddle: %s | Loc: %s"),
		*GetNameSafe(WaterPuddle),
		*GetNameSafe(Puddle),
		*HitInfo.ImpactPoint.ToString());
	}
	
	OnExpired();
	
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

bool ASpell::ConeTraceMulti(const UObject* WorldContextObject, const FVector Start, const FRotator Direction,
	float ConeHeight, float ConeHalfAngle, ETraceTypeQuery TraceChannel, bool bTraceComplex,
	const TArray<AActor*>& ActorsToIgnore, EDrawDebugTrace::Type DrawDebugType, TArray<FHitResult>& OutHits,
	bool bIgnoreSelf, FLinearColor TraceColor, FLinearColor TraceHitColor, float DrawTime)
{
	OutHits.Reset();
	 
	ECollisionChannel CollisionChannel = UEngineTypes::ConvertToCollisionChannel(TraceChannel);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ConeTraceMulti), bTraceComplex);
	Params.bReturnPhysicalMaterial = true;
	Params.AddIgnoredActors(ActorsToIgnore);
	 
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return false;
	}
	 
	TArray<FHitResult> TempHitResults;
	const FVector End = Start + (Direction.Vector() * ConeHeight);
	const double ConeHalfAngleRad = FMath::DegreesToRadians(ConeHalfAngle);
	// r = h * tan(theta / 2)
	const double ConeBaseRadius = ConeHeight * tan(ConeHalfAngleRad);
	const FCollisionShape SphereSweep = FCollisionShape::MakeSphere(ConeBaseRadius);
	 
	// Perform a sweep encompassing an imaginary cone.
	World->SweepMultiByChannel(TempHitResults, Start, End, Direction.Quaternion(), CollisionChannel, SphereSweep, Params);
	 
	// Filter for hits that would be inside the cone.
	for (FHitResult& HitResult : TempHitResults)
	{
		const FVector HitDirection = (HitResult.ImpactPoint - Start).GetSafeNormal();
		const double Dot = FVector::DotProduct(Direction.Vector(), HitDirection);
		// theta = arccos((A • B) / (|A|*|B|)). |A|*|B| = 1 because A and B are unit vectors.
		const double DeltaAngle = FMath::Acos(Dot);
	 
		// Hit is outside the angle of the cone.
		if (DeltaAngle > ConeHalfAngleRad)
		{
			continue;
		}
	 
		const double Distance = (HitResult.ImpactPoint - Start).Length();
		// Hypotenuse = adjacent / cos(theta)
		const double LengthAtAngle = ConeHeight / cos(DeltaAngle);
	 
		// Hit is beyond the cone. This can happen because we sweep with spheres, which results in a cap at the end of the sweep.
		if (Distance > LengthAtAngle)
		{
			continue;
		}
	 
		OutHits.Add(HitResult);
	}
	 
#if ENABLE_DRAW_DEBUG
	if (DrawDebugType != EDrawDebugTrace::None)
	{
		// Cone trace.
		const double ConeSlantHeight = FMath::Sqrt((ConeBaseRadius * ConeBaseRadius) + (ConeHeight * ConeHeight)); // s = sqrt(r^2 + h^2)
		DrawDebugCone(World, Start, Direction.Vector(), ConeSlantHeight, ConeHalfAngleRad, ConeHalfAngleRad, 32, TraceColor.ToFColor(true), (DrawDebugType == EDrawDebugTrace::Persistent), DrawTime);
	 
		// Uncomment to see the trace we're actually performing.
		// DrawDebugSweptSphere(World, Start, End, ConeBaseRadius, TraceColor.ToFColor(true), (DrawDebugType == EDrawDebugTrace::Persistent), DrawTime);
	 
		// Successful hits.
		for (const FHitResult& Hit : OutHits)
		{
			DrawDebugLineTraceSingle(World, Hit.TraceStart, Hit.ImpactPoint, DrawDebugType, true, Hit, TraceHitColor, TraceHitColor, DrawTime);
		}
	 
		// Uncomment to see hits from the sphere sweep that were filtered out.
		// for (const FHitResult& Hit : TempHitResults)
		// {
		//     if (!OutHits.ContainsByPredicate([Hit](const FHitResult& Other)
		//     {
		//         return (Hit.GetActor() == Other.GetActor()) &&
		//                (Hit.ImpactPoint == Other.ImpactPoint) &&
		//                (Hit.ImpactNormal == Other.ImpactNormal);
		//     }))
		//     {
		//         DrawDebugLineTraceSingle(World, Hit.TraceStart, Hit.ImpactPoint, DrawDebugType, false, Hit, FColor::Red, FColor::Red, DrawTime);
		//     }
		// }
	}
#endif // ENABLE_DRAW_DEBUG
	 
	return (OutHits.Num() > 0);
}

void ASpell::FindClosestHomingTarget()
{
	if (!Movement || !Movement->bIsHomingProjectile)
	{
		return;
	}

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	if (GetOwner())
	{
		ActorsToIgnore.Add(GetOwner());
	}
	if (GetInstigator())
	{
		ActorsToIgnore.Add(GetInstigator());
	}

	TArray<FHitResult> OutHits;

	if (ConeTraceMulti(
		GetWorld(),
		GetActorLocation(),
		GetActorRotation(),
		ConeDistance,
		ConeHalfAngle,
		static_cast<ETraceTypeQuery>(ECC_GameTraceChannel3),
		true,
		ActorsToIgnore,
		EDrawDebugTrace::None,
		OutHits,
		true,
		FLinearColor::Green,
		FLinearColor::Red,
		0.1f))
	{
		AActor* ActorToFollow = nullptr;
		float MinDistance = TNumericLimits<float>::Max();

		for (const FHitResult& HitResult : OutHits)
		{
			AActor* HitActor = HitResult.GetActor();
			if (!IsValid(HitActor) || !HitActor->IsA<ABaseEnemy>())
			{
				continue;
			}

			const float Distance = FVector::Distance(GetActorLocation(), HitActor->GetActorLocation());
			if (Distance < MinDistance)
			{
				MinDistance = Distance;
				ActorToFollow = HitActor;
			}
		}

		Movement->HomingTargetComponent = IsValid(ActorToFollow) ? ActorToFollow->GetRootComponent() : nullptr;
	}
	else
	{
		Movement->HomingTargetComponent = nullptr;
	}
}

AActor* ASpell::FindClosestRicochetTarget(AActor* HitActor)
{
	TArray<FHitResult> OutHits;
	
	GetWorld()->SweepMultiByChannel(
		OutHits, 
		HitActor->GetActorLocation(), 
		HitActor->GetActorLocation(), 
		HitActor->GetActorRotation().Quaternion(), 
		ECC_GameTraceChannel3,
		FCollisionShape::MakeSphere(RicochetCollisionDistance)
		);
	
	TArray<TWeakObjectPtr<AActor>> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	if (GetOwner())
	{
		ActorsToIgnore.Add(GetOwner());
	}
	if (GetInstigator())
	{
		ActorsToIgnore.Add(GetInstigator());
	}
	if (DamagedActors.Num() > 0)
	{
		ActorsToIgnore.Append(DamagedActors.Array());
	}
	
	AActor* ActorToRicochetTo = nullptr;
	float MinDistance = TNumericLimits<float>::Max();
	
	for (const FHitResult& HitResult : OutHits)
	{
		AActor* PossibleTarget = HitResult.GetActor();
		if (!IsValid(PossibleTarget)) continue;
		if (!PossibleTarget->IsA<ABaseEnemy>()) continue;
		if (ActorsToIgnore.Contains(PossibleTarget)) continue;
		
		const float Distance = FVector::Distance(HitActor->GetActorLocation(), PossibleTarget->GetActorLocation());
		if (Distance < MinDistance)
		{
			MinDistance = Distance;
			ActorToRicochetTo = PossibleTarget;
		}
	}
	
	if (IsValid(ActorToRicochetTo) && ActorToRicochetTo->IsA<ABaseEnemy>())
	{
		return ActorToRicochetTo;
	}
	
	return nullptr;
}

bool ASpell::IsShooter(const AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}
	return Actor == GetOwner() || Actor == GetInstigator();
}

void ASpell::SetActorSplitFrom(AActor* NewActorSplitFrom)
{
	ActorSplitFrom = NewActorSplitFrom;

	if (Collider && IsValid(ActorSplitFrom))
	{
		Collider->IgnoreActorWhenMoving(ActorSplitFrom, true);

		if (UPrimitiveComponent* EnemyPrim = Cast<UPrimitiveComponent>(ActorSplitFrom->GetRootComponent()))
		{
			EnemyPrim->IgnoreActorWhenMoving(this, true);
		}
	}
}

void ASpell::SetSplitsHome(bool Homes)
{
	bSplitsHomes = Homes;

	if (!bSplitsHomes || !Movement)
	{
		return;
	}

	Movement->bIsHomingProjectile = true;

	float Acceleration = 3000.f;
	if (const AMyCharacter* PlayerOwner = Cast<AMyCharacter>(GetOwner()))
	{
		if (const USpellUpgradeComponent* PlayerUpgrade = PlayerOwner->GetSpellUpgradeComponent())
		{
			if (PlayerUpgrade->HomingMagnitude > 0.f)
			{
				Acceleration = PlayerUpgrade->HomingMagnitude;
			}
			SetHomingAngle(PlayerUpgrade->SplitHomingAngle);
			SetHomingDistance(PlayerUpgrade->SplitHomingDistance);
		}
	}

	Movement->HomingAccelerationMagnitude = Acceleration;

	if (!GetWorldTimerManager().IsTimerActive(HomingTimer))
	{
		GetWorldTimerManager().SetTimer(
			HomingTimer,
			this,
			&ASpell::FindClosestHomingTarget,
			0.1f,
			true
		);
	}
}

void ASpell::Multicast_SpawnImpactEffects_Implementation(const FVector_NetQuantize& ImpactPoint,
	const FVector_NetQuantizeNormal& ImpactNormal)
{
	if (!SpellImpactSystem)
	{
		return;
	}

	FHitResult FakeHit;
	FakeHit.ImpactPoint = ImpactPoint;
	FakeHit.ImpactNormal = ImpactNormal;
	CreateExplosionParticles(FakeHit);
}