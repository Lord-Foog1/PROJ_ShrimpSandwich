// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemySpawner.h"
#include "BaseEnemy.h"
#include "GameManager.h"
#include "MyGameState.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/Level.h"

bool UEnemySpawner::IsServer() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_Client;
}


//Start: spara settings och hitta spawn points också att göra om weights till antal, räkna modifiers. 
void UEnemySpawner::StartRound(const FEnemySpawnSettings& InSettings)
{
	if (!IsServer())
	{
		return;
	}
	
	if (!Cast<AMyGameState>(GetWorld()->GetGameState())->RunManager->OnRoundCompleted.IsBound())
	{
		Cast<AMyGameState>(GetWorld()->GetGameState())->RunManager->OnRoundCompleted.AddDynamic(this, &UEnemySpawner::EndRound);
	}
	
	StopRound();
	
	Settings = InSettings;
	SpawnedCount = 0;
	AliveCount = 0;
	bCleared = false;
	bRoundEnded = false;
	AliveEnemies.Reset();
	
	FindSpawnPoints();
	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: inga spawn points hittades"));
		return;
	}
	
	bRoundActive = true;
	
	//Infinite, spawna tills EndRound
	if (Settings.SpawnMode == EEnemySpawnMode::Infinite)
	{
		TotalToSpawn = 0;
		
		if (!PickEnemyClassInfinite())
		{
			UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: inga fiender med weight i Settings"));
			bRoundActive = false;
			return;
		}
		
		UE_LOG(LogTemp, Log, TEXT("EnemySpawner: %d spawn points, infinite"), SpawnPoints.Num());
		ScheduleNextSpawn();
		return;
	}
	
	TotalToSpawn = Settings.TotalEnemyCount;
	
	ConvertWeightsToCounts();
	EnsureCountsMatchTotal();
	SetupModifiers();
	
	UE_LOG(LogTemp, Log, TEXT("EnemySpawner: %d spawn points, %d fiender"), SpawnPoints.Num(), TotalToSpawn);
	
	if (TotalToSpawn <= 0)
	{
		CheckAllCleared();
		return;
	}
	
	ScheduleNextSpawn();
}

void UEnemySpawner::StopRound()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
	}
	bRoundActive = false;
	SpawnInfos.Empty();
}

// vikt -> andel -> antal 
void UEnemySpawner::ConvertWeightsToCounts()
{
	SpawnInfos.Empty();
	
	float TotalWeight = 0.f;
	for (const TPair<TSubclassOf<ABaseEnemy>, FEnemySpawnEntry>& Pair : Settings.Enemies)
	{
		if (Pair.Key && Pair.Value.Weight > 0.f)
		{
			TotalWeight += Pair.Value.Weight;
		}
	}
	
	if (TotalWeight <= 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: inga fiender med weight i Settings"));
		return;
	}
	
	for (const TPair<TSubclassOf<ABaseEnemy>, FEnemySpawnEntry>& Pair : Settings.Enemies)
	{
		if (!Pair.Key || Pair.Value.Weight <= 0.f)
		{
			continue;
		}
		
		FEnemySpawnInfo Info;
		Info.EnemyClass = Pair.Key;
		Info.RemainingCount = FMath::RoundHalfFromZero(TotalToSpawn * (Pair.Value.Weight / TotalWeight));
		SpawnInfos.Add(Info);
	}
}

