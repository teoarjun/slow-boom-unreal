#include "SBGame.h"
#include "SBAutoTest.h"
#include "SBCamera.h"
#include "SBMissile.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* SaveSlot = TEXT("SlowBoom");
}

// --- Controller --------------------------------------------------------------

void ASBController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void ASBController::SetupInputComponent()
{
	Super::SetupInputComponent();
	Context = NewObject<UInputMappingContext>(this);
	auto Action = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		Actions.Add(Name, A);
		return A;
	};
	UInputAction* MoveA = Action(TEXT("Move"), EInputActionValueType::Axis2D);
	UInputAction* LookA = Action(TEXT("Look"), EInputActionValueType::Axis2D);
	UInputAction* StickA = Action(TEXT("Stick"), EInputActionValueType::Axis2D);
	UInputAction* FireA = Action(TEXT("Fire"), EInputActionValueType::Boolean);
	UInputAction* JumpA = Action(TEXT("Jump"), EInputActionValueType::Boolean);
	UInputAction* BoostA = Action(TEXT("Boost"), EInputActionValueType::Boolean);
	UInputAction* FaceA = Action(TEXT("Face"), EInputActionValueType::Boolean);

	// Keys give +X; swizzle turns that into +Y, negate flips it.
	auto MoveKey = [&](FKey Key, bool bForward, bool bNegative)
	{
		FEnhancedActionKeyMapping& Map = Context->MapKey(MoveA, Key);
		if (bForward) { Map.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context)); }
		if (bNegative) { Map.Modifiers.Add(NewObject<UInputModifierNegate>(Context)); }
	};
	MoveKey(EKeys::W, true, false);
	MoveKey(EKeys::Up, true, false);
	MoveKey(EKeys::S, true, true);
	MoveKey(EKeys::Down, true, true);
	MoveKey(EKeys::D, false, false);
	MoveKey(EKeys::Right, false, false);
	MoveKey(EKeys::A, false, true);
	MoveKey(EKeys::Left, false, true);
	for (const TPair<UInputAction*, FKey>& P : { TPair<UInputAction*, FKey>(MoveA, EKeys::Gamepad_Left2D), TPair<UInputAction*, FKey>(StickA, EKeys::Gamepad_Right2D) })
	{
		Context->MapKey(P.Key, P.Value).Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
	}
	Context->MapKey(LookA, EKeys::Mouse2D);
	for (FKey K : { EKeys::LeftMouseButton, EKeys::F, EKeys::Gamepad_RightTrigger }) { Context->MapKey(FireA, K); }
	for (FKey K : { EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }) { Context->MapKey(JumpA, K); }
	for (FKey K : { EKeys::LeftShift, EKeys::Gamepad_LeftShoulder }) { Context->MapKey(BoostA, K); }
	for (FKey K : { EKeys::V, EKeys::Gamepad_FaceButton_Top }) { Context->MapKey(FaceA, K); }

	if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Sub->AddMappingContext(Context, 0);
	}
	UEnhancedInputComponent* In = CastChecked<UEnhancedInputComponent>(InputComponent);
	In->BindActionValueLambda(LookA, ETriggerEvent::Triggered, [this](const FInputActionValue& V) { Look += V.Get<FVector2D>() * 1.96 * MouseSensitivity; });
	In->BindActionValueLambda(FireA, ETriggerEvent::Started, [this](const FInputActionValue&) { bFire = true; });
	In->BindActionValueLambda(JumpA, ETriggerEvent::Started, [this](const FInputActionValue&) { bJump = true; });
	for (FKey K : { EKeys::Enter, EKeys::Escape, EKeys::R, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Gamepad_Special_Right, EKeys::Gamepad_Special_Left })
	{
		InputComponent->BindKey(K, IE_Pressed, this, &ASBController::OnKey);
	}
}

void ASBController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (const UEnhancedPlayerInput* Input = Cast<UEnhancedPlayerInput>(PlayerInput))
	{
		Move = Input->GetActionValue(Actions[TEXT("Move")]).Get<FVector2D>().GetClampedToMaxSize(1.0);
		Stick = Input->GetActionValue(Actions[TEXT("Stick")]).Get<FVector2D>();
		bBoost = Input->GetActionValue(Actions[TEXT("Boost")]).Get<bool>();
		bFrontView = Input->GetActionValue(Actions[TEXT("Face")]).Get<bool>();
	}
	Look += Stick * 180.0 * SB::RealDelta();
}

void ASBController::OnKey(FKey Key)
{
	ASBGameMode* G = GetWorld()->GetAuthGameMode<ASBGameMode>();
	if (!G)
	{
		return;
	}
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Left) { G->ShowMenu(); }
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_Special_Right) { G->Confirm(); }
	else if (Key == EKeys::R && G->Mission && G->Screen != ESBScreen::Menu) { G->Play(G->Mission->Level); }
	else if (G->Screen == ESBScreen::Menu)
	{
		if (Key == EKeys::One) { G->Play(0); }
		if (Key == EKeys::Two) { G->Play(1); }
		if (Key == EKeys::Three) { G->Play(2); }
	}
}

