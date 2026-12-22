// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MagicType.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "MyCharacter.generated.h"

#pragma region PREDECLARATIONS
enum class EUpgradeTier : uint8;
class USpellUpgradeComponent;
class UPlayerUpgradeComponent;
enum class ESpellBehaviourUpgrade : uint8;
enum class EUpgradeModifierType : uint8;
class UBoxComponent;
class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
#pragma endregion

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

#pragma region DELEGATES

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractPromptUpdated, FText, InteractText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerHealthChanged, float, NewHealth, float, InMaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerManaChanged, float, NewMana, float, InMaxMana);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDamaged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDash);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnElementPicked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerPause);

#pragma endregion DELEGATES

UCLASS(abstract, Blueprintable, BlueprintType)
class PROJ_SHRIMPSANDWICH_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

#pragma region COMPONENTS
	
	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* MeleeBoxComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPlayerUpgradeComponent* UpgradeComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpellUpgradeComponent* SpellUpgradeComponent;

#pragma endregion
	
public:
	AMyCharacter();
	
	virtual void Tick(float DeltaSeconds) override;

#pragma region GETTERS_SETTERS
	
	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UFUNCTION(BlueprintPure, Category = "Player")
	float GetHealthPercent() const {return MaxHealth > 0.f ? Health / MaxHealth : 0.f;}
	
	UFUNCTION(BlueprintPure, Category = "Player")
	float GetManaPercent() const { return MaxMana > 0.f ? CurMana / MaxMana : 0.f; }
	
	UFUNCTION(Category = "Player|Magic|Spell")
	float GetSpellDamage() const { return SpellDamage; }
	
	UFUNCTION(Category = "Player|Magic|Spell")
	float GetSpellSpeed() const { return SpellSpeed; }
	
	UFUNCTION(Category = "Player|Magic|Spell")
	float GetSpellLifetime() const { return SpellLifetime; }
	
	UFUNCTION(BlueprintPure, Category = "Player|Magic")
	EMagicType GetMagicType() const { return MagicType; }
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic|Spell")
	USpellUpgradeComponent* GetSpellUpgradeComponent() const { return SpellUpgradeComponent; }
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void SetShieldAmount(float Amount) { ShieldBlocks = Amount; }
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	bool CanBeRevived() const { return bCanBeRevived; }
	
	UFUNCTION(BlueprintCallable, Category = "Player|Stats")
	bool GetIsDead() const { return IsDead; }
	
#pragma endregion GETTERS_SETTERS
	
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	
	//räknar ut speed: walk eller sprint x eventuell slow from nature
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void UpdateMovementSpeed();
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic|Mana")
	void DrainMana(float Amount);
	
	UFUNCTION()
	void ApplyMaterials();
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_ApplyMaterials();

#pragma region DELEGATE_FUNCTIONS	
	
	UPROPERTY(BlueprintAssignable, Category = "Input")
	FOnInteractPromptUpdated OnInteractPromptUpdated;
	
	UPROPERTY(BlueprintAssignable, Category = "Player")
	FOnPlayerHealthChanged OnHealthChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Player|Magic|Mana")
	FOnPlayerManaChanged OnManaChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Player")
	FOnPlayerDamaged OnDamaged;
	
	UPROPERTY(BlueprintAssignable, Category = "Player")
	FOnPlayerDash OnDash;
	
	UPROPERTY(BlueprintAssignable, Category = "Player")
	FOnElementPicked OnElementPicked;
	
	UPROPERTY(BlueprintAssignable, Category = "Player")
	FOnPlayerPause OnPause;
	
#pragma endregion DELEGATE_FUNCTIONS
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic|Mana")
	void OnRep_Mana();
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void OnRep_Element();
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void OnRep_Shield();
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void OnRep_Interact();
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void OnRep_MaterialType();

#pragma region STATS/UPGRADES	
	
	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "Upgrades")
	void Server_UpgradeStat(EUpgradeModifierType StatToUpgrade, float DeltaValue);

	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void ApplyUpgradeStat(EUpgradeModifierType StatToUpgrade, float DeltaValue);
	
	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "Upgrades")
	void Server_UpgradeSpellBehaviour(ESpellBehaviourUpgrade BehaviourToUpgrade, EUpgradeTier TierToUpgrade);
	
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void UpgradeSpellBehaviour(ESpellBehaviourUpgrade BehaviourToUpgrade, EUpgradeTier TierToUpgrade);
	
	UFUNCTION(BlueprintCallable, Category = "Upgrades")
	void ApplyStatChange();
	
	UFUNCTION()
	void SaveBaseStats() const;
	
