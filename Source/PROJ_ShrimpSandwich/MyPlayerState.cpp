// Fill out your copyright notice in the Description page of Project Settings.

#include "MyPlayerState.h"
#include "CurrencyComponent.h"

AMyPlayerState::AMyPlayerState()
{
	//guld per spelare
	Currency = CreateDefaultSubobject<UCurrencyComponent>(TEXT("Currency"));
}
