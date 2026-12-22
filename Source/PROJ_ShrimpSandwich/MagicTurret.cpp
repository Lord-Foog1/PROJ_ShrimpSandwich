// Fill out your copyright notice in the Description page of Project Settings.


#include "MagicTurret.h"

#include "Spell.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "MyCharacter.h"
#include "Runtime/MovieSceneTracks/Private/MovieSceneTracksCustomAccessors.h"

// Sets default values
AMagicTurret::AMagicTurret()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

// Called when the game starts or when spawned
void AMagicTurret::BeginPlay()
{
	Super::BeginPlay();

	DetectionSphere = GetComponentByClass<USphereComponent>();
	
	if (!DetectionSphere)
	{
		UE_LOG(LogTemp, Error, TEXT("SphereComponent Not Found On '%s'"), *GetName());
	}
	else
	{
		DetectionSphere->SetSphereRadius(DetectionRadius);
	}

	ApplyTowerRotation(TargetTowerRotation);

	GetWorldTimerManager().SetTimer(DistanceCheckTimer, this, &AMagicTurret::GetClosestPlayer, DistanceCheckInterval, true);
	GetWorldTimerManager().SetTimer(ShotDelayTimer, this, &AMagicTurret::ShootMagic, (ShotDelay + ShotChargeTime), true);
}

// Called every frame
void AMagicTurret::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (HasAuthority())
	{
		Aim();
	}
	else
	{
		ApplyTowerRotation(TargetTowerRotation);
	}
}

void AMagicTurret::ShootMagic()
{
	if (!HasAuthority()) return;
	
	if (!bCanShoot) return;
	
	if (!IsValid(ClosestPlayer) || !IsValid(SpellSpawnPoint) || !SelectedSpell || !GetWorld())
	{
		return;
	}
	
	const FTransform SpawnTransform = SpellSpawnPoint->GetComponentTransform();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();

	TWeakObjectPtr<AMagicTurret> WeakThis(this);
	TSubclassOf<ASpell> SpellClassToSpawn = SelectedSpell;

	GetWorldTimerManager().SetTimer(
		ShotTimerHandle,
		[WeakThis, SpellClassToSpawn, SpawnTransform, SpawnParams]()
		{
			if (!WeakThis.IsValid() || !SpellClassToSpawn)
			{
				return;
			}

			UWorld* TimerWorld = WeakThis->GetWorld();
			if (!IsValid(TimerWorld))
			{
				return;
			}

			TimerWorld->SpawnActor<ASpell>(
				SpellClassToSpawn,
				SpawnTransform.GetLocation(),
				SpawnTransform.Rotator(),
				SpawnParams
			);
		},
		ShotDelay,
		false
	);
}

void AMagicTurret::GetClosestPlayer()
{
	if (AllPlayersInRange.Num() <= 0 || !bCanShoot) return;

	float MinDistance = TNumericLimits<float>::Max();
	const FVector TurretLocation = GetActorLocation();

	for (const TObjectPtr<AMyCharacter>& Player : AllPlayersInRange)
	{
		if (!IsValid(Player)) continue;
		if (Player->GetIsDead() && Player == ClosestPlayer) ClosestPlayer = nullptr;
		if (Player->GetIsDead()) continue;

		const float Distance = FVector::Dist(TurretLocation, Player->GetActorLocation());
		if (Distance < MinDistance)
		{
			MinDistance = Distance;
			ClosestPlayer = Player;
		}
	}
}

void AMagicTurret::Aim()
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (!bCanShoot) return;

	if (!IsValid(ClosestPlayer) || !IsValid(SpellSpawnPivot))
	{
		return;
	}

	const FVector StartLocation = SpellSpawnPivot->GetComponentLocation();
	const FVector TargetLocation = ClosestPlayer->GetActorLocation();

	FRotator LookAtRotation = (TargetLocation - StartLocation).Rotation();

	TargetTowerRotation = LookAtRotation;
	ApplyTowerRotation(TargetTowerRotation);
}

