#include "DVArena.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADVArena::ADVArena()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// The actor sits 100 cm above the ground (that's where the knight spawns),
	// so everything below is placed 100 cm lower.
	const float Ground = -100.f;

	// 60 x 60 meter floor, 1 meter thick, its top exactly at ground level.
	Floor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));
	Floor->SetupAttachment(Root);
	Floor->SetStaticMesh(Cube.Object);
	Floor->SetRelativeLocation(FVector(0.f, 0.f, Ground - 50.f));
	Floor->SetRelativeScale3D(FVector(60.f, 60.f, 1.f));
	Floor->SetMobility(EComponentMobility::Movable);

	// Six stone pillars, 4 meters tall, in a ring around the fight.
	for (int32 i = 0; i < 6; ++i)
	{
		const float Angle = 2.f * PI * i / 6.f + 0.3f;
		UStaticMeshComponent* Pillar = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Pillar%d"), i));
		Pillar->SetupAttachment(Root);
		Pillar->SetStaticMesh(Cylinder.Object);
		Pillar->SetRelativeLocation(FVector(FMath::Cos(Angle) * 1200.f, FMath::Sin(Angle) * 1200.f, Ground + 200.f));
		Pillar->SetRelativeScale3D(FVector(1.2f, 1.2f, 4.f));
		Pillar->SetMobility(EComponentMobility::Movable);
		Pillars.Add(Pillar);
	}

	// Late-afternoon sun.
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-35.f, -40.f, 0.f));
	Sun->SetIntensity(8.f);
	Sun->SetAtmosphereSunLight(true);

	Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(Root);

	// Light bouncing from the sky, updated live so it matches the sun.
	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->SetFogDensity(0.01f);
}
