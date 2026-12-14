// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

class UCurrencyComponent;

UCLASS()
class PROJ_SHRIMPSANDWICH_API AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	//spelarens eget guld
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Currency")
	UCurrencyComponent* Currency;
};
