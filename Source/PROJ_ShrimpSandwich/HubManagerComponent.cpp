 // Fill out your copyright notice in the Description page of Project Settings.

#include "HubManagerComponent.h"
#include "RunManager.h"
#include "MyPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Engine/PostProcessVolume.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"


UHubManagerComponent::UHubManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHubManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UHubManagerComponent, VillageStage);
	DOREPLIFETIME(UHubManagerComponent, AnvilLevel);
	DOREPLIFETIME(UHubManagerComponent, AlchemyLevel);
	DOREPLIFETIME(UHubManagerComponent, MagicStationLevel);
}

void UHubManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	 
	//stage 1 från start
	ApplyStageVisual();

	//hitta GroupCurrency på samma GameState
	GroupCurrency = GetOwner()->FindComponentByClass<UCurrencyComponent>();

	if (!GroupCurrency)
	{
		UE_LOG(LogTemp, Warning, TEXT("HubManager: hittade ingen CurrencyComponent på %s"), *GetNameSafe(GetOwner()));
		return;
	}

	//bara servern bestämmer stage
	if (GetOwner()->HasAuthority())
	{
		GroupCurrency->OnCurrencyChanged.AddUniqueDynamic(this, &UHubManagerComponent::HandleCurrencyChanged);
	}
	
	//lyssna på när RM är klar
	if (URunManager* RunManager = GetOwner()->FindComponentByClass<URunManager>())
	{
		RunManager->OnRunCompleted.AddUniqueDynamic(this, &UHubManagerComponent::HandleRunCompleted);
	}

}
void UHubManagerComponent::OnRep_VillageStage()
{
	OnVillageStageChanged.Broadcast(VillageStage);
		ApplyStageVisual();
}


void UHubManagerComponent::OnRep_AnvilLevel()
{
	OnWorkstationUpgraded.Broadcast(EWorkstation::Anvil, AnvilLevel);
}

void UHubManagerComponent::OnRep_AlchemyLevel()
{
	OnWorkstationUpgraded.Broadcast(EWorkstation::Alchemy, AlchemyLevel);
}

void UHubManagerComponent::OnRep_MagicStationLevel()
{
	OnWorkstationUpgraded.Broadcast(EWorkstation::MagicStation, MagicStationLevel);
}

void UHubManagerComponent::HandleCurrencyChanged(ECurrencyType Type, int32 NewAmount)
{
	//bryr oss bara om LightCrystals
	if (Type != ECurrencyType::LightCrystals) return;

	const int32 NewStage = CalculateStage(NewAmount);
	
	if (NewStage <= VillageStage) return;

	VillageStage = NewStage;
	OnRep_VillageStage(); 
	GetOwner()->ForceNetUpdate();

	UE_LOG(LogTemp, Log, TEXT("HubManager: byn är nu stage %d"), VillageStage);
}

int32 UHubManagerComponent::CalculateStage(int32 LightCrystals) const
{
	int32 Stage = 1;

	for (int32 Threshold : StageThresholds)
	{
		if (LightCrystals >= Threshold)
		{
			Stage++;
		}
	}

	return Stage;
}

void UHubManagerComponent::ApplyStageVisual()
{
	//stage 1 = [0]
	const int32 Index = VillageStage - 1;

	if (!StageMaterials.IsValidIndex(Index) || !StageMaterials[Index])
	{
		UE_LOG(LogTemp, Warning, TEXT("HubManager: inget material för stage %d"), VillageStage);
		return;
	}

	//hitta byns post process volym via tag
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), APostProcessVolume::StaticClass(), VillagePPTag, Found);
	

	for (AActor* Actor : Found)
	{
		APostProcessVolume* Volume = Cast<APostProcessVolume>(Actor);
		if (!Volume) continue;

		TArray<FWeightedBlendable>& Blendables = Volume->Settings.WeightedBlendables.Array;

		//ta bort gamla stage material och låt andra vara (outline)
		Blendables.RemoveAll([this](const FWeightedBlendable& Blendable)
		{
			return StageMaterials.Contains(Cast<UMaterialInterface>(Blendable.Object));
		});
		
		Blendables.Add(FWeightedBlendable(1.f, StageMaterials[Index]));
	}
}

int32 UHubManagerComponent::GetWorkstationLevel(EWorkstation Station) const
{
	switch (Station)
	{
	case EWorkstation::Anvil:
		return AnvilLevel;
	case EWorkstation::Alchemy:
		return AlchemyLevel;
	case EWorkstation::MagicStation:
		return MagicStationLevel;
	default:
		return 0;
	}
}

bool UHubManagerComponent::IsWorkstationUnlocked(EWorkstation Station) const
{
	const FWorkstationSettings* Settings = Workstations.Find(Station);
	if (!Settings) return false; //inte inlagd i mapen

	return VillageStage >= Settings->UnlockStage;
}

bool UHubManagerComponent::GetNextUpgradeCost(EWorkstation Station, FUpgradeCost& OutCost) const
{
	const FWorkstationSettings* Settings = Workstations.Find(Station);
	if (!Settings) return false;

	//nivå 0 => kostnad [0], nivå 1 => [1] osv
	const int32 Level = GetWorkstationLevel(Station);
	if (!Settings->UpgradeCosts.IsValidIndex(Level)) return false; //max nivå

	OutCost = Settings->UpgradeCosts[Level];
	return true;
}

UCurrencyComponent* UHubManagerComponent::GetWallet(ECurrencyType Type, AMyPlayerState* Buyer) const
{
	if (Type == ECurrencyType::Gold)
	{
		return Buyer ? Buyer->Currency : nullptr;
	}
	return GroupCurrency;
}

bool UHubManagerComponent::TryUpgradeWorkstation(EWorkstation Station, AMyPlayerState* Buyer)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return false;

	if (!IsWorkstationUnlocked(Station))
	{
		UE_LOG(LogTemp, Log, TEXT("HubManager: %s är inte upplåst än"), *UEnum::GetValueAsString(Station));
		return false;
	}

	FUpgradeCost Cost;
	if (!GetNextUpgradeCost(Station, Cost))
	{
		UE_LOG(LogTemp, Log, TEXT("HubManager: %s är redan max nivå"), *UEnum::GetValueAsString(Station));
		return false;
	}

	UCurrencyComponent* Wallet = GetWallet(Cost.Currency, Buyer);
	if (!Wallet)
	{
		UE_LOG(LogTemp, Warning, TEXT("HubManager: hittade ingen plånbok för %s"), *UEnum::GetValueAsString(Cost.Currency));
		return false;
	}

	//har inte råd -> inget händer
	if (!Wallet->TrySpend(Cost.Currency, Cost.Amount))
	{
		UE_LOG(LogTemp, Log, TEXT("HubManager: har inte råd, kostar %d %s"), Cost.Amount, *UEnum::GetValueAsString(Cost.Currency));
		return false;
	}

	SetWorkstationLevel(Station, GetWorkstationLevel(Station) + 1);

	UE_LOG(LogTemp, Log, TEXT("HubManager: %s är nu nivå %d"), *UEnum::GetValueAsString(Station), GetWorkstationLevel(Station));
	return true;
}

void UHubManagerComponent::SetWorkstationLevel(EWorkstation Station, int32 NewLevel)
{
	//servern kör inte OnRep själv -> anropa manuellt
	switch (Station)
	{
	case EWorkstation::Anvil:
		AnvilLevel = NewLevel;
		OnRep_AnvilLevel();
		break;
	case EWorkstation::Alchemy:
		AlchemyLevel = NewLevel;
		OnRep_AlchemyLevel();
		break;
	case EWorkstation::MagicStation:
		MagicStationLevel = NewLevel;
		OnRep_MagicStationLevel();
		break;
	default:
		break;
	}

	GetOwner()->ForceNetUpdate();
}

void UHubManagerComponent::HandleRunCompleted(bool CompletedRun)
{
	if (!GetOwner()->HasAuthority()) return;

	const int32 Gold = CompletedRun ? RunGoldReward : FMath::RoundToInt(RunGoldReward * RunFailGoldPercent);
	const int32 Crystals = CompletedRun ? RunCrystalReward : RunFailCrystalReward;
	
	AGameStateBase* GameState = Cast<AGameStateBase>(GetOwner());
	if (!GameState) return;

	//alla spelare får samma guld
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AMyPlayerState* MyPlayerState = Cast<AMyPlayerState>(PlayerState))
		{
			if (MyPlayerState->Currency)
			{
				MyPlayerState->Currency->AddCurrency(ECurrencyType::Gold, Gold);
			}
		}
	}

	//crystals till gruppen
	if (GroupCurrency)
	{
		GroupCurrency->AddCurrency(ECurrencyType::LightCrystals, Crystals);
	}
	UE_LOG(LogTemp, Warning, TEXT("HubManager: run klar (vann: %d), %d guld per spelare + %d crystals"), CompletedRun, Gold, Crystals);
}