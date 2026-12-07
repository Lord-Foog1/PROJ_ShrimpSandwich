// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RunManager.generated.h"

class ULevelStreamingDynamic;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldRise);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlatformShouldFall);

UCLASS(Blueprintable)
class PROJ_SHRIMPSANDWICH_API URunManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	FPlatformShouldRise PlatformShouldRise;
	FPlatformShouldFall PlatformShouldFall;
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Init", meta = (DisplayName = "Initialize"))
	void ReceiveInitialize();
	
	UFUNCTION(BlueprintCallable)
	TSoftObjectPtr<UWorld> ChooseNewLayout();
	
	UFUNCTION(BlueprintCallable)
	void LoadLayout(TSoftObjectPtr<UWorld> NewLayoutToLoad);
	
	UFUNCTION()
	void AttachToRoot();
	
	void StartMove(bool InShouldRise);
	void MoveLayout();
	void DeloadLayout();
	
	UFUNCTION(BlueprintCallable)
	void SetLevelActorsRoot(AActor* Root);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	TArray<TSoftObjectPtr<UWorld>> AllLayouts;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	TMap<TSoftObjectPtr<UWorld>, int> AllLayoutsWeighted;
	
private:
	UPROPERTY()
	ULevelStreamingDynamic* CurrentStreamingLevel = nullptr;
	
	UPROPERTY()
	AActor* LevelActorsRoot; // easiest if in persistent level
	
	FTimerHandle MoveLayoutTimerHandle;
	
	UPROPERTY(EditAnywhere, Category = "Layout")
	float LayoutMovingDistance = 30000.f;
	
	UPROPERTY(EditAnywhere, Category = "Layout")
	float MovementSpeed = 1000.f;
	
	UPROPERTY(EditAnywhere, Category = "Layout")
	float MoveAlpha = 0.1f;
	
	bool ShouldRise;
	FVector TargetLocation;
};