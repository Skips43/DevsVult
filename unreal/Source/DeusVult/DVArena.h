// A small test arena built entirely in code: a stone floor, some pillars, sun, sky and
// a little fog. It means the project needs no map file to start fighting.
// Later, real levels made in the editor will replace it.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DVArena.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMeshComponent;

UCLASS()
class DEUSVULT_API ADVArena : public AActor
{
	GENERATED_BODY()

public:
	ADVArena();

	/** Where the knight appears (this actor's own spot, just above the floor). */
	FVector GetPlayerStart() const { return GetActorLocation(); }

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Floor;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Pillars;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkyAtmosphereComponent> Sky;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UExponentialHeightFogComponent> Fog;
};
