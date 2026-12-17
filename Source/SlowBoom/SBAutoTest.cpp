#include "SBAutoTest.h"
#include "SBArt.h"
#include "SBCamera.h"
#include "SBGame.h"
#include "SBMissile.h"
#include "SBPeople.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "StaticMeshResources.h"
#include "UnrealClient.h"

using SB::Pos;

ASBAutoTest::ASBAutoTest() { PrimaryActorTick.bCanEverTick = true; }

ASBGameMode& ASBAutoTest::Game() const { return *GetWorld()->GetAuthGameMode<ASBGameMode>(); }
ASBMission& ASBAutoTest::M() const { return *Game().Mission; }

void ASBAutoTest::BeginPlay()
{
	Super::BeginPlay();
	Game().bTesting = true;
	FMath::RandInit(7);
	FParse::Value(FCommandLine::Get(), TEXT("SBShots="), ShotDir);
	Script();
}

void ASBAutoTest::Check(bool bOk, const FString& What)
{
	(bOk ? Passed : Failed)++;
	UE_LOG(LogSlowBoom, Display, TEXT("%s %s"), bOk ? TEXT("  ok   ") : TEXT("  FAIL "), *What);
}

void ASBAutoTest::Snap(const FString& Name)
{
	if (!ShotDir.IsEmpty())
	{
		FScreenshotRequest::RequestScreenshot(ShotDir / Name + TEXT(".png"), true, false);
	}
}

void ASBAutoTest::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Now = FPlatformTime::Seconds();
	if (LastFrame > 0.0) { Frames.Add((Now - LastFrame) * 1000.0); }
	LastFrame = Now;
	if (!Path.IsEmpty() && M().Missile)
	{
		while (Path.Num() > 1 && FVector::Dist(M().Missile->GetActorLocation(), Path[0]) < 350.0)
		{
			Path.RemoveAt(0);
		}
		M().Missile->Autopilot = Path[0];
	}
	if (At >= Steps.Num())
	{
		Frames.Sort();
		UE_LOG(LogSlowBoom, Display, TEXT("AUTOTEST frame time: typical %.1f ms, slowest 1%% over %.1f ms"), Frames[Frames.Num() / 2], Frames[Frames.Num() * 99 / 100]);
		UE_LOG(LogSlowBoom, Display, TEXT("AUTOTEST %d passed, %d failed"), Passed, Failed);
		SetActorTickEnabled(false);
		FPlatformMisc::RequestExitWithStatus(false, Failed ? 1 : 0);
		return;
	}
	FStep& S = Steps[At];
	if (!bBegun)
	{
		bBegun = true;
		Elapsed = 0.0;
		if (S.Begin) { S.Begin(); }
	}
	Elapsed += SB::RealDelta();
	const bool bDone = S.Done ? S.Done() : Elapsed >= S.Wait;
	if (!bDone && S.Done && Elapsed > S.Wait)
	{
		Check(false, FString::Printf(TEXT("step %d timed out"), At));
	}
	if (bDone || Elapsed > S.Wait)
	{
		++At;
		bBegun = false;
	}
}

void ASBAutoTest::Launch(const FVector& From, const TArray<FVector>& Route)
{
	ASBHero& H = *M().Hero;
	const FRotator Aim = (Route[0] - (From + FVector(0, 0, 160))).Rotation();
	H.Place(From, Aim.Yaw);
	H.AimPitch = Aim.Pitch;
	Before = M().GoonsDown;
	Path = Route;
	M().Fire(H.Feet() + FRotator(0, Aim.Yaw, 0).RotateVector(FVector(50, 28, 150)));
}

void ASBAutoTest::Shoot(const FVector& From, TFunction<TArray<FVector>()> Route, const FString& Tag)
{
	Do([=, this] { if (!M().bOver) { Launch(From, Route()); } }, 0.5);
	if (!Tag.IsEmpty()) { Do([=, this] { Snap(Tag + TEXT("_flight")); }, 0.05); }
	Until([this] { return M().bOver || !M().Missile; }, 25.0);
	if (!Tag.IsEmpty())
	{
		Do([] {}, 0.35);
		Do([=, this] { Snap(Tag + TEXT("_boom")); }, 0.6);
		Do([=, this] { Snap(Tag + TEXT("_after")); }, 0.1);
	}
	Until([this] { return M().bOver || M().Hero->bActive; }, 12.0);
	Do([this] { Kills = M().GoonsDown - Before; Path.Reset(); });
}

