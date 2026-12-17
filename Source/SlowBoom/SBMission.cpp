#include "SBMission.h"
#include "SBCamera.h"
#include "SBGame.h"
#include "SBMissile.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "SB"

namespace
{
	constexpr double FlightScale = 0.3, TiredScale = 0.75, MissileBlast = 500.0;
}

ASBMission::ASBMission()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBMission::Setup(int32 InLevel, ASBHero* InHero, ASBCamera* InCamera)
{
	Level = InLevel;
	Hero = InHero;
	Camera = InCamera;
	USBWorld::Get(this).ResetTime();
	SBLevels::Build(*this);
	GoonsTotal = Goons.Num();
	Hero->Mission = this;
	Hero->Health = ASBHero::MaxHealth;
	Hero->bActive = true;
	Camera->Mission = this;
	Camera->SetMode(ESBCameraMode::Hero, false);
	if (ASBController* PC = Cast<ASBController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ClearPresses();
	}
	Notify(SBLevels::Hint(Level), 6.0);
}

void ASBMission::EndPlay(const EEndPlayReason::Type Reason)
{
	for (AActor* A : Owned)
	{
		if (IsValid(A))
		{
			A->Destroy();
		}
	}
	Owned.Reset();
	Super::EndPlay(Reason);
}

void ASBMission::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Real = SB::RealDelta();
	NoticeLeft -= Real;
	StarsLeft -= Real;
	DebrisHits();
	if (bOver)
	{
		return;
	}
	TimeLeft -= DeltaTime;  // the clock slows down with the world
	if (TimeLeft <= 0.0)
	{
		TimeLeft = 0.0;
		Lose(LOCTEXT("LoseTime", "Out of time!"));
		return;
	}
	if (Hero->Health <= 0.0)
	{
		Lose(LOCTEXT("LoseHealth", "The goons stopped you!"));
		return;
	}
	USBWorld& World = USBWorld::Get(this);
	if (Missile)
	{
		Meter = FMath::Max(Meter - Real / 9.0, 0.0);
		World.SlowTo(Meter > 0.0 ? FlightScale : TiredScale, 6.0);
	}
	else if (bImpact)
	{
		ImpactTime += Real;
		Quiet += Real;
		World.SlowTo(Quiet < 0.7 ? 0.14 : 0.38, 10.0);
		if (Quiet > 1.9 || ImpactTime > 7.0)
		{
			EndImpact();
		}
	}
	else
	{
		Meter = FMath::Min(Meter + DeltaTime / 12.0, 1.0);
		if (Missiles <= 0 && !bReadyToExit)
		{
			Lose(LOCTEXT("LoseMissiles", "Out of missiles! Take out more goons with each one."));
		}
	}
}

void ASBMission::Fire(const FVector& From)
{
	if (Missile || bImpact || bOver)
	{
		return;
	}
	if (Missiles <= 0)
	{
		Notify(LOCTEXT("Empty", "No missiles left!"));
		return;
	}
	--Missiles;
	++Shots;
	ShotKills = 0;
	Hero->bActive = false;
	FVector Dir = Camera->AimPoint() - From;
	if (Dir.Size() < 200.0)
	{
		Dir = Hero->Aim().Vector();
	}
	Missile = Spawn<ASBMissile>(FTransform(Dir.Rotation(), From));
	Missile->Setup(this, Dir.Rotation());
	Camera->SetMode(ESBCameraMode::Missile);
}

void ASBMission::OnMissileExploded(const FVector& At)
{
	Missile = nullptr;
	if (bOver)
	{
		return;
	}
	bImpact = true;
	ImpactTime = 0.0;
	Camera->Impact(At);
	Blast(At, MissileBlast);
}

