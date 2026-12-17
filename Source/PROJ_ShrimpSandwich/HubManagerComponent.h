// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CurrencyComponent.h"
#include "HubManagerComponent.generated.h"

UENUM(BlueprintType)
enum class EWorkstation : uint8
{
	Anvil,		//blacksmith
	Alchemy,	//alchemy station
	MagicStation
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVillageStageChanged, int32, NewStage);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWorkstationUpgraded, EWorkstation, Station, int32, NewLevel);

USTRUCT(BlueprintType)
struct FUpgradeCost
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECurrencyType Currency = ECurrencyType::SoulGems; //stationer kostar gems som standard

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=0))
	int32 Amount = 5;
};

USTRUCT(BlueprintType)
struct FWorkstationSettings
{
	GENERATED_BODY()

	//vilken stage som låser upp den 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=1, ClampMax=5))
	int32 UnlockStage = 1;

	//en rad per uppgradering
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FUpgradeCost> UpgradeCosts;
};

class UMaterialInterface;
class AMyPlayerState;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJ_SHRIMPSANDWICH_API UHubManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHubManagerComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category="Hub")
	FOnVillageStageChanged OnVillageStageChanged;

	UPROPERTY(BlueprintAssignable, Category="Hub")
	FOnWorkstationUpgraded OnWorkstationUpgraded;

	//LightCrystals som behövs för de olika stages
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hub|Village")
	TArray<int32> StageThresholds = {100, 200, 300, 400};
	
	//belöning när hela runnen är klar
	UPROPERTY(EditDefaultsOnly, Category = "Hub|Rewards")
	int32 RunGoldReward = 100;
	
	//går till gruppens LightCrystals (village stage)
	UPROPERTY(EditDefaultsOnly, Category = "Hub|Rewards")
	int32 RunCrystalReward = 50;
	
	//25% av guld när man förlorar run
	UPROPERTY(EditDefaultsOnly, Category = "Hub|Rewards", meta=(ClampMin=0, ClampMax=1))
	float RunFailGoldPercent = 0.25f;

	//crystals vid misslyckad run
	UPROPERTY(EditDefaultsOnly, Category = "Hub|Rewards")
	int32 RunFailCrystalReward = 10;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hub|Village")
	TArray<UMaterialInterface*> StageMaterials;

	//post process volymen tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hub|Village")
	FName VillagePPTag = TEXT("VillagePP");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hub|Workstations")
	TMap<EWorkstation, FWorkstationSettings> Workstations;

	UFUNCTION(BlueprintPure, Category="Hub")
	int32 GetVillageStage() const { return VillageStage; }
	
	//byter cel shading på byns post process volym
	UFUNCTION(BlueprintCallable, Category="Hub")
	void ApplyStageVisual();
	
	//är stationen upplåst av byns stage? (just nu allt är available from the beggingne)
	UFUNCTION(BlueprintPure, Category="Hub")
	bool IsWorkstationUnlocked(EWorkstation Station) const;

	UFUNCTION(BlueprintPure, Category="Hub")
	int32 GetWorkstationLevel(EWorkstation Station) const;

	//vad nästa uppgradering kostar / false = max nivå eller finns inte
	UFUNCTION(BlueprintPure, Category="Hub")
	bool GetNextUpgradeCost(EWorkstation Station, FUpgradeCost& OutCost) const;
	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Hub")
	bool TryUpgradeWorkstation(EWorkstation Station, AMyPlayerState* Buyer = nullptr);

protected:
	virtual void BeginPlay() override;

private:
	//byn börjar på stage 1
	UPROPERTY(ReplicatedUsing=OnRep_VillageStage, VisibleAnywhere, Category="Hub")
	int32 VillageStage = 1;

	//0 = inte uppgraderad än
	UPROPERTY(ReplicatedUsing=OnRep_AnvilLevel, VisibleAnywhere, Category="Hub")
	int32 AnvilLevel = 0;

	UPROPERTY(ReplicatedUsing=OnRep_AlchemyLevel, VisibleAnywhere, Category="Hub")
	int32 AlchemyLevel = 0;

	UPROPERTY(ReplicatedUsing=OnRep_MagicStationLevel, VisibleAnywhere, Category="Hub")
	int32 MagicStationLevel = 0;

	UFUNCTION()
	void OnRep_VillageStage();

	UFUNCTION()
	void OnRep_AnvilLevel();

	UFUNCTION()
	void OnRep_AlchemyLevel();

	UFUNCTION()
	void OnRep_MagicStationLevel();

	//GroupCurrency på samma GameState
	UPROPERTY()
	UCurrencyComponent* GroupCurrency = nullptr;
	
	//körs när GroupCurrency ändras = bara servern binder
	UFUNCTION()
	void HandleCurrencyChanged(ECurrencyType Type, int32 NewAmount);
	
	UFUNCTION()
	void HandleRunCompleted(bool CompletedRun);
	
	int32 CalculateStage(int32 LightCrystals) const;
	
	void SetWorkstationLevel(EWorkstation Station, int32 NewLevel);

	//guld => spelarens plånbok / resten => gruppens
	UCurrencyComponent* GetWallet(ECurrencyType Type, AMyPlayerState* Buyer) const;
};