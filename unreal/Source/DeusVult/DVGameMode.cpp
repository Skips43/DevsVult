#include "DVGameMode.h"

#include "DVArena.h"
#include "DVEnemy.h"
#include "DVHUD.h"
#include "DVKnight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ADVGameMode::ADVGameMode()
{
	DefaultPawnClass = ADVKnight::StaticClass();
	HUDClass = ADVHUD::StaticClass();
}

void ADVGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (!bBuildTestArena)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Arena = GetWorld()->SpawnActor<ADVArena>(ADVArena::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	SpawnEnemies();
}

AActor* ADVGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// A Player Start placed in the level wins. Otherwise start in the middle of the arena.
	AActor* Start = Super::ChoosePlayerStart_Implementation(Player);
	return Start ? Start : Arena.Get();
}

void ADVGameMode::SpawnEnemies()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 i = 0; i < EnemyCount; ++i)
	{
		// In front of the knight (who looks along +X), spread left and right.
		const float Side = (i % 2 == 0 ? 1.f : -1.f) * (200.f + 100.f * (i / 2));
		const FVector Location(600.f + 120.f * i, Side, 100.f);
		GetWorld()->SpawnActor<ADVEnemy>(ADVEnemy::StaticClass(), Location, FRotator(0.f, 180.f, 0.f), Params);
	}
}

void ADVGameMode::RestartFight()
{
	TArray<ADVEnemy*> Old;
	for (TActorIterator<ADVEnemy> It(GetWorld()); It; ++It)
	{
		Old.Add(*It);
	}
	for (ADVEnemy* Enemy : Old)
	{
		Enemy->Destroy();
	}
	SpawnEnemies();

	if (ADVKnight* Knight = Cast<ADVKnight>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Knight->Revive(Arena ? Arena->GetPlayerStart() : FVector(0.f, 0.f, 100.f));
	}
}
