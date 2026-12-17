#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "SBMission.h"
#include "SBGame.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** Keyboard, mouse and gamepad. Look and presses are held until the game consumes them. */
UCLASS()
class ASBController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	FVector2D TakeLook() { return Take(Look); }  ///< degrees since the last call: X right, Y up
	bool TakeFire() { return Take(bFire); }
	bool TakeJump() { return Take(bJump); }
	void PressFire() { bFire = true; }
	void ClearPresses() { Look = FVector2D::ZeroVector; bFire = bJump = false; }

	FVector2D Move = FVector2D::ZeroVector;  ///< X right, Y forward
	bool bBoost = false, bFrontView = false;

	UPROPERTY(Config) float MouseSensitivity = 1.0f;
private:
	template <typename T> static T Take(T& V) { T Old = V; V = T(EForceInit::ForceInitToZero); return Old; }
	static bool Take(bool& V) { const bool Old = V; V = false; return Old; }
	FVector2D Look = FVector2D::ZeroVector, Stick = FVector2D::ZeroVector;
	bool bFire = false, bJump = false;
	UPROPERTY() TObjectPtr<UInputMappingContext> Context;
	UPROPERTY() TMap<FName, TObjectPtr<UInputAction>> Actions;
	void OnKey(FKey Key);
};

UCLASS()
class USBSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() TMap<int32, int32> BestStars;
};

enum class ESBScreen : uint8 { Menu, Playing, Result };

/** Screen flow: menu, missions, results. */
UCLASS()
class ASBGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ASBGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaTime) override;
	void ShowMenu();
	void Play(int32 Level);
	void OnFinished(const FSBResult& Result);
	void Confirm();  ///< Enter: start, next mission or retry

	ESBScreen Screen = ESBScreen::Menu;
	double ResultDelay = 0.0;
	bool bTesting = false;  ///< never write the save file
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TObjectPtr<ASBCamera> Camera;
	UPROPERTY() TObjectPtr<USBSave> Save;
private:
	void Begin(int32 Level);
};

/** Canvas HUD. All text is Hindi, from data/strings_hi.csv. */
UCLASS()
class ASBHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
	double S = 1.0;  ///< scale from 1080p
	double Text(const FText& T, double X, double Y, double Size, const FLinearColor& C, double Align = 0.0);  ///< returns the width
	void Card(double X, double Y, double W, double H, double Radius, const FLinearColor& C);
	void Bar(double X, double Y, double W, double H, double Fill, const FLinearColor& C);
	void Icon(const TCHAR* Name, double X, double Y, double Size, const FLinearColor& C = FLinearColor::White);
	void Stars(double X, double Y, double Size, int32 Count);
	void DrawPlay(const ASBMission& M);
	void DrawGoal(const ASBMission& M);
	void DrawMenu(const ASBGameMode& G);
	void DrawResult(const FSBResult& R);
};