// --- Game mode ---------------------------------------------------------------

ASBGameMode::ASBGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ASBHero::StaticClass();
	PlayerControllerClass = ASBController::StaticClass();
	HUDClass = ASBHud::StaticClass();
}

void ASBGameMode::StartPlay()
{
	Super::StartPlay();
	Save = Cast<USBSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0));
	if (!Save)
	{
		Save = NewObject<USBSave>(this);
	}
	Camera = GetWorld()->SpawnActor<ASBCamera>();
	ShowMenu();
	if (FParse::Param(FCommandLine::Get(), TEXT("SBAutoTest")))
	{
		GetWorld()->SpawnActor<ASBAutoTest>();
	}
}

void ASBGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ResultDelay -= SB::RealDelta();
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PC->GetViewTarget() != Camera)
		{
			PC->SetViewTarget(Camera);
		}
	}
}

void ASBGameMode::Begin(int32 Level)
{
	if (Mission)
	{
		Mission->Destroy();
	}
	ASBHero* Hero = Cast<ASBHero>(UGameplayStatics::GetPlayerPawn(this, 0));
	check(Hero);
	Mission = GetWorld()->SpawnActor<ASBMission>();
	Mission->Setup(Level, Hero, Camera);
}

void ASBGameMode::ShowMenu()
{
	Begin(0);  // street one is the backdrop
	Mission->Hero->bActive = false;
	Mission->SetActorTickEnabled(false);
	Camera->SetMode(ESBCameraMode::Menu, false);
	Screen = ESBScreen::Menu;
}

void ASBGameMode::Play(int32 Level)
{
	Begin(FMath::Clamp(Level, 0, SBLevels::Count - 1));
	Screen = ESBScreen::Playing;
}

void ASBGameMode::OnFinished(const FSBResult& R)
{
	Screen = ESBScreen::Result;
	ResultDelay = 1.6;
	if (R.bWon)
	{
		int32& Best = Save->BestStars.FindOrAdd(R.Level);
		Best = FMath::Max(Best, R.Stars);
		if (!bTesting)
		{
			UGameplayStatics::SaveGameToSlot(Save, SaveSlot, 0);
		}
	}
}

void ASBGameMode::Confirm()
{
	if (Screen == ESBScreen::Menu)
	{
		Play(0);
	}
	else if (Screen == ESBScreen::Result && ResultDelay <= 0.0)
	{
		const FSBResult R = Mission->Result;
		if (R.bWon && R.Level == SBLevels::Count - 1) { ShowMenu(); }
		else { Play(R.bWon ? R.Level + 1 : R.Level); }
	}
}

// --- HUD ---------------------------------------------------------------------

namespace
{
	const FLinearColor Amber = SB::Hex(TEXT("ffc928")), Sky = SB::Hex(TEXT("4fd8ff")), Red = SB::Hex(TEXT("ff4a3d")), Ivory = SB::Hex(TEXT("fff8ea"));
	FString Clock(double T) { const int32 N = FMath::CeilToInt(T); return FString::Printf(TEXT("%d:%02d"), N / 60, N % 60); }
	FString StarText(int32 N) { return FString::Printf(TEXT("%d / 3 stars"), N); }
}

void ASBHud::Text(const FString& T, double X, double Y, double Size, const FLinearColor& C, double Align)
{
	UFont* F = GEngine->GetLargeFont();
	float W = 0, H = 0;
	GetTextSize(T, W, H, F, 1.0f);
	const double K = Size * S / FMath::Max(H, 1.0f);
	DrawText(T, FLinearColor(0, 0, 0, 0.6f), X - W * K * Align + 2 * S, Y + 2 * S, F, K);
	DrawText(T, C, X - W * K * Align, Y, F, K);
}

void ASBHud::Bar(double X, double Y, double W, double H, double Fill, const FLinearColor& C)
{
	DrawRect(FLinearColor(0.02f, 0.02f, 0.06f, 0.6f), X, Y, W * S, H * S);
	DrawRect(C, X, Y, W * S * FMath::Clamp(Fill, 0.0, 1.0), H * S);
}

void ASBHud::DrawHUD()
{
	Super::DrawHUD();
	const ASBGameMode* G = GetWorld()->GetAuthGameMode<ASBGameMode>();
	if (!G || !Canvas)
	{
		return;
	}
	S = Canvas->ClipY / 1080.0;
	if (G->Screen == ESBScreen::Menu) { DrawMenu(*G); }
	else if (G->Mission)
	{
		if (G->Screen == ESBScreen::Playing || G->ResultDelay > 0.0) { DrawPlay(*G->Mission); }
		else { DrawResult(G->Mission->Result); }
	}
}