//RM säger att rundan är slut = sluta spawna + döda alla som lever. 
void UEnemySpawner::EndRound(int RoundNumber, bool WonRound)
{
	if (!IsServer())
	{
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: EndRound, runda %d, vann: %d"), RoundNumber, WonRound);
	StopRound();
	bRoundEnded = true;
	bCleared = true;
	
	KillAllEnemies();
}

//kopia av listan eftersom HandleEnemyDied tar bort ur den medan vi loopar
void UEnemySpawner::KillAllEnemies()
{
	TArray<TWeakObjectPtr<ABaseEnemy>> ToKill = AliveEnemies;
	AliveEnemies.Reset();
	
	for (const TWeakObjectPtr<ABaseEnemy>& Enemy : ToKill)
	{
		if (Enemy.IsValid())
		{
			Enemy->Destroy();
		}
	}
	
	AliveCount = 0;
}

//avrundning kan ge för många eller för få justera tills summan = totalen
void UEnemySpawner::EnsureCountsMatchTotal()
{
	if (SpawnInfos.Num() == 0)
	{
		return;
	}
	
	int32 Sum = 0;
	for (const FEnemySpawnInfo& Info : SpawnInfos)
	{
		Sum += Info.RemainingCount;
	}
	
	//För många: ta bort från en random typ som har några kvar
	while (Sum > TotalToSpawn)
	{
		FEnemySpawnInfo& Info = SpawnInfos[FMath::RandRange(0, SpawnInfos.Num() - 1)];
		if (Info.RemainingCount > 0)
		{
			Info.RemainingCount--;
			Sum--;
		}
	}
	
	//För få: lägg till på en random typ
	while (Sum < TotalToSpawn)
	{
		SpawnInfos[FMath::RandRange(0, SpawnInfos.Num() - 1)].RemainingCount++;
		Sum++;
	}
}

//För varje modifier: hur många kan få den o hur många ska få den
void UEnemySpawner::SetupModifiers()
{
	
	for (FEnemySpawnInfo& Info : SpawnInfos)
	{
		Info.ModifierCounters.Empty();
		
		const FEnemySpawnEntry* Entry = Settings.Enemies.Find(Info.EnemyClass);
		if (!Entry)
		{
			continue;
		}
		
		for (const TPair<TSubclassOf<UActorComponent>, float>& Pair : Entry->Modifiers)
		{
			if (!Pair.Key)
			{
				continue;
			}
			
			FModifierCounter Counter;
			Counter.EligibleLeft = Info.RemainingCount;
			Counter.Remaining = FMath::RoundHalfFromZero(Counter.EligibleLeft * FMath::Clamp(Pair.Value, 0.f, 1.f));
			Info.ModifierCounters.Add(Pair.Key, Counter);
		
			UE_LOG(LogTemp, Log, TEXT("EnemySpawner: %s får %s på %d st"), *GetNameSafe(Info.EnemyClass), *GetNameSafe(Pair.Key), Counter.Remaining);
		}
	}
}

//välj fiendetyp o sedan dens modifiers
TSubclassOf<ABaseEnemy> UEnemySpawner::ConstructEnemy(TArray<TSubclassOf<UActorComponent>>& OutModifiers)
{
	OutModifiers.Reset();
	
	//Infinite: vanlig chans för både fiende och modifiers
	if (Settings.SpawnMode == EEnemySpawnMode::Infinite)
	{
		const TSubclassOf<ABaseEnemy> EnemyClass = PickEnemyClassInfinite();
		if (!EnemyClass)
		{
			return nullptr;
		}
		
		if (const FEnemySpawnEntry* Entry = Settings.Enemies.Find(EnemyClass))
		{
			for (const TPair<TSubclassOf<UActorComponent>, float>& Pair : Entry->Modifiers)
			{
				if (Pair.Key && FMath::FRand() < Pair.Value)
				{
					OutModifiers.Add(Pair.Key);
				}
			}
		}
		return EnemyClass;
	} 
	//FixedCount: kortleken
	const TSubclassOf<ABaseEnemy> EnemyClass = PickEnemyClass();
	if (!EnemyClass)
	{
		return nullptr;
	}
	
	//hitta typens räknare
	FEnemySpawnInfo* Info = SpawnInfos.FindByPredicate([&EnemyClass](const FEnemySpawnInfo& SpawnInfo)
	{
		return SpawnInfo.EnemyClass == EnemyClass;
	});
	
	if (!Info)
	{
		return EnemyClass;
	}
	
	for (TPair<TSubclassOf<UActorComponent>, FModifierCounter>& Pair : Info->ModifierCounters)
	{
		if (RollForModifier(Pair.Value.Remaining, Pair.Value.EligibleLeft))
		{
			OutModifiers.Add(Pair.Key);
		}
		Pair.Value.EligibleLeft--;
	}
	
	return EnemyClass;
}

//weighted efter vad som är KVAR ( kvar / totalt kvar). Vald typ -1 och de andra +1 på räknaren
TSubclassOf<ABaseEnemy> UEnemySpawner::PickEnemyClass()
{
	int32 TotalRemaining = 0;
	for (const FEnemySpawnInfo& Info : SpawnInfos)
	{
		TotalRemaining += FMath::Max(Info.RemainingCount, 0);
	}
	
	if (TotalRemaining <= 0)
	{
		return nullptr;
	}
	
	int32 Roll = FMath::RandRange(1, TotalRemaining);
	int32 ChosenIndex = INDEX_NONE;
	
	for (int32 i = 0; i < SpawnInfos.Num(); i++)
	{
		if (SpawnInfos[i].RemainingCount <= 0)
		{
			continue;
		}
		
		Roll -= SpawnInfos[i].RemainingCount;
		if (Roll <= 0)
		{
			ChosenIndex = i;
			break;
		}
	}
	
	if (ChosenIndex == INDEX_NONE)
	{
		return nullptr;
	}
	
	for (int32 i = 0; i < SpawnInfos.Num(); i++)
	{
		if (i == ChosenIndex)
		{
			SpawnInfos[i].DecrementCount();
		}
		else
		{
			SpawnInfos[i].IncreaseCounter();
		}
	}
	
	return SpawnInfos[ChosenIndex].EnemyClass;
}

//Infinite: weight = chans varje gång (3 o 1 = 75% / 25%), inget tar slut
TSubclassOf<ABaseEnemy> UEnemySpawner::PickEnemyClassInfinite() const
{
	float TotalWeight = 0.f;
	for (const TPair<TSubclassOf<ABaseEnemy>, FEnemySpawnEntry>& Pair : Settings.Enemies)
	{
		if (Pair.Key && Pair.Value.Weight > 0.f)
		{
			TotalWeight += Pair.Value.Weight;
		}
	}
	
	if (TotalWeight <= 0.f)
	{
		return nullptr;
	}
	
	float Roll = FMath::FRandRange(0.f, TotalWeight);
	TSubclassOf<ABaseEnemy> LastValid = nullptr;
	
	for (const TPair<TSubclassOf<ABaseEnemy>, FEnemySpawnEntry>& Pair : Settings.Enemies)
	{
		if (!Pair.Key || Pair.Value.Weight <= 0.f)
		{
			continue;
		}
		
		LastValid = Pair.Key;
		Roll -= Pair.Value.Weight;
		if (Roll <= 0.f)
		{
			return Pair.Key;
		}
	}
	
	//avrundning, ta sista
	return LastValid;
}

// lika många kvar som fiender kvar = måste bli, annars chans = kvar / fiender kvar
bool UEnemySpawner::RollForModifier(int32& Remaining, int32 EnemiesLeft)
{
	if (Remaining <= 0 || EnemiesLeft <= 0)
	{
		return false;
	}
	
	if (Remaining >= EnemiesLeft)
	{
		Remaining--;
		return true;
	}
	
	const float Chance = static_cast<float>(Remaining) / static_cast<float>(EnemiesLeft);
	if (FMath::FRand() < Chance)
	{
		Remaining--;
		return true;
	}
	
	return false;
}

//Hitta alla spawn points i level
void UEnemySpawner::FindSpawnPoints()
{
	SpawnPoints.Reset();
	
	TSubclassOf<AActor> SpawnPointClass = Cast<UGameManager>(GetGameInstance())->SpawnPointClass;
	
	if (!SpawnPointClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: SpawnPointClass saknas i Game manager"));
		return;
	}
	
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), SpawnPointClass, Found);
	
	for (AActor* Point : Found)
	{
		SpawnPoints.Add(Point);
	}
}

