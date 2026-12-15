// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CurrencyComponent.generated.h"

UENUM(BlueprintType)
enum class ECurrencyType : uint8
{
	Gold,		//per spelare => PlayerState
	SoulGems,	//delad => GameState
	LightCrystals,	//delad => GameState
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCurrencyChanged, ECurrencyType, Type, int32, NewAmount);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJ_SHRIMPSANDWICH_API UCurrencyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCurrencyComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	//HUD binder till denna
	UPROPERTY(BlueprintAssignable, Category="Currency")
	FOnCurrencyChanged OnCurrencyChanged;

	//ger valuta = bara servern
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Currency")
	void AddCurrency(ECurrencyType Type, int32 Amount);

	//försöker betala = true om det gick
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Currency")
	bool TrySpend(ECurrencyType Type, int32 Amount);

	UFUNCTION(BlueprintPure, Category="Currency")
	int32 GetAmount(ECurrencyType Type) const;

	UFUNCTION(BlueprintPure, Category="Currency")
	bool CanAfford(ECurrencyType Type, int32 Amount) const;
	
private:

	UPROPERTY(ReplicatedUsing=OnRep_Gold, VisibleAnywhere, Category="Currency")
	int32 Gold = 0;

	UPROPERTY(ReplicatedUsing=OnRep_SoulGems, VisibleAnywhere, Category="Currency")
	int32 SoulGems = 0;

	UPROPERTY(ReplicatedUsing=OnRep_LightCrystals, VisibleAnywhere, Category="Currency")
	int32 LightCrystals = 0;

	UFUNCTION()
	void OnRep_Gold();

	UFUNCTION()
	void OnRep_SoulGems();

	UFUNCTION()
	void OnRep_LightCrystals();
	
	void SetAmount(ECurrencyType Type, int32 NewAmount);
};