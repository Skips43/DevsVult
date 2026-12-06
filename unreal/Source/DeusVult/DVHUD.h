// The on-screen display: health and stamina bars, messages ("PARRY!"), enemy health
// over their heads, and a reminder of the controls. Drawn with simple text and boxes
// for now; a proper UI (UMG widgets) comes later.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DVHUD.generated.h"

UCLASS()
class DEUSVULT_API ADVHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float Fraction, const FLinearColor& Color, const FString& Label);
	void DrawCenteredText(const FString& Text, float CenterX, float Y, const FLinearColor& Color, float Scale);
};