//Nästa spawn är en random tid som är på min 0,05 s
void UEnemySpawner::ScheduleNextSpawn()
{
	const float MaxInterval = FMath::Max(Settings.MinSpawnInterval, Settings.MaxSpawnInterval);
	const float Delay = FMath::Max(FMath::FRandRange(Settings.MinSpawnInterval, MaxInterval), 0.05f);
	GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &UEnemySpawner::SpawnTick, Delay, false);
}

//Varje spawn: fullt = vänta lite, annars bestäm fiende, spawna, registrera och planera nästa
void UEnemySpawner::SpawnTick()
{
	const bool bInfinite = Settings.SpawnMode == EEnemySpawnMode::Infinite;
	if (!bRoundActive || (!bInfinite && SpawnedCount >= TotalToSpawn))
	{
		return;
	}
	
	if (AliveCount >= Settings.MaxAlive)
	{
		GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &UEnemySpawner::SpawnTick, 0.5f, false);
		return;
	}
	
	SpawnedCount++;
	
	TArray<TSubclassOf<UActorComponent>> EnemyModifiers;
	const TSubclassOf<ABaseEnemy> EnemyClass = ConstructEnemy(EnemyModifiers);
	
	if (EnemyClass)
	{
		if (ABaseEnemy* Enemy = SpawnEnemy(EnemyClass, EnemyModifiers))
		{
			RegisterEnemy(Enemy);
		}
	}
	
	//rundan stoppades under spawnen (t.ex spawn points försvann)
	if (!bRoundActive)
	{
		return;
	}
	
	if (bInfinite || SpawnedCount < TotalToSpawn)
	{
		ScheduleNextSpawn();
	}
	else
	{
		CheckAllCleared();
	}
}

