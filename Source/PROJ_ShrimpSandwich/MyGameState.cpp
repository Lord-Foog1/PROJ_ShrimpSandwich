// Fill out your copyright notice in the Description page of Project Settings.


#include "MyGameState.h"
#include "RunManager.h"

void AMyGameState::Multicast_SetLayout_Implementation(const TSoftObjectPtr<UWorld>& Layout)
{
	//UGameManager* GameManager = Cast<UGameManager>(GetWorld()->GetGameInstance());
	URunManager* RunManager = GetGameInstance()->GetSubsystem<URunManager>();
	RunManager->LoadLayout(Layout);
}