// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemySpawner.h"
#include "BaseEnemy.h"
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
void UEnemySpawner::StartRound(const FEnemySpawnSettings& InSettings, ULevel* InRoundLevel)
{
	if (!IsServer())
	{
		return;
	}
	
	StopRound();
	
	Settings = InSettings;
	RoundLevel = InRoundLevel;
	SpawnedCount = 0;
	AliveCount = 0;
	bCleared = false;
	
	FindSpawnPoints();
	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: inga spawn points hittades"));
		return;
	}
	
	bRoundActive = true;
	
	TotalToSpawn = Settings.EnemyCount;
	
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
	ModifierCounters.Empty();
}

// vikt -> andel -> antal 
void UEnemySpawner::ConvertWeightsToCounts()
{
	SpawnInfos.Empty();
	
	float TotalWeight = 0.f;
	for (const FEnemyWeight& Entry : Settings.EnemyWeights)
	{
		if (Entry.EnemyClass && Entry.Weight > 0.f)
		{
			TotalWeight += Entry.Weight;
		}
	}
	
	if (TotalWeight <= 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: inga fiender med weight i Settings"));
		return;
	}
	
	for (const FEnemyWeight& Entry : Settings.EnemyWeights)
	{
		if (!Entry.EnemyClass || Entry.Weight <= 0.f)
		{
			continue;
		}
		
		FEnemySpawnInfo Info;
		Info.EnemyClass = Entry.EnemyClass;
		Info.RemainingCount = FMath::RoundHalfFromZero(TotalToSpawn * (Entry.Weight / TotalWeight));
		SpawnInfos.Add(Info);
	}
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

//Får enemyn modifiern? tom AllowedClass = alla
bool UEnemySpawner::IsAllowed(const FEnemyModifierSettings& Modifier, TSubclassOf<ABaseEnemy> EnemyClass) const
{
	return EnemyClass && (!Modifier.AllowedClass || EnemyClass->IsChildOf(Modifier.AllowedClass.Get()));
}

//För varje modifier: hur många kan få den o hur många ska få den
void UEnemySpawner::SetupModifiers()
{
	ModifierCounters.Empty();
	
	for (const TPair<EEnemyModifier, FEnemyModifierSettings>& Pair : Settings.Modifiers)
	{
		FModifierCounter Counter;
		
		for (const FEnemySpawnInfo& Info : SpawnInfos)
		{
			if (IsAllowed(Pair.Value, Info.EnemyClass))
			{
				Counter.EligibleLeft += Info.RemainingCount;
			}
		}
		
		Counter.Remaining = FMath::RoundHalfFromZero(Counter.EligibleLeft * Pair.Value.Chance);
		ModifierCounters.Add(Pair.Key, Counter);
		
		UE_LOG(LogTemp, Log, TEXT("EnemySpawner: %s på %d st"), *UEnum::GetValueAsString(Pair.Key), Counter.Remaining);
	}
}

//välj fiendetyp o sedan kristall och Big
TSubclassOf<ABaseEnemy> UEnemySpawner::ConstructEnemy(TArray<EEnemyModifier>& OutModifiers)
{
	OutModifiers.Reset();
	
	const TSubclassOf<ABaseEnemy> EnemyClass = PickEnemyClass();
	if (!EnemyClass)
	{
		return nullptr;
	}
	
	for (TPair<EEnemyModifier, FModifierCounter>& Pair : ModifierCounters)
	{
		const FEnemyModifierSettings* Modifier = Settings.Modifiers.Find(Pair.Key);
		if (!Modifier || !IsAllowed(*Modifier, EnemyClass))
		{
			continue;
		}
		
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
	
	if (!Settings.SpawnPointClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: SpawnPointClass saknas i Settings"));
		return;
	}
	
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), Settings.SpawnPointClass, Found);
	
	for (AActor* Point : Found)
	{
		if (Point && (!RoundLevel || Point->GetLevel() == RoundLevel))
		{
			SpawnPoints.Add(Point);
		}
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
	if (!bRoundActive || SpawnedCount >= TotalToSpawn)
	{
		return;
	}
	
	if (AliveCount >= Settings.MaxAlive)
	{
		GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &UEnemySpawner::SpawnTick, 0.5f, false);
		return;
	}
	
	SpawnedCount++;
	
	TArray<EEnemyModifier> EnemyModifiers;
	const TSubclassOf<ABaseEnemy> EnemyClass = ConstructEnemy(EnemyModifiers);
	
	if (EnemyClass)
	{
		if (ABaseEnemy* Enemy = SpawnEnemy(EnemyClass, EnemyModifiers))
		{
			RegisterEnemy(Enemy);
		}
	}
	
	if (SpawnedCount < TotalToSpawn)
	{
		ScheduleNextSpawn();
	}
	else
	{
		CheckAllCleared();
	}
}

//Spawna på en slumpad spawn point. Owner = spawn pointn så fienden hamnar i samma level som den ? 
ABaseEnemy* UEnemySpawner::SpawnEnemy(TSubclassOf<ABaseEnemy> EnemyClass, const TArray<EEnemyModifier>& InModifiers)
{
	UWorld* World = GetWorld();
	if (!World || SpawnPoints.Num() == 0)
	{
		return nullptr;
	}
	
	AActor* Point = SpawnPoints[FMath::RandRange(0, SpawnPoints.Num() - 1)];
	const FTransform SpawnTransform(Point->GetActorRotation(), Point->GetActorLocation());
	
	ABaseEnemy* Enemy = World->SpawnActorDeferred<ABaseEnemy>(EnemyClass, SpawnTransform, Point, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Enemy)
	{
		return nullptr;
	}
	
	for (const EEnemyModifier Modifier : InModifiers)
	{
		const FEnemyModifierSettings* ModifierSettings = Settings.Modifiers.Find(Modifier);
		if (ModifierSettings && ModifierSettings->ComponentClass)
		{
			Enemy->AddComponentByClass(ModifierSettings->ComponentClass, false, FTransform::Identity, false);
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
	
	AliveCount++;
	Enemy->OnEnemyDied.AddUniqueDynamic(this, &UEnemySpawner::HandleEnemyDied);
}

//−1 levande och kolla "klart" nästa tick (så Big slimes små hinner registreras först)
void UEnemySpawner::HandleEnemyDied(ABaseEnemy* DeadEnemy)
{
	AliveCount = FMath::Max(AliveCount - 1, 0);
	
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