// The rules of the match: which character you play, which HUD you see, and the test
// arena with two barbarians that is built when the game starts.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DVGameMode.generated.h"

class ADVArena;

UCLASS()
class DEUSVULT_API ADVGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADVGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** "Press R to try again": fresh enemies, knight back at full health. */
	void RestartFight();

	/** Build the code-made test arena. Turn off once you fight in a real level. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	bool bBuildTestArena = true;

	UPROPERTY(EditAnywhere, Category = "Arena")
	int32 EnemyCount = 2;

private:
	void SpawnEnemies();

	UPROPERTY(Transient)
	TObjectPtr<ADVArena> Arena;
};
