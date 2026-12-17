#include "SBGame.h"
#include "SBArt.h"
#include "SBAutoTest.h"
#include "SBCamera.h"
#include "SBMissile.h"
#include "SBPeople.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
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
	const FLinearColor Ink = SB::Hex(TEXT("2a2060")), Amber = SB::Hex(TEXT("ffd02e")), Sky = SB::Hex(TEXT("45dcff")), Red = SB::Hex(TEXT("ff4d5e"));
	const FLinearColor Green = SB::Hex(TEXT("5fe36a")), Ivory = FLinearColor::White, Dim = SB::Hex(TEXT("d9dcff"));
	FText Say(const TCHAR* Key) { return SBArt::Say(Key); }
	FText Plain(const FString& T) { return FText::FromString(T); }
	FText Clock(double T) { const int32 N = FMath::CeilToInt(T); return Plain(FString::Printf(TEXT("%d:%02d"), N / 60, N % 60)); }
}

double ASBHud::Text(const FText& T, double X, double Y, double Size, const FLinearColor& C, double Align)
{
	const double Wide = SBArt::Measure(T.ToString(), Size * S).X;
	// The font carries tall headroom, hence the lift. A dark edge keeps text readable over a bright street.
	SBArt::Write(*Canvas, T.ToString(), FVector2D(X - Wide * Align, Y - Size * S * 0.18), Size * S, C, FMath::Max(Size * S * 0.05, 1.0));
	return Wide;
}