#pragma endregion STATS/UPGRADES	
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Pause")
	void ShowPause();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Pause")
	void HidePause();
	
protected:
	virtual void BeginPlay() override;

#pragma region INPUT_ACTIONS
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* LookAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MouseLookAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* DashAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SprintAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* InteractAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category ="Input")
	UInputAction* PauseAction;
#pragma endregion

#pragma region INPUT_METHODS
	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	
	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoDash();
	
	UFUNCTION(Server, Reliable)
	void Server_DoDash(FVector_NetQuantizeNormal DashDir);
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnDashStarted();
	
	FVector ComputeDashDirection() const;
	
	void StartDashInternal(const FVector& DashDir);
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSprint();
	
	UFUNCTION(Server, Reliable)
	void Server_DoSprint();
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void StopSprint();
	
	UFUNCTION(Server, Reliable)
	void Server_StopSprint();
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoInteract();
	
	UFUNCTION(Server, Reliable)
	void SendServerInteract(FHitResult Hit);
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoHoldInteract();
	
	UFUNCTION(Server, Reliable)
	void Server_DoHoldInteract(FHitResult Hit);
	
	UFUNCTION(BlueprintCallable, Category="Input")
	void StopHoldingInteract();
	
	UFUNCTION(Server, Reliable)
	void Server_StopHoldingInteract(AActor* TargetActor);
	
	UFUNCTION(BlueprintCallable, Category = "Input")
	void Pause();
	
#pragma endregion
	
	FHitResult DoInteractionSweep();
	
	void EndDash();
	void ResetDashCooldown();
	
#pragma region HEALTH
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Player|Stats")
	float MaxHealth = 100.f;
	
	//Ändras bara på server
	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadWrite, Category = "Player")
	float Health = 0.f;
	
	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadWrite, Category = "PLayer|Stats")
	bool IsDead = false;
	
	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadWrite, Category = "Player|Stats")
	bool CanTakeDamage = true;
	
	UFUNCTION()
	void OnRep_Health();
	
	//Körs bara på server när health når 0 (Downed) 
	UFUNCTION(BlueprintImplementableEvent, Category = "Player")
	void OnHealthDepleted();
	
#pragma endregion
	
	UFUNCTION(BlueprintCallable, Category = "Player|Magic")
	void SelectMagicType(EMagicType ChosenMagicType);
	
	UFUNCTION(Reliable, Server)
	void Server_SelectMagicType(EMagicType ChosenMagicType);
	
	UFUNCTION()
	void SetSpell(EMagicType SpellType);
	
	UFUNCTION(Reliable, Server)
	void Server_SetSpell(EMagicType SpellType);
	
private:
	
#pragma region MATERIALS
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Mesh", meta=(AllowPrivateAccess="true"))
	UMaterialInterface* WaterMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Mesh", meta=(AllowPrivateAccess="true"))
	UMaterialInterface* FireMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Mesh", meta=(AllowPrivateAccess="true"))
	UMaterialInterface* WindMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Mesh", meta=(AllowPrivateAccess="true"))
	UMaterialInterface* NatureMaterial;
	
#pragma endregion MATERIALS

#pragma region INPUT_VARIABLES

#pragma region PAUSE
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Player|Pause", meta = (AllowPrivateAccess = "true"))
	bool bIsOnPauseScreen = true;
	
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Player|Pause", meta = (AllowPrivateAccess = "true"))
	bool bIsPaused = false;
	
#pragma endregion PAUSE	
	
