// Fill out your copyright notice in the Description page of Project Settings.


#include "MyGameState.h"
#include "RunManager.h"

AMyGameState::AMyGameState()
{
	bReplicates = true;
	
	RunManager = CreateDefaultSubobject<URunManager>(TEXT("RunManager"));
	RoundManager = CreateDefaultSubobject<URoundManager>(TEXT("RoundManager"));
}