void ASBMission::Blast(const FVector& At, double Radius)
{
	Quiet = 0.0;
	Spawn<ASBExplosion>(FTransform(At))->Setup(Radius);
	Camera->Shake = FMath::Min(Camera->Shake + Radius * 0.0013, 1.2);
	Camera->NudgeFocus(At);
	// Copies: a blast can remove things from these lists.
	for (ASBGoon* G : TArray<TObjectPtr<ASBGoon>>(Goons)) { G->OnBlast(At, Radius); }
	for (ASBVehicle* V : TArray<TObjectPtr<ASBVehicle>>(Vehicles)) { V->OnBlast(At, Radius); }
	for (const TWeakObjectPtr<ASBDebris>& D : TArray<TWeakObjectPtr<ASBDebris>>(Debris)) { if (D.IsValid()) { D->OnBlast(At, Radius); } }
	for (ASBBuilding* B : Buildings) { B->OnBlast(At, Radius); }
	for (ASBHostage* H : Hostages) { H->OnBlast(At, Radius); }
	if (Bomb)
	{
		Bomb->OnBlast(At, Radius);
	}
}

void ASBMission::DebrisHits()
{
	Debris.RemoveAll([](const TWeakObjectPtr<ASBDebris>& D) { return !D.IsValid(); });
	for (const TWeakObjectPtr<ASBDebris>& D : Debris)
	{
		const FVector V = D->GetVelocity();
		if (!D->bLethal || V.SizeSquared() < 70000.0)
		{
			continue;
		}
		const FVector P = D->GetActorLocation();
		for (ASBGoon* G : TArray<TObjectPtr<ASBGoon>>(Goons))
		{
			if (FVector::Dist(G->Feet() + FVector(0, 0, 90), P) < D->Reach + 50.0)
			{
				G->Die(V * 0.5 + FVector(0, 0, 600));
			}
		}
		for (ASBHostage* H : Hostages)
		{
			if (!bOver && FVector::Dist(H->GetActorLocation() + FVector(0, 0, 90), P) < D->Reach + 30.0)
			{
				H->Strike();
			}
		}
	}
}

void ASBMission::OnGoonDown(ASBGoon* Goon)
{
	Goons.Remove(Goon);
	++GoonsDown;
	++ShotKills;
	Quiet = FMath::Min(Quiet, 0.5);
	Meter = FMath::Min(Meter + 0.08, 1.0);
	if (GoonsDown >= GoonsNeeded() && !bReadyToExit)
	{
		bReadyToExit = true;
		if (Gate)
		{
			Gate->Open();
			Notify(LOCTEXT("GateOpen", "The gate is open! Run for it!"));
		}
		if (Bomb)
		{
			Bomb->bArmed = true;
			Notify(LOCTEXT("BombReady", "Now stand in the bomb's ring to defuse it!"));
		}
	}
}

void ASBMission::EndImpact()
{
	bImpact = false;
	BestShot = FMath::Max(BestShot, ShotKills);
	LastKills = ShotKills;
	LastStars = StarsFor(ShotKills);
	StarsLeft = 2.0;
	USBWorld::Get(this).SlowTo(1.0, 5.0);
	if (ASBController* PC = Cast<ASBController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ClearPresses();
	}
	Hero->bActive = true;
	Camera->SetMode(ESBCameraMode::Hero);
}

void ASBMission::GoonShot(const FVector& From, const FVector& At)
{
	const FVector Miss = FMath::VRand() * FVector(1, 1, 0.5) * FVector::Dist(From, At) * 0.05;
	Spawn<ASBBullet>(FTransform(From))->Setup(this, (At + Miss - From).GetSafeNormal() * 1700.0);
}

int32 ASBMission::LevelStars() const
{
	const double Average = double(GoonsDown) / FMath::Max(Shots, 1);
	return Average >= 4.0 ? 3 : Average >= 2.5 ? 2 : 1;
}

void ASBMission::Win()
{
	Finish(true, bFinale ? LOCTEXT("WinBomb", "Bomb defused! Every hostage is safe!") : LOCTEXT("WinStreet", "The way is clear!"));
}

void ASBMission::Lose(const FText& Why) { Finish(false, Why); }