/** Beat stragglers one at a time until the mission can be finished. */
void ASBAutoTest::MopUp(int32 Tries)
{
	for (int32 i = 0; i < Tries; ++i)
	{
		Do([this]
		{
			if (M().bOver || M().bReadyToExit || M().Goons.IsEmpty()) { return; }
			const FVector P = M().Goons[0]->Feet();
			Launch(P + FVector(-1200, 0, 0), { P + FVector(0, 0, 90) });
		}, 0.3);
		Until([this] { return M().bOver || (!M().Missile && M().Hero->bActive); }, 30.0);
	}
}

void ASBAutoTest::Script()
{
	auto One = [](const FVector& P) { return [P] { return TArray<FVector>{ P }; }; };

	Do([] {}, 1.5);
	Do([this] { Snap(TEXT("menu")); }, 0.3);

	// #808080 must arrive as linear 0.22 (0x38), which is what M_SBToon expects.
	Do([this]
	{
		TSet<FString> Seen;
		const FColorVertexBuffer& B = SBArt::Mesh(TEXT("SM_ColourCheck"))->GetRenderData()->LODResources[0].VertexBuffers.ColorVertexBuffer;
		for (uint32 i = 0; i < B.GetNumVertices(); ++i) { Seen.Add(B.VertexColor(i).ToHex()); }
		Check(Seen.Contains(TEXT("383838FF")), TEXT("mesh colours survive the import: ") + FString::Join(Seen, TEXT(" ")));
	});

	// Movement, flight and slow motion
	Do([this] { Game().Play(0); }, 0.5);
	Do([this] { Snap(TEXT("street1")); Mark = M().TimeLeft; Before = int32(M().Hero->Feet().X); }, 0.1);
	Until([this] { M().Hero->AddMovementInput(FVector::ForwardVector); return Elapsed > 1.0; }, 2.0);
	Do([this]
	{
		Check(M().Hero->Feet().X - Before > 400.0, FString::Printf(TEXT("hero runs forward (%.1f m)"), (M().Hero->Feet().X - Before) / 100.0));
		Check(M().TimeLeft < Mark, TEXT("timer counts down"));
		Check(M().GoonsTotal == 24 && M().GoonsNeeded() == 18, TEXT("street 1 has 24 goons, 18 needed"));
		Launch(Pos(0, 0, 5), { Pos(0, 12, -60) });
	}, 0.5);
	Do([this]
	{
		Check(M().Missile != nullptr, TEXT("firing launches a missile"));
		Check(USBWorld::Get(this).TimeScale() < 0.5, FString::Printf(TEXT("time slows in flight (x%.2f)"), USBWorld::Get(this).TimeScale()));
		Check(M().Missile && FVector::Dist(M().Camera->GetActorLocation(), M().Missile->GetActorLocation()) < 500.0, TEXT("camera follows the missile"));
		Cast<ASBController>(UGameplayStatics::GetPlayerController(this, 0))->PressFire();
	}, 0.2);
	Do([this] { Check(!M().Missile, TEXT("second press detonates early")); Path.Reset(); });
	Until([this] { return M().Hero->bActive; }, 12.0);
	Do([] {}, 1.2);
	Do([this] { Check(FMath::IsNearlyEqual(USBWorld::Get(this).TimeScale(), 1.0, 0.01), TEXT("time returns to normal")); });

	// Street 1
	Do([this] { Game().Play(0); }, 0.4);
	Do([this] { M().Hero->Place(FVector(-300, 250, 10), -50); M().Hero->AimPitch = 0; }, 0.6);
	Do([this] { Snap(TEXT("shops")); }, 0.1);
	Do([this] { M().Hero->bActive = false; M().Hero->bFrontView = true; M().Hero->Place(FVector(-300, 0, 10), 180); }, 0.5);
	Do([this] { Snap(TEXT("hero")); }, 0.1);
	Do([this] { M().Hero->bActive = true; M().Hero->bFrontView = false; });
	Shoot(Pos(0, 0, -5), One(Pos(1.5, 0.9, -28)), TEXT("rickshaws"));
	Do([this]
	{
		Check(Kills >= 4, FString::Printf(TEXT("one missile on the rickshaws beats a group (%d)"), Kills));
		for (ASBBuilding* B : M().Buildings)
		{
			if (B->Cells.Y >= 3 && B->GetActorLocation().X > 3000 && B->GetActorLocation().X < 5000) { Target = B; }
		}
		CellsBefore = Target.IsValid() ? Target->CellsLeft() : 0;
	});
	Shoot(Pos(0, 0, -24), [this] { return TArray<FVector>{ Target->GetActorLocation() - Target->GetActorForwardVector() * 290 + FVector(0, 0, 200) }; }, TEXT("building"));
	Do([this] { Check(Target.IsValid() && Target->bBroken && Target->CellsLeft() < CellsBefore, FString::Printf(TEXT("building breaks (%d -> %d cells)"), CellsBefore, Target->CellsLeft())); });
	Shoot(Pos(0, 0, -32), One(Pos(-1, 0.9, -52)), TEXT("cars"));
	Do([this] { Check(Kills >= 4, FString::Printf(TEXT("car and gas chain (%d)"), Kills)); });
	Shoot(Pos(0, 0, -62), [] { return TArray<FVector>{ Pos(0, 1.6, -69), Pos(-0.3, 1.6, -75), Pos(-2, 1, -84) }; });
	Do([this] { Check(Kills >= 3, FString::Printf(TEXT("missile threads the gap in the wall (%d)"), Kills)); });
	Shoot(Pos(0, 0, -92), One(Pos(-0.5, 0.9, -113.5)));
	MopUp(4);
	Do([this] { Check(M().Gate->bOpen, FString::Printf(TEXT("gate opens at quota (%d/%d)"), M().GoonsDown, M().GoonsTotal)); M().Hero->Place(Pos(0, 0, -130), 0); }, 1.5);
	Do([this] { Snap(TEXT("gate")); }, 0.1);
	Until([this] { M().Hero->AddMovementInput(FVector::ForwardVector); return M().bOver; }, 4.0);
	Do([this] { Check(M().Result.bWon && M().Result.Stars >= 1, FString::Printf(TEXT("walking through the gate wins (%d stars, %d missiles)"), M().Result.Stars, M().Shots)); }, 2.0);
	Do([this] { Snap(TEXT("result")); }, 0.2);

	// Street 2
	Do([this] { Game().Play(1); }, 0.6);
	Do([this] { Snap(TEXT("street2")); Check(M().GoonsTotal == 29, TEXT("street 2 has 29 goons")); }, 0.1);
	Shoot(Pos(0, 0, -42), [] { return TArray<FVector>{ Pos(0, 3, -56), Pos(5, 2.5, -65), Pos(14, 2, -67.5), Pos(28, 0.9, -67.5) }; }, TEXT("corner"));
	Do([this] { Check(Kills >= 3, FString::Printf(TEXT("missile turns the corner into hidden goons (%d)"), Kills)); });

	// Losing
	Do([this] { Game().Play(0); M().TimeLeft = 0.3; }, 0.8);
	Do([this] { Check(M().bOver && !M().Result.bWon, TEXT("timer at zero loses")); Game().Play(0); }, 0.2);
	Do([this] { M().Hero->Hurt(200); }, 0.3);
	Do([this] { Check(M().bOver && !M().Result.bWon, TEXT("no health loses")); Game().Play(0); }, 0.2);
	Do([this] { M().Missiles = 0; }, 0.3);
	Do([this] { Check(M().bOver && !M().Result.bWon, TEXT("no missiles loses")); });

	// Airport
	Do([this] { Game().Play(2); }, 0.6);
	Do([this] { Snap(TEXT("airport")); Check(M().Hostages.Num() == 6 && M().Bomb && M().GoonsTotal == 27, TEXT("airport has a bomb, 6 hostages and 27 goons")); }, 0.1);
	Shoot(Pos(6, 0, -38), One(Pos(12, 1, -54)));
	Do([this] { Check(M().bOver && !M().Result.bWon, TEXT("blast near hostages fails")); Game().Play(2); }, 0.4);
	Shoot(Pos(7, 0, -44), One(Pos(0, 1.2, -50)));
	Do([this] { Check(M().bOver && !M().Result.bWon, TEXT("hitting the bomb fails")); Game().Play(2); }, 0.4);
	Shoot(Pos(0, 0, 8), One(Pos(0, 1, -15)));
	Shoot(Pos(6, 0, -12), One(Pos(23, 1, -30)), TEXT("tanker"));
	Shoot(Pos(-6, 0, -10), One(Pos(-22, 1, -24)));
	Shoot(Pos(10, 0, -20), One(Pos(0, 1, -39)));
	Shoot(Pos(30, 0, -32), One(Pos(37.5, 1, -49.5)));
	MopUp(5);
	Do([this]
	{
		Check(M().Bomb->bArmed && !M().bOver, FString::Printf(TEXT("careful shots leave hostages safe (%d/%d)"), M().GoonsDown, M().GoonsTotal));
		for (ASBGoon* G : M().Goons) { G->Destroy(); }
		M().Goons.Reset();
		M().Hero->Place(Pos(1.8, 0, -48.2), 0);
	}, 1.5);
	Do([this] { Snap(TEXT("defuse")); });
	Until([this] { return M().bOver; }, 4.0);
	Do([this] { Check(M().Result.bWon, TEXT("standing in the ring defuses the bomb and wins")); }, 0.5);
}