//Spawna på en slumpad spawn point. Owner = spawn pointn så fienden hamnar i samma level som den ? 
ABaseEnemy* UEnemySpawner::SpawnEnemy(TSubclassOf<ABaseEnemy> EnemyClass, const TArray<TSubclassOf<UActorComponent>>& InModifiers)
{
	UWorld* World = GetWorld();
	if (!World || SpawnPoints.Num() == 0)
	{
		return nullptr;
	}
	
	//spawn points kan försvinna (layouten laddas ur) -> rensa bort döda
	SpawnPoints.RemoveAll([](const AActor* SpawnPoint)
	{
		return !IsValid(SpawnPoint);
	});
	
	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: spawn points försvann, stoppar rundan"));
		StopRound();
		return nullptr;
	}
	
	AActor* Point = SpawnPoints[FMath::RandRange(0, SpawnPoints.Num() - 1)];
	const FTransform SpawnTransform(Point->GetActorRotation(), Point->GetActorLocation());
	
	ABaseEnemy* Enemy = World->SpawnActorDeferred<ABaseEnemy>(EnemyClass, SpawnTransform, Point, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Enemy)
	{
		return nullptr;
	}
	
	for (const TSubclassOf<UActorComponent>& ModifierClass : InModifiers)
	{
		if (ModifierClass)
		{
			Enemy->AddComponentByClass(ModifierClass, false, FTransform::Identity, false);
		}
	}
	
	UGameplayStatics::FinishSpawningActor(Enemy, SpawnTransform);
	return Enemy;
}

//+1 levande och lyssna på dead. AddUnique så samma fiende inte räknas två gånger <3 pls god make this course end 
void UEnemySpawner::RegisterEnemy(ABaseEnemy* Enemy)
{
	if (!IsServer() || !Enemy)
	{
		return;
	}
	
	//rundan är slut => bort direkt
	if (bRoundEnded)
	{
		Enemy->Destroy();
		return;
	}
	
	AliveCount++;
	AliveEnemies.AddUnique(Enemy);
	Enemy->OnEnemyDied.AddUniqueDynamic(this, &UEnemySpawner::HandleEnemyDied);
}

//−1 levande och kolla "klart" nästa tick (så Big slimes små hinner registreras först)
void UEnemySpawner::HandleEnemyDied(ABaseEnemy* DeadEnemy)
{
	AliveCount = FMath::Max(AliveCount - 1, 0);
	AliveEnemies.Remove(DeadEnemy);
	
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UEnemySpawner::CheckAllCleared);
	}
}

//Alla spawnade och ingen lever = rundan klar (bara en gång) 
void UEnemySpawner::CheckAllCleared()
{
	if (!bRoundActive || bCleared)
	{
		return;
	}
	
	//Infinite blir aldrig "klar" av sig själv 
	if (Settings.SpawnMode == EEnemySpawnMode::Infinite)
	{
		return;
	}
	
	if (SpawnedCount >= TotalToSpawn && AliveCount <= 0)
	{
		bCleared = true;
		bRoundActive = false;
		
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(SpawnTimer);
		}
		
		OnEnemiesCleared.Broadcast();
	}
}