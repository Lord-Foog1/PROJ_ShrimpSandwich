// Fill out your copyright notice in the Description page of Project Settings.


#include "CurrencyComponent.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UCurrencyComponent::UCurrencyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

}

void UCurrencyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(UCurrencyComponent, Gold);
	DOREPLIFETIME(UCurrencyComponent, SoulGems);
	DOREPLIFETIME(UCurrencyComponent, LightCrystals);
	
}

void UCurrencyComponent::OnRep_Gold()
{
	OnCurrencyChanged.Broadcast(ECurrencyType::Gold, Gold);
}

void UCurrencyComponent::OnRep_SoulGems()
{
	OnCurrencyChanged.Broadcast(ECurrencyType::SoulGems, SoulGems);
}

void UCurrencyComponent::OnRep_LightCrystals()
{
	OnCurrencyChanged.Broadcast(ECurrencyType::LightCrystals, LightCrystals);
}

int32 UCurrencyComponent::GetAmount(ECurrencyType Type) const
{
	switch (Type)
	{
	case ECurrencyType::Gold:
		return Gold;
	case ECurrencyType::SoulGems:
		return SoulGems;
	case ECurrencyType::LightCrystals:
		return LightCrystals;
	default:
		return 0;
	}
}

bool UCurrencyComponent::CanAfford(ECurrencyType Type, int32 Amount) const
{
	return GetAmount(Type) >= Amount;
}

void UCurrencyComponent::AddCurrency(ECurrencyType Type, int32 Amount)
{
	//bara servern får ändra
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	if (Amount <= 0) return;

	SetAmount(Type, GetAmount(Type) + Amount);

	UE_LOG(LogTemp, Log, TEXT("Currency: +%d %s, har nu %d"), Amount, *UEnum::GetValueAsString(Type), GetAmount(Type));
}

bool UCurrencyComponent::TrySpend(ECurrencyType Type, int32 Amount)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return false;
	if (Amount < 0) return false;
	
	if (!CanAfford(Type, Amount)) return false;

	SetAmount(Type, GetAmount(Type) - Amount);
	return true;
}

void UCurrencyComponent::SetAmount(ECurrencyType Type, int32 NewAmount)
{
	NewAmount = FMath::Max(NewAmount, 0); 

	//servern kör inte OnRep själv => anropa manuellt
	switch (Type)
	{
	case ECurrencyType::Gold:
		Gold = NewAmount;
		OnRep_Gold();
		break;
	case ECurrencyType::SoulGems:
		SoulGems = NewAmount;
		OnRep_SoulGems();
		break;
	case ECurrencyType::LightCrystals:
		LightCrystals = NewAmount;
		OnRep_LightCrystals();
		break;
	default:
		break;
	}
	
	GetOwner()->ForceNetUpdate();
}