#pragma region DASH_VARIABLES

	/** Cooldown between dashes in seconds */
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category="Player|Dash", meta=(AllowPrivateAccess="true", ClampMin="0.0"))
	float DashCooldown = 3.0f;

	/** Total distance the dash should cover (same on ground and in air) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Dash", meta=(AllowPrivateAccess="true", ClampMin="50.0"))
	float DashDistance = 500.0f;

	/** Duration of the dash burst in seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Dash", meta=(AllowPrivateAccess="true", ClampMin="0.05"))
	float DashDuration = 0.18f;

	bool bIsDashing = false;
	bool bCanDash = true;

	float SavedGravityScale = 1.0f;
	float SavedGroundFriction = 8.0f;
	float SavedBrakingDecelerationWalking = 2048.0f;
	float SavedBrakingDecelerationFalling = 1500.0f;

	FTimerHandle DashDurationTimerHandle;
	FTimerHandle DashCooldownTimerHandle;

#pragma endregion
	
	UPROPERTY(EditAnywhere, Category="Input|Sprint")
	float SprintSpeed = 1000.0f;
	
	float WalkSpeed;
	bool bIsSprinting = false;
	
	UPROPERTY()
	float BaseFriction = 8.f;
	
	UPROPERTY()
	float BaseBraking = 2048.f;
	
	UPROPERTY()
	class UStatusEffectComponent* StatusComponent = nullptr;
	
#pragma region INTERACTION	
	
	UPROPERTY(EditAnywhere, Category="Input|Interaction")
	int InteractionRange = 200;
	
	UPROPERTY(BlueprintReadWrite, Category="Input|Interaction", meta = (AllowPrivateAccess = "true"), ReplicatedUsing = OnRep_Interact)
	bool bIsHoldingInteract = false;
	
	UPROPERTY(BlueprintReadWrite, Category = "Input|Interaction", meta = (AllowPrivateAccess = "true"), ReplicatedUsing = OnRep_Interact)
	AActor* InteractingActor = nullptr;
	
#pragma region REVIVE
	
	UPROPERTY(BlueprintReadWrite, Category = "Input|Interaction|Revive", meta = (AllowPrivateAccess = "true"), ReplicatedUsing = OnRep_Interact)
	bool bCanBeRevived = false;
	
#pragma endregion REVIVE	
	
#pragma region MANA_DRAIN
	
	UPROPERTY(BlueprintReadWrite, Category="Input|Interaction|Mana Drain", meta = (AllowPrivateAccess = "true"), Replicated)
	TObjectPtr<class AActor> ManaDrainActor;
	
	UPROPERTY(EditAnywhere, Category = "Input|Interaction|Mana Drain")
	TSubclassOf<class AActor> ManaDrainActorClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Interaction|Mana Drain", meta = (AllowPrivateAccess = "true"))
	float ManaDrainAmount = 10.f;
	
	UPROPERTY(EditAnywhere, Category = "Input|Interaction|Mana Drain", BlueprintReadWrite, meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float ManaDrainInterval = 0.5f;

	FTimerHandle ManaDrainTimerHandle;

	UFUNCTION(BlueprintCallable, Category = "Input|Interaction|Mana Drain")
	void DrainManaStep();

	void StartManaDrainTimer();
	void StopManaDrainTimer();
	
#pragma endregion MANA_DRAIN
	
#pragma endregion INTERACTION	
	
#pragma endregion
	
#pragma region MAGIC_VARIABLES
	
	/** Type of magic the player has */
	UPROPERTY(ReplicatedUsing = OnRep_Element, EditAnywhere, Category = "Player|Magic", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	EMagicType MagicType;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ASpell> SelectedSpell;
	
	UPROPERTY(EditDefaultsOnly, Category = "Player|Magic")
	TSubclassOf<class ASpell> FireSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "Player|Magic")
	TSubclassOf<class ASpell> WaterSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "Player|Magic")
	TSubclassOf<class ASpell> NatureSpell = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "Player|Magic")
	TSubclassOf<class ASpell> WindSpell = nullptr;
	
	UPROPERTY(ReplicatedUsing = OnRep_Shield, VisibleAnywhere, Category = "Player|Magic", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	int ShieldBlocks = 0;
	
#pragma region MANA
	
	/** Cost of a spell */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SpellCost = 20;
	
	/** Max amount of mana a player has (Can be upgraded) */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MaxMana = 100;
	
	/** The current amount of mana */
	UPROPERTY(ReplicatedUsing = OnRep_Mana, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float CurMana;
	
	/** Amount of mana the player gets back after ManaRegenInterval seconds */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ManaRegenAmount = 5;
	
	/** How often the player gets mana back */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ManaRegenInterval = 2.0f;
	
	/** Cost of a charged shot */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Mana", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ChargedSpellCost = 50;
	
#pragma endregion
	
#pragma region SPELL
	
	/** The amount of time between magic shots */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Spell", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SpellCooldown = 1.0f;
	
	/** The amount of time it takes for the charged spell shot to charge up */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Spell", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float ChargeUpTime = 3.0f;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Spell", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SpellDamage = 25.0f;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Spell", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SpellLifetime = 2.0f;
	
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Magic|Spell", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float SpellSpeed = 1600.0f;

#pragma endregion
#pragma endregion
	
#pragma region MELEE
	
	/** Amount of time between allowed mêlée attacks */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Melee", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MeleeCooldown = 1.0f;
	
	/** Amount of damage dealt by mêlée attack */
	UPROPERTY(Replicated, EditAnywhere, Category = "Player|Melee", BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MeleeDamage = 10.0f;
	
#pragma endregion
};