void ASBHud::DrawPlay(const ASBMission& M)
{
	const double W = Canvas->ClipX, H = Canvas->ClipY, Edge = 48 * S;
	Text(Clock(M.TimeLeft), W * 0.5, 30 * S, 54, M.TimeLeft < 10 ? Red : Ivory, 0.5);
	Text(FString::Printf(TEXT("MISSILES  %d"), M.Missiles), Edge, H - 130 * S, 34, Amber);
	Bar(Edge, H - 80 * S, 300, 12, M.Hero->Health / ASBHero::MaxHealth, Red);
	Bar(Edge, H - 60 * S, 300, 12, M.Meter, Sky);
	Text(FString::Printf(TEXT("GOONS  %d / %d"), M.GoonsDown, M.GoonsNeeded()), W - Edge, 34 * S, 34, Ivory, 1.0);
	if (M.Hero->bActive)
	{
		DrawRect(Ivory, W * 0.5 - 2 * S, H * 0.5 - 12 * S, 4 * S, 24 * S);
		DrawRect(Ivory, W * 0.5 - 12 * S, H * 0.5 - 2 * S, 24 * S, 4 * S);
	}
	if (M.Missile)
	{
		Bar(W * 0.5 - 150 * S, H - 80 * S, 300, 10, M.Missile->Fuel / ASBMissile::MaxFuel, Amber);
		Text(TEXT("Steer with the mouse. Click to detonate."), W * 0.5, H - 60 * S, 24, Ivory, 0.5);
	}
	if (M.Bomb && M.Bomb->Progress > 0.0)
	{
		Text(TEXT("DEFUSING"), W * 0.5, H * 0.62, 30, Sky, 0.5);
		Bar(W * 0.5 - 150 * S, H * 0.62 + 40 * S, 300, 14, M.Bomb->Progress / ASBBomb::Need, Sky);
	}
	if (M.NoticeLeft > 0.0) { Text(M.Notice.ToString(), W * 0.5, 110 * S, 32, Amber, 0.5); }
	if (M.StarsLeft > 0.0) { Text(FString::Printf(TEXT("%d goons   %s"), M.LastKills, *StarText(M.LastStars)), W * 0.5, H * 0.3, 52, M.LastStars ? Amber : Ivory, 0.5); }
	if (M.Hero->SinceHurt < 0.25) { DrawRect(FLinearColor(1, 0, 0, 0.18f), 0, 0, W, H); }
}

void ASBHud::DrawMenu(const ASBGameMode& G)
{
	const double X = 110 * S, H = Canvas->ClipY;
	DrawRect(FLinearColor(0.02f, 0.015f, 0.06f, 0.55f), 0, 0, 760 * S, H);
	Text(TEXT("SLOW-BOOM"), X, H * 0.2, 120, Amber);
	Text(TEXT("One missile. Slow motion. Make it count."), X, H * 0.2 + 135 * S, 30, Ivory);
	for (int32 i = 0; i < SBLevels::Count; ++i)
	{
		const int32* Best = G.Save ? G.Save->BestStars.Find(i) : nullptr;
		Text(FString::Printf(TEXT("%d   %s"), i + 1, *SBLevels::Name(i).ToString()), X, H * 0.48 + i * 74 * S, 40, Ivory);
		if (Best) { Text(StarText(*Best), X + 48 * S, H * 0.48 + (i * 74 + 42) * S, 22, Amber); }
	}
	Text(TEXT("Press 1, 2 or 3 to play"), X, H * 0.78, 28, Sky);
	Text(TEXT("WASD move   Mouse aim and steer   Click fire   Shift boost"), X, H * 0.78 + 50 * S, 22, Ivory);
	Text(TEXT("Space jump   V look at hero   R restart   Esc menu"), X, H * 0.78 + 80 * S, 22, Ivory);
}

void ASBHud::DrawResult(const FSBResult& R)
{
	const double X = 110 * S, H = Canvas->ClipY;
	DrawRect(FLinearColor(0.02f, 0.015f, 0.06f, 0.65f), 0, 0, Canvas->ClipX, H);
	Text(SBLevels::Name(R.Level).ToString(), X, H * 0.22, 30, R.bWon ? Sky : Red);
	Text(R.bWon ? TEXT("Mission complete") : TEXT("Mission failed"), X, H * 0.22 + 40 * S, 92, Ivory);
	Text(R.Why.ToString(), X, H * 0.22 + 155 * S, 32, Ivory);
	if (R.bWon) { Text(StarText(R.Stars), X, H * 0.5, 48, Amber); }
	Text(FString::Printf(TEXT("Goons %d/%d     Missiles %d     Biggest blast %d     Time left %s"), R.Kills, R.Total, R.Shots, R.Best, *Clock(R.TimeLeft)), X, H * 0.6, 30, Ivory);
	Text(R.bWon ? TEXT("Enter: continue     R: replay     Esc: menu") : TEXT("Enter: try again     Esc: menu"), X, H * 0.72, 30, Sky);
}
