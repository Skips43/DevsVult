#include "DVHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "DVCombatRules.h"
#include "DVEnemy.h"
#include "DVKnight.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void ADVHUD::DrawHUD()
{
	Super::DrawHUD();
	const ADVKnight* Knight = Cast<ADVKnight>(GetOwningPawn());
	if (!Knight || !Canvas)
	{
		return;
	}
	using namespace DV::Tuning;

	DrawBar(40.f, 40.f, Knight->GetHealth() / PlayerMaxHealth, FLinearColor(0.75f, 0.08f, 0.08f), TEXT("HEALTH"));
	DrawBar(40.f, 70.f, Knight->GetStamina() / PlayerMaxStamina, FLinearColor(0.85f, 0.7f, 0.15f), TEXT("STAMINA"));
	if (Knight->GetLockTarget())
	{
		DrawText(TEXT("[LOCKED ON]"), FLinearColor::White, 40.f, 100.f, GEngine->GetSmallFont());
	}

	const FString Message = Knight->GetMessage();
	if (!Message.IsEmpty())
	{
		DrawCenteredText(Message, Canvas->ClipX * 0.5f, Canvas->ClipY * 0.28f, FLinearColor::White, 2.f);
	}

	DrawText(TEXT("WASD move | Shift sprint | Space roll | Left click light | F heavy"),
		FLinearColor(0.85f, 0.85f, 0.85f), 40.f, Canvas->ClipY - 70.f, GEngine->GetSmallFont());
	DrawText(TEXT("Right click block (tap just before a hit = PARRY) | Tab lock on | Esc stop playing"),
		FLinearColor(0.85f, 0.85f, 0.85f), 40.f, Canvas->ClipY - 50.f, GEngine->GetSmallFont());

	// Health over each enemy's head (only when it's in front of the camera).
	const APlayerController* PC = GetOwningPlayerController();
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}
	const FVector CamLocation = PC->PlayerCameraManager->GetCameraLocation();
	const FVector CamForward = PC->PlayerCameraManager->GetCameraRotation().Vector();
	for (TActorIterator<ADVEnemy> It(GetWorld()); It; ++It)
	{
		const ADVEnemy* Enemy = *It;
		const FVector Above = Enemy->GetActorLocation() + FVector(0.f, 0.f, 130.f);
		if (Enemy->IsDead() || FVector::DotProduct(Above - CamLocation, CamForward) <= 0.f)
		{
			continue;
		}
		const FVector Screen = Project(Above);
		FString Label = FString::Printf(TEXT("%.0f HP"), Enemy->GetHealth());
		if (Enemy->IsGuarding())
		{
			Label += TEXT(" (guard)");
		}
		else if (Enemy->IsStunned())
		{
			Label += TEXT(" (stunned!)");
		}
		if (Knight->GetLockTarget() == Enemy)
		{
			Label = TEXT("> ") + Label + TEXT(" <");
		}
		DrawCenteredText(Label, Screen.X, Screen.Y, FLinearColor::White, 1.f);
	}
}

void ADVHUD::DrawBar(float X, float Y, float Fraction, const FLinearColor& Color, const FString& Label)
{
	const float Width = 260.f;
	const float Height = 18.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Y, Width, Height);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
	DrawText(Label, FLinearColor::White, X + Width + 10.f, Y, GEngine->GetSmallFont());
}

void ADVHUD::DrawCenteredText(const FString& Text, float CenterX, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine->GetMediumFont();
	float TextWidth = 0.f;
	float TextHeight = 0.f;
	GetTextSize(Text, TextWidth, TextHeight, Font, Scale);
	DrawText(Text, Color, CenterX - TextWidth * 0.5f, Y, Font, Scale);
}