void ASBHud::Card(double X, double Y, double W, double H, double Radius, const FLinearColor& C)
{
	const double R = FMath::Min(Radius * S, H * 0.5);
	TArray<FCanvasUVTri> Fan;
	TArray<FVector2D> Edge;
	const FVector2D Corners[] = { { X + W - R, Y + H - R }, { X + R, Y + H - R }, { X + R, Y + R }, { X + W - R, Y + R } };
	for (int32 Q = 0; Q < 4; ++Q)
	{
		for (int32 i = 0; i <= 6; ++i)
		{
			const double A = (Q + i / 6.0) * UE_HALF_PI;
			Edge.Add(Corners[Q] + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R);
		}
	}
	for (int32 i = 0; i < Edge.Num(); ++i)
	{
		FCanvasUVTri T;
		T.V0_Pos = FVector2D(X + W * 0.5, Y + H * 0.5);
		T.V1_Pos = Edge[i];
		T.V2_Pos = Edge[(i + 1) % Edge.Num()];
		T.V0_Color = T.V1_Color = T.V2_Color = C;
		Fan.Add(T);
	}
	FCanvasTriangleItem Item(Fan, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ASBHud::Bar(double X, double Y, double W, double H, double Fill, const FLinearColor& C)
{
	Card(X - 4 * S, Y - 4 * S, W * S + 8 * S, H * S + 8 * S, 99, Ink);
	const double F = FMath::Clamp(Fill, 0.0, 1.0);
	if (F > 0.01)
	{
		Card(X, Y, FMath::Max(W * S * F, H * S), H * S, 99, C);
	}
}

void ASBHud::Icon(const TCHAR* Name, double X, double Y, double Size, const FLinearColor& C)
{
	if (UTexture2D* T = SBArt::Icon(Name))
	{
		DrawTexture(T, X - Size * S * 0.5, Y - Size * S * 0.5, Size * S, Size * S, 0, 0, 1, 1, C);
	}
}

void ASBHud::Stars(double X, double Y, double Size, int32 Count)
{
	for (int32 i = 0; i < 3; ++i)
	{
		Icon(i < Count ? TEXT("T_UI_Star_On") : TEXT("T_UI_Star_Off"), X + (i - 1) * Size * 1.1 * S, Y, Size);
	}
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

/** Diamond over the open gate or armed bomb, kept on screen, with the distance. */
void ASBHud::DrawGoal(const ASBMission& M)
{
	const AActor* Goal = M.Gate ? static_cast<AActor*>(M.Gate) : M.Bomb;
	if (!M.bReadyToExit || !Goal || !M.Hero->bActive)
	{
		return;
	}
	const FVector At = Goal->GetActorLocation() + FVector(0, 0, M.Gate ? 620 : 300);
	const FTransform View(PlayerOwner->PlayerCameraManager->GetCameraRotation(), PlayerOwner->PlayerCameraManager->GetCameraLocation());
	const FVector Local = View.InverseTransformPosition(At);
	FVector P = Project(At, false);
	const double Edge = 90 * S;
	if (Local.X <= 0.0) { P.X = Local.Y < 0.0 ? 0.0 : Canvas->ClipX; P.Y = Canvas->ClipY * 0.5; }
	P.X = FMath::Clamp(P.X, Edge, Canvas->ClipX - Edge);
	P.Y = FMath::Clamp(P.Y, Edge * 2.2, Canvas->ClipY - Edge * 2);
	Icon(TEXT("T_UI_Goal"), P.X, P.Y, 62);
	const int32 Metres = FMath::RoundToInt(FVector::Dist2D(M.Hero->GetActorLocation(), Goal->GetActorLocation()) / 100.0);
	Text(FText::Format(Say(TEXT("Hud.Metres")), Metres), P.X, P.Y + 30 * S, 28, Amber, 0.5);
}

void ASBHud::DrawPlay(const ASBMission& M)
{
	const double W = Canvas->ClipX, H = Canvas->ClipY, Edge = 54 * S;
	Text(Say(TEXT("Hero.Meera.Name")), Edge, 22 * S, 38, Ivory);
	Bar(Edge, 92 * S, 396, 28, M.Hero->Health / ASBHero::MaxHealth, M.Hero->Health < 35 ? Red : Green);
	Bar(Edge, 140 * S, 300, 16, M.Meter, Sky);
	Text(Say(M.Meter > 0.0 ? TEXT("Hud.SlowMo") : TEXT("Hud.SlowMoEmpty")), Edge, 158 * S, 24, Sky);

	Card(W * 0.5 - 117 * S, 27 * S, 234 * S, 90 * S, 22, Ink);
	Text(Clock(M.TimeLeft), W * 0.5, 30 * S, 56, M.TimeLeft < 20 ? Red : Ivory, 0.5);

	const double Count = Text(Plain(FString::Printf(TEXT("%d / %d"), M.GoonsDown, M.GoonsNeeded())), W - Edge, 30 * S, 48, Ivory, 1.0);
	Text(Say(TEXT("Hud.Goons")), W - Edge - Count - 22 * S, 42 * S, 32, Dim, 1.0);
	const double Left = Text(Plain(FString::Printf(TEXT("×%d"), M.Missiles)), W - Edge, 104 * S, 40, M.Missiles <= 2 ? Red : Amber, 1.0);
	Icon(TEXT("T_UI_Missile"), W - Edge - Left - 40 * S, 138 * S, 56);

	if (M.Hero->bActive)
	{
		Icon(TEXT("T_UI_Crosshair"), W * 0.5, H * 0.5, 64);
	}
	if (M.Missile)
	{
		const double Half = 190 * S, Arm = 40 * S, Thick = 5 * S;
		for (double X : { -1.0, 1.0 })
		{
			for (double Y : { -1.0, 1.0 })
			{
				const double Cx = W * 0.5 + X * Half, Cy = H * 0.5 + Y * Half;
				DrawRect(Ivory, X < 0 ? Cx : Cx - Arm, Cy - Thick * 0.5, Arm, Thick);
				DrawRect(Ivory, Cx - Thick * 0.5, Y < 0 ? Cy : Cy - Arm, Thick, Arm);
			}
		}
		const double Fuel = M.Missile->Fuel / ASBMissile::MaxFuel;
		Bar(W * 0.5 - 130 * S, H - 112 * S, 260, 12, Fuel, Fuel < 0.3 ? Red : Amber);
		Text(FText::Format(Say(TEXT("Hud.Fuel")), FMath::RoundToInt(Fuel * 100)), W * 0.5 - Half - 24 * S, H * 0.5 + 150 * S, 28, Sky, 1.0);
		Text(FText::Format(Say(TEXT("Hud.Time")), Plain(FString::Printf(TEXT("%.2f"), USBWorld::Get(this).TimeScale()))), W * 0.5 + Half + 24 * S, H * 0.5 + 150 * S, 28, Sky);
		Text(Say(TEXT("Hud.FlightHelp")), W * 0.5, H - 84 * S, 30, Ivory, 0.5);
	}
	else if (M.NoticeLeft > 0.0)
	{
		const double Wide = SBArt::Measure(M.Notice.ToString(), 34 * S).X + 80 * S;
		Card((W - Wide) * 0.5, H - 130 * S, Wide, 74 * S, 37, Ink);
		Text(M.Notice, W * 0.5, H - 122 * S, 34, Ivory, 0.5);
	}
	if (M.Bomb && M.Bomb->Progress > 0.0)
	{
		Text(Say(TEXT("Hud.Defusing")), W * 0.5, H * 0.6, 34, Sky, 0.5);
		Bar(W * 0.5 - 255 * S, H * 0.6 + 64 * S, 510, 26, M.Bomb->Progress / ASBBomb::Need, Sky);
	}
	if (M.StarsLeft > 0.0)
	{
		const double X = 300 * S, Y = H * 0.4;
		const TCHAR* Ranks[] = { TEXT("Shot.Rank0"), TEXT("Shot.Rank1"), TEXT("Shot.Rank2"), TEXT("Shot.Rank3") };
		if (M.LastKills > 0)
		{
			Text(Plain(FString::Printf(TEXT("×%d"), M.LastKills)), X, Y - 130 * S, 110, Amber, 0.5);
			Stars(X, Y + 130 * S, 64, M.LastStars);
		}
		Text(Say(M.LastKills ? Ranks[M.LastStars] : TEXT("Shot.Miss")), X, Y + 20 * S, 50, Ivory, 0.5);
	}
	DrawGoal(M);
	if (M.Hero->SinceHurt < 0.25) { DrawRect(FLinearColor(1, 0, 0, 0.18f), 0, 0, W, H); }
}

void ASBHud::DrawMenu(const ASBGameMode& G)
{
	const double X = 96 * S, H = Canvas->ClipY;
	Text(Say(TEXT("Game.Title")), X, H * 0.05, 150, Ivory);
	Text(Say(TEXT("Game.Tagline")), X, H * 0.05 + 246 * S, 36, Amber);
	for (int32 i = 0; i < SBLevels::Count; ++i)
	{
		const double Y = H * 0.36 + i * 136 * S;
		const int32* Best = G.Save ? G.Save->BestStars.Find(i) : nullptr;
		Card(X, Y + 8 * S, 720 * S, 114 * S, 24, SB::Hex(TEXT("171140")));
		Card(X, Y, 720 * S, 114 * S, 24, Ink);
		Text(Plain(FString::FromInt(i + 1)), X + 54 * S, Y + 12 * S, 60, Amber, 0.5);
		Text(SBLevels::Name(i), X + 104 * S, Y + 4 * S, 36, Ivory);
		Text(SBLevels::Place(i), X + 104 * S, Y + 62 * S, 25, Dim);
		Stars(X + 640 * S, Y + 57 * S, 38, Best ? *Best : 0);
	}
	Card(X, H * 0.76 + 8 * S, 450 * S, 100 * S, 24, SB::Hex(TEXT("b98a00")));
	Card(X, H * 0.76, 450 * S, 100 * S, 24, Amber);
	Text(Say(TEXT("Menu.Start")), X + 225 * S, H * 0.76 + 12 * S, 44, Ivory, 0.5);
	Text(Plain(FString::Printf(TEXT("1 / 2 / 3     WASD %s     Shift %s     Space %s     %s %s"), *Say(TEXT("Key.Move")).ToString(), *Say(TEXT("Key.Sprint")).ToString(), *Say(TEXT("Key.Jump")).ToString(), *Say(TEXT("Key.Fire.Cap")).ToString(), *Say(TEXT("Key.Fire")).ToString())), X, H * 0.91, 26, Ivory);
}

void ASBHud::DrawResult(const FSBResult& R)
{
	const double X = 110 * S, H = Canvas->ClipY;
	DrawRect(FLinearColor(Ink.R, Ink.G, Ink.B, 0.72f), 0, 0, Canvas->ClipX, H);
	const bool bFinale = R.Level == SBLevels::Count - 1;
	Text(SBLevels::Name(R.Level), X, H * 0.14, 38, R.bWon ? Sky : Red);
	Text(Say(!R.bWon ? TEXT("Result.Lose") : bFinale ? TEXT("Result.WinFinale") : TEXT("Result.Win")), X, H * 0.14 + 44 * S, 112, Ivory);
	Text(R.Why, X, H * 0.14 + 210 * S, 38, Dim);
	if (R.bWon) { Stars(X + 130 * S, H * 0.49, 104, R.Stars); }
	const TPair<const TCHAR*, FText> Facts[] = {
		{ TEXT("Result.Goons"), Plain(FString::Printf(TEXT("%d / %d"), R.Kills, R.Total)) }, { TEXT("Result.Missiles"), FText::AsNumber(R.Shots) },
		{ TEXT("Result.Best"), Plain(FString::Printf(TEXT("×%d"), R.Best)) }, { TEXT("Result.Time"), Clock(R.TimeLeft) } };
	for (int32 i = 0; i < 4; ++i)
	{
		Text(Say(Facts[i].Key), X + i * 310 * S, H * 0.6, 28, Dim);
		Text(Facts[i].Value, X + i * 310 * S, H * 0.6 + 40 * S, 52, Ivory);
	}
	Text(Plain(FString::Printf(TEXT("Enter: %s     Esc: %s"), *Say(!R.bWon ? TEXT("Result.Again") : bFinale ? TEXT("Result.Menu") : TEXT("Result.Next")).ToString(), *Say(TEXT("Result.Menu")).ToString())), X, H * 0.8, 34, Amber);
}