void AMagicTurret::ChangeMaterial()
{
	
}

void AMagicTurret::OnRep_TargetTowerRotation()
{
	ApplyTowerRotation(TargetTowerRotation);
}

void AMagicTurret::OnRep_Turret()
{
	ApplyMaterialLocal();
}

void AMagicTurret::ApplyTowerRotation(const FRotator& NewRotation)
{
	if (IsValid(SpellSpawnPivot))
	{
		SpellSpawnPivot->SetWorldRotation(NewRotation);
	}
}

void AMagicTurret::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMagicTurret, TargetTowerRotation);
	DOREPLIFETIME(AMagicTurret, AllPlayersInRange);
	DOREPLIFETIME(AMagicTurret, SelectedSpell);
	DOREPLIFETIME(AMagicTurret, FireSpell);
	DOREPLIFETIME(AMagicTurret, WaterSpell);
	DOREPLIFETIME(AMagicTurret, NatureSpell);
	DOREPLIFETIME(AMagicTurret, WindSpell);
	DOREPLIFETIME(AMagicTurret, FireMaterial);
	DOREPLIFETIME(AMagicTurret, WaterMaterial);
	DOREPLIFETIME(AMagicTurret, NatureMaterial);
	DOREPLIFETIME(AMagicTurret, WindMaterial);
	DOREPLIFETIME(AMagicTurret, MagicType);
}

void AMagicTurret::Multicast_ApplyMaterial_Implementation()
{
	ApplyMaterialLocal();
}

void AMagicTurret::ApplyMaterialLocal()
{
	if (!IsValid(Mesh))
	{
		UE_LOG(LogTemp, Warning, TEXT("Mesh Not Found On '%s' in ApplyMaterialLocal on '%s'"), *GetName(), *GetName());
		return;
	}

	constexpr int32 MaterialSlotIndex = 1;
	if (Mesh->GetNumMaterials() <= MaterialSlotIndex)
	{
		UE_LOG(LogTemp, Warning, TEXT("Mesh on '%s' only has %d material slot(s); cannot set slot %d"),
			*GetName(), Mesh->GetNumMaterials(), MaterialSlotIndex);
		return;
	}

	UMaterialInterface* TargetMaterial = nullptr;
	switch (MagicType)
	{
	case EMagicType::Fire:
		SelectedSpell = FireSpell;
		TargetMaterial = FireMaterial;
		break;
	case EMagicType::Wind:
		SelectedSpell = WindSpell;
		TargetMaterial = WindMaterial;
		break;
	case EMagicType::Water:
		SelectedSpell = WaterSpell;
		TargetMaterial = WaterMaterial;
		break;
	case EMagicType::Nature:
		SelectedSpell = NatureSpell;
		TargetMaterial = NatureMaterial;
		break;
	default:
		UE_LOG(LogTemp, Error, TEXT("No Magic Type Chosen On '%s'"), *GetName());
		break;
	}

	if (IsValid(TargetMaterial))
	{
		Mesh->SetMaterial(MaterialSlotIndex, TargetMaterial);
	}
}

void AMagicTurret::Setup()
{
	if (HasAuthority())
	{
		switch (MagicType)
		{
		case EMagicType::Fire:
			SelectedSpell = FireSpell;
			break;
		case EMagicType::Wind:
			SelectedSpell = WindSpell;
			break;
		case EMagicType::Water:
			SelectedSpell = WaterSpell;
			break;
		case EMagicType::Nature:
			SelectedSpell = NatureSpell;
			break;
		default:
			UE_LOG(LogTemp, Error, TEXT("No Magic Type Chosen On '%s'"), *GetName());
			break;
		}

		// Replicates SelectedSpell/MagicType to clients and updates local + remote visuals
		Multicast_ApplyMaterial();
	}
	else
	{
		// In case replicated properties already arrived before BeginPlay
		ApplyMaterialLocal();
	}
}

void AMagicTurret::Server_Aim_Implementation()
{
	Aim();
}

