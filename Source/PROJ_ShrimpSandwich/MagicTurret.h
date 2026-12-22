// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MagicType.h"
#include "GameFramework/Actor.h"
#include "MagicTurret.generated.h"

class ASpell;
class AMyCharacter;
enum class EMagicType : uint8;

UCLASS()
class PROJ_SHRIMPSANDWICH_API AMagicTurret : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMagicTurret();
	
	/**
	 * Creates the magic spell and shoots it
	 * 
	 * @param SpawnTransform The position and direction the magic is shot towards
	 */
	UFUNCTION(BlueprintCallable, Category = "MagicTurret|Shooting")
	void ShootMagic();
	
	/**
	 * Retrieves the players position
	 */
	UFUNCTION(BlueprintCallable, Category = "MagicTurret|Aiming")
	void GetClosestPlayer();
	
	UFUNCTION(BlueprintCallable, Category = "MagicTurret|Aiming")
	void Aim();
	
	UFUNCTION(BlueprintCallable, Category = "MagicTurret|Mesh")
	void ChangeMaterial();
	
	UFUNCTION(Reliable, Server, BlueprintCallable, Category = "MagicTurret|Aiming")
	void Server_Aim();
	
	UPROPERTY(ReplicatedUsing = OnRep_TargetTowerRotation)
	FRotator TargetTowerRotation = FRotator(0.f, 0.f, 0.f);

	UFUNCTION()
	void OnRep_TargetTowerRotation();
	
	UFUNCTION()
	void OnRep_Turret();

	void ApplyTowerRotation(const FRotator& NewRotation);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_ApplyMaterial();

	void ApplyMaterialLocal();
	
	UFUNCTION(BlueprintCallable)
	void Setup();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	/** How big radius the turret should check in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicTurret|Aiming")
	float DetectionRadius = 512.0f;

	/** How long between shots */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicTurret|Shooting")
	float ShotDelay = 5.0f;
	
	/** How long it takes for the turret to charge up a shot */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicTurret|Shooting")
	float ShotChargeTime = 2.0f;
	
	/** What spell the turret shoots */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	EMagicType MagicType = EMagicType::None;
	
	UPROPERTY(BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	TSubclassOf<ASpell> SelectedSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	TSubclassOf<ASpell> FireSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	TSubclassOf<ASpell> WaterSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	TSubclassOf<ASpell> WindSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Magic", ReplicatedUsing = OnRep_Turret)
	TSubclassOf<ASpell> NatureSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Mesh", ReplicatedUsing = OnRep_Turret)
	UMaterialInterface* FireMaterial = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Mesh", ReplicatedUsing = OnRep_Turret)
	UMaterialInterface* WaterMaterial = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Mesh", ReplicatedUsing = OnRep_Turret)
	UMaterialInterface* WindMaterial = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret|Mesh", ReplicatedUsing = OnRep_Turret)
	UMaterialInterface* NatureMaterial = nullptr;
	
	/** How much damage the turret does */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MagicTurret|Magic")
	float Damage = 15.0f;
	
	UPROPERTY(BlueprintReadWrite, Category = "MagicTurret|Aiming")
	TSubclassOf<AMyCharacter> PlayerClass = nullptr;
	
	UPROPERTY(BlueprintReadWrite, Category = "MagicTurret|Aiming")
	TObjectPtr<AMyCharacter> ClosestPlayer = nullptr;
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "MagicTurret|Aiming")
	TArray<TObjectPtr<AMyCharacter>> AllPlayersInRange;
	
	UPROPERTY(BlueprintReadWrite, Category = "MagicTurret")
	bool bCanShoot = true;
	
#pragma region COMPONENTS
	
	UPROPERTY()
	class USphereComponent* DetectionSphere = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "MagicTurret|Mesh", BlueprintReadWrite)
	UStaticMeshComponent* Mesh = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret")
	USceneComponent* SpellSpawnPivot = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "MagicTurret")
	USceneComponent* SpellSpawnPoint = nullptr;
	
#pragma endregion COMPONENTS
	
	FTimerHandle DistanceCheckTimer;
	
	FTimerHandle ShotDelayTimer;
	
	FTimerHandle ShotTimerHandle;
	
	UPROPERTY(EditAnywhere)
	float DistanceCheckInterval = 0.05f;
};