void ASBMission::Finish(bool bWon, const FText& Why)
{
	if (bOver)
	{
		return;
	}
	bOver = true;
	Hero->bActive = false;
	if (Missile)
	{
		Missile->Destroy();
		Missile = nullptr;
	}
	USBWorld::Get(this).SlowTo(bWon ? 1.0 : 0.35, 4.0);
	BestShot = FMath::Max(BestShot, ShotKills);
	Result.bWon = bWon;
	Result.Level = Level;
	Result.Stars = bWon ? LevelStars() : 0;
	Result.Kills = GoonsDown;
	Result.Total = GoonsTotal;
	Result.Shots = Shots;
	Result.Best = BestShot;
	Result.TimeLeft = TimeLeft;
	Result.Why = Why;
	if (ASBGameMode* Mode = GetWorld()->GetAuthGameMode<ASBGameMode>())
	{
		Mode->OnFinished(Result);
	}
}

// --- Building blocks ---------------------------------------------------------

void ASBMission::AddSolid(const FVector& At, const FVector& Size, const FLinearColor* Colour)
{
	UBoxComponent* B = NewObject<UBoxComponent>(this);
	B->SetBoxExtent(Size * 0.5);
	B->SetRelativeLocation(At);
	B->SetCollisionObjectType(ECC_WorldStatic);
	B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	B->SetCollisionResponseToAllChannels(ECR_Block);
	B->SetupAttachment(RootComponent);
	B->RegisterComponent();
	if (Colour)
	{
		FSBKit().Box(At, Size, *Colour).Build(this, RootComponent);
	}
}

void ASBMission::AddGoons(const FVector& Centre, int32 Count, double Spread)
{
	for (int32 i = 0; i < Count; ++i)
	{
		const double A = UE_TWO_PI * i / Count;
		const FVector Off = FVector(FMath::Cos(A), FMath::Sin(A), 0) * Spread * (i % 2 ? 0.6 : 1.0);
		ASBGoon* G = Spawn<ASBGoon>(FTransform(FRotator(0, 180, 0), Centre + Off));
		G->Setup(this, Spread * 0.6);
		Goons.Add(G);
	}
}

ASBVehicle* ASBMission::AddVehicle(ESBVehicle Kind, const FVector& At, double Yaw, const FLinearColor& Paint)
{
	ASBVehicle* V = Spawn<ASBVehicle>(FTransform(FRotator(0, Yaw, 0), At));
	V->Setup(this, Kind, Paint);
	Vehicles.Add(V);
	return V;
}

ASBBuilding* ASBMission::AddBuilding(const FVector& At, double Yaw, const FIntVector& Cells, const FSBBuildingStyle& Style)
{
	ASBBuilding* B = Spawn<ASBBuilding>(FTransform(FRotator(0, Yaw, 0), At));
	B->Setup(this, Cells, Style);
	Buildings.Add(B);
	return B;
}

void ASBMission::AddHostage(const FVector& At)
{
	ASBHostage* H = Spawn<ASBHostage>(FTransform(FRotator(0, 180, 0), At));
	H->Setup(this);
	Hostages.Add(H);
}

void ASBMission::AddBomb(const FVector& At)
{
	Bomb = Spawn<ASBBomb>(FTransform(At));
	Bomb->Setup(this);
}

void ASBMission::AddGate(const FVector& At, double Yaw)
{
	Gate = Spawn<ASBGate>(FTransform(FRotator(0, Yaw, 0), At));
	Gate->Setup(this);
}

void ASBMission::SpawnDebris(const FVector& Size, const FLinearColor& Colour, const FTransform& Xf, const FVector& Velocity, bool bLethal)
{
	while (Debris.Num() >= DebrisCap)
	{
		if (Debris[0].IsValid())
		{
			Debris[0]->Destroy();
		}
		Debris.RemoveAt(0);
	}
	ASBDebris* D = Spawn<ASBDebris>(Xf);
	D->Setup(Size, Colour, Velocity, bLethal);
	Debris.Add(D);
}

#undef LOCTEXT_NAMESPACE
