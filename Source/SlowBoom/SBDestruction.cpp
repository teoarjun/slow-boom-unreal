#include "SBDestruction.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double Cell = 300.0;
	const FLinearColor Ink = SB::Hex(TEXT("2b2d4a"));
	const FLinearColor Timber = SB::Hex(TEXT("8c5431"));
	const FLinearColor Pane = SB::Hex(TEXT("5fa9cf"));

	struct FVehicleSpec { FVector Size; double Radius; };  // Size: length, width, height
	const FVehicleSpec& Spec(ESBVehicle K)
	{
		static const FVehicleSpec S[] = {
			{ FVector(260, 150, 180), 420 }, { FVector(400, 190, 150), 520 }, { FVector(480, 210, 250), 600 },
			{ FVector(120, 120, 110), 440 }, { FVector(700, 240, 280), 800 }, { FVector(220, 140, 120), 320 } };
		return S[static_cast<uint8>(K)];
	}

	UBoxComponent* SolidBox(AActor* Owner, USceneComponent* Parent, const FVector& At, const FVector& Size)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(Owner);
		B->SetBoxExtent(Size * 0.5);
		B->SetRelativeLocation(At);
		B->SetCollisionObjectType(ECC_WorldStatic);
		B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		B->SetCollisionResponseToAllChannels(ECR_Block);
		B->SetupAttachment(Parent);
		B->RegisterComponent();
		return B;
	}
}

// --- Explosion ---------------------------------------------------------------

ASBExplosion::ASBExplosion()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetLightColor(FLinearColor(1.0f, 0.55f, 0.2f));
	Flash->SetCastShadows(false);
}

void ASBExplosion::Setup(double InRadius)
{
	Radius = InRadius;
	Flash->SetAttenuationRadius(Radius * 4.0);
	const TCHAR* Colours[] = { TEXT("fff0b0"), TEXT("ffb02e"), TEXT("ff6a1f"), TEXT("5a4a55") };
	for (int32 i = 0; i < 16; ++i)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetStaticMesh(FSBKit::Mesh(FSBKit::EShape::Sphere));
		M->SetMaterial(0, USBWorld::Get(this).Paint(SB::Hex(Colours[i % 4])));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetupAttachment(RootComponent);
		M->SetRelativeScale3D(FVector(0.01));
		M->RegisterComponent();
		FVector Dir = FMath::VRand();
		Dir.Z = FMath::Abs(Dir.Z);
		Puffs.Add({ M, Dir, Radius * FMath::FRandRange(0.35, 0.7) });
	}
}

void ASBExplosion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	const double T = Age / 0.9;
	if (T >= 1.0)
	{
		Destroy();
		return;
	}
	const double Grow = 1.0 - FMath::Pow(1.0 - T, 4.0);
	const double Shrink = 1.0 - FMath::SmoothStep(0.45, 1.0, T);
	Flash->SetIntensity(400000.0 * FMath::Square(1.0 - T));
	for (const FPuff& P : Puffs)
	{
		if (UStaticMeshComponent* M = P.Mesh.Get())
		{
			M->SetRelativeLocation(P.Dir * Radius * 0.65 * Grow);
			M->SetRelativeScale3D(FVector(FMath::Max(P.Size * Grow * Shrink / 100.0, 0.01)));
		}
	}
}

// --- Debris ------------------------------------------------------------------

ASBDebris::ASBDebris()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionObjectType(ECC_PhysicsBody);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
}

void ASBDebris::Setup(const FVector& Size, const FLinearColor& Colour, const FVector& Velocity, bool bInLethal)
{
	bLethal = bInLethal;
	Reach = Size.Size() * 0.4;
	Life = FMath::FRandRange(5.0, 8.0);
	FullScale = Size / 100.0;
	Mesh->SetStaticMesh(FSBKit::Mesh(FSBKit::EShape::Box));
	Mesh->SetMaterial(0, USBWorld::Get(this).Paint(Colour));
	SetActorScale3D(FullScale);
	Mesh->SetSimulatePhysics(true);
	Mesh->SetPhysicsLinearVelocity(Velocity);
	Mesh->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 250.0 * FMath::Clamp(150.0 / Size.Size(), 0.2, 1.4));
}

void ASBDebris::OnBlast(const FVector& At, double Radius)
{
	const FVector D = GetActorLocation() - At;
	if (D.Size() < Radius)
	{
		Mesh->AddImpulse((D.GetSafeNormal() + FVector::UpVector * 0.6) * 600.0, NAME_None, true);
	}
}

void ASBDebris::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Life -= DeltaTime;
	if (Life <= 0.0 || GetActorLocation().Z < -1000.0)
	{
		Destroy();
	}
	else if (Life < 0.5)
	{
		Mesh->SetSimulatePhysics(false);
		SetActorScale3D(FullScale * FMath::Max(Life * 2.0, 0.01));
	}
}

// --- Vehicle -----------------------------------------------------------------

ASBVehicle::ASBVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBVehicle::Setup(ASBMission* InMission, ESBVehicle InKind, const FLinearColor& InPaint)
{
	Mission = InMission;
	Kind = InKind;
	Paint = InPaint;
	const FVector S = Spec(Kind).Size;
	Body = SolidBox(this, RootComponent, FVector(0, 0, S.Z * 0.5), S);

	FSBKit K;
	const FLinearColor Yellow = SB::Hex(TEXT("dfa728")), Steel = SB::Hex(TEXT("878e9c"));
	auto Wheels = [&K](double X, double Y, double R)
	{
		for (double Sx : { -1.0, 1.0 })
		{
			for (double Sy : { -1.0, 1.0 })
			{
				K.Cyl(FVector(X * Sx, Y * Sy, R), R, 22, Ink, FRotator(0, 0, 90));
			}
		}
	};
	switch (Kind)
	{
	case ESBVehicle::Rickshaw:
		K.Box(FVector(0, 0, 65), FVector(250, 136, 66), Ink).Box(FVector(-15, 0, 165), FVector(190, 140, 18), Yellow);
		K.Box(FVector(-100, 0, 125), FVector(14, 136, 70), Yellow).Box(FVector(70, 0, 130), FVector(6, 120, 60), Pane, FRotator(-15, 0, 0));
		Wheels(80, 58, 27);
		break;
	case ESBVehicle::Car:
		K.Box(FVector(0, 0, 62), FVector(410, 184, 52), Paint).Box(FVector(-20, 0, 106), FVector(220, 156, 44), Ink).Box(FVector(-25, 0, 130), FVector(170, 140, 8), Paint);
		Wheels(130, 84, 35);
		break;
	case ESBVehicle::Tempo:
		K.Box(FVector(165, 0, 125), FVector(140, 200, 160), Paint).Box(FVector(236, 0, 155), FVector(6, 170, 70), Pane);
		K.Box(FVector(-75, 0, 85), FVector(320, 205, 20), Ink).Box(FVector(-75, 0, 165), FVector(310, 200, 140), SB::Hex(TEXT("d8b98a")));
		Wheels(150, 85, 38);
		break;
	case ESBVehicle::Gas:
		for (const FVector& P : { FVector(25, -30, 0), FVector(20, 32, 0), FVector(-33, 0, 0) })
		{
			K.Cyl(P + FVector(0, 0, 45), 25, 80, SB::Hex(TEXT("d63127"))).Cyl(P + FVector(0, 0, 92), 9, 14, Steel);
		}
		break;
	case ESBVehicle::Tanker:
		K.Box(FVector(270, 0, 135), FVector(150, 220, 170), Paint).Box(FVector(346, 0, 170), FVector(6, 190, 70), Pane);
		K.Cyl(FVector(-85, 0, 175), 100, 500, SB::Hex(TEXT("e6e8ee")), FRotator(90, 0, 0)).Box(FVector(0, 0, 65), FVector(660, 200, 24), Ink);
		Wheels(250, 100, 42);
		break;
	case ESBVehicle::Cart:
		K.Box(FVector(0, 0, 45), FVector(220, 140, 12), Steel).Box(FVector(45, -25, 78), FVector(80, 62, 52), SB::Hex(TEXT("3b78e0")));
		K.Box(FVector(30, 32, 72), FVector(95, 44, 42), SB::Hex(TEXT("6b4a33"))).Box(FVector(-50, -10, 76), FVector(60, 90, 48), SB::Hex(TEXT("f0433f")));
		Wheels(80, 55, 22);
		break;
	}
	K.Build(this, RootComponent);
}

void ASBVehicle::OnBlast(const FVector& At, double Radius)
{
	if (bLit)
	{
		return;
	}
	const FVector S = Spec(Kind).Size;
	const FVector C = GetActorLocation() + FVector(0, 0, S.Z * 0.5);
	const double D = FVector::Dist(C, At);
	if (D > Radius + S.X * 0.35)
	{
		return;
	}
	bLit = true;
	Fuse = D < S.X * 0.6 ? 0.0 : FMath::Clamp(D * 0.00035, 0.08, 0.3);
	Push = (C - At).GetSafeNormal();
	SetActorTickEnabled(true);
}

void ASBVehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Fuse -= DeltaTime;
	if (Fuse <= 0.0)
	{
		Explode();
	}
}

void ASBVehicle::Explode()
{
	SetActorTickEnabled(false);
	const FVector S = Spec(Kind).Size;
	const FVector C = GetActorLocation() + FVector(0, 0, S.Z * 0.5);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const FLinearColor Colours[] = { Paint, Paint * 1.2f, Ink, SB::Hex(TEXT("878e9c")) };
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector Piece(FMath::FRandRange(0.2, 0.35) * S.X, FMath::FRandRange(0.3, 0.6) * S.Y, FMath::FRandRange(12.0, 50.0));
		const FVector Off = GetActorQuat().RotateVector(FVector(FMath::FRandRange(-0.5, 0.5) * S.X, FMath::FRandRange(-0.5, 0.5) * S.Y, FMath::FRandRange(-20.0, 50.0)));
		const FVector Vel = Push * 400.0 + FVector(FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(600.0, 1300.0));
		Mission->SpawnDebris(Piece, Colours[i % 4], FTransform(FRotator(FMath::FRandRange(0.0, 60.0), FMath::FRandRange(0.0, 360.0), 0), C + Off), Vel, false);
	}
	Mission->Vehicles.Remove(this);
	Mission->Blast(C, Spec(Kind).Radius);
	Destroy();
}

// --- Building ----------------------------------------------------------------

ASBBuilding::ASBBuilding()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBBuilding::Setup(ASBMission* InMission, const FIntVector& InCells, const FSBBuildingStyle& InStyle)
{
	Mission = InMission;
	Cells = InCells;
	Style = InStyle;
	for (int32 X = 0; X < Cells.X; ++X)
	{
		for (int32 Y = 0; Y < Cells.Y; ++Y)
		{
			for (int32 Z = 0; Z < Cells.Z; ++Z)
			{
				Alive.Add(FIntVector(X, Y, Z));
			}
		}
	}
	Redraw();
}

FVector ASBBuilding::Centre(const FIntVector& C) const
{
	return SB::Pos((C.X + 0.5 - Cells.X * 0.5) * 3.0, (C.Y + 0.5) * 3.0, (C.Z + 0.5 - Cells.Z * 0.5) * 3.0);
}

void ASBBuilding::AddCell(FSBKit& K, const FIntVector& C) const
{
	const FVector O = Centre(C);
	const bool bTop = C.Y == Cells.Y - 1;
	if (C.Z == Cells.Z - 1)
	{
		const FVector F = O + FVector(-Cell * 0.5, 0, 0);  // street side
		if (Style.bGlass)
		{
			K.Box(F, FVector(12, 280, 250), Pane);
			for (int32 s = -1; s <= 1; ++s)
			{
				K.Box(F + FVector(-8, s * 90.0, 0), FVector(8, 6, 250), Ink);
			}
		}
		else if (C.Y == 0)
		{
			const bool bOpenShop = (C.X * 7 + Cells.X * 5 + Cells.Y * 3) % 10 < 6;
			K.Box(F + FVector(0, 0, -20), FVector(10, 256, 250), Ink);
			K.Box(F + FVector(-5, 0, -30), FVector(8, 236, 220), bOpenShop ? SB::Hex(TEXT("ffe9b0")) : SB::Hex(TEXT("989ea4")));
			K.Box(F + FVector(-60, 0, 105), FVector(130, 270, 8), Style.Awning, FRotator(18, 0, 0));
		}
		else
		{
			K.Box(F, FVector(14, 130, 190), Style.Trim).Box(F + FVector(-5, 0, 5), FVector(10, 104, 164), Pane);
			K.Box(F + FVector(-9, 0, 5), FVector(8, 6, 164), Timber).Box(F + FVector(-9, 0, 40), FVector(8, 104, 6), Timber);
			for (double s : { -1.0, 1.0 })
			{
				K.Box(F + FVector(-22, 78 * s, 5), FVector(50, 6, 168), Timber, FRotator(0, 25 * s, 0));
			}
			if ((C.X + C.Y) % 2 == 0)
			{
				K.Box(F + FVector(-45, 0, -105), FVector(90, 270, 12), Style.Trim).Box(F + FVector(-86, 0, -28), FVector(6, 270, 6), Timber);
				for (int32 s = 0; s < 9; ++s)
				{
					K.Box(F + FVector(-86, -124 + s * 31.0, -64), FVector(5, 5, 72), Timber);
				}
			}
		}
	}
	// Floor band on the street side and a roof line
	if (C.Z == Cells.Z - 1)
	{
		K.Box(O + FVector(-Cell * 0.5 - 4, 0, 145), FVector(14, 300, 18), Style.Trim);
	}
	if (bTop)
	{
		if (Style.bTiled && !Style.bGlass)
		{
			const bool bFront = C.Z >= Cells.Z / 2;
			K.Box(O + FVector(bFront ? -15 : 15, 0, 190), FVector(345, 304, 16), SB::Hex(TEXT("b5502b")), FRotator(bFront ? 16 : -16, 0, 0));
		}
		else
		{
			K.Box(O + FVector(0, 0, 156), FVector(312, 304, 14), Style.Trim);
		}
	}
}

void ASBBuilding::Redraw()
{
	for (UInstancedStaticMeshComponent* C : View)
	{
		C->DestroyComponent();
	}
	View.Reset();
	if (Alive.IsEmpty())
	{
		return;
	}
	FSBKit Walls, Detail;
	for (const FIntVector& C : Alive)
	{
		Walls.Box(Centre(C), FVector(Cell), C.Y == 0 && !Style.bGlass ? Style.Wall * 0.82f : Style.Wall);
		AddCell(Detail, C);
	}
	View.Append(Walls.Build(this, RootComponent, true));
	View.Append(Detail.Build(this, RootComponent));
}

void ASBBuilding::OnBlast(const FVector& At, double Radius)
{
	if (Alive.IsEmpty())
	{
		return;
	}
	const FVector Local = GetActorTransform().InverseTransformPosition(At);
	TArray<FIntVector> Smashed, Falling;
	for (const FIntVector& C : Alive)
	{
		if (FBox::BuildAABB(Centre(C), FVector(Cell * 0.5)).ComputeSquaredDistanceToPoint(Local) < FMath::Square(Radius * 0.72))
		{
			Smashed.Add(C);
		}
	}
	if (Smashed.IsEmpty())
	{
		return;
	}
	bBroken = true;
	for (const FIntVector& C : Smashed)
	{
		Alive.Remove(C);
	}
	// Ground floor mostly gone: the whole building comes down.
	int32 Ground = 0;
	for (const FIntVector& C : Alive)
	{
		Ground += C.Y == 0;
	}
	const bool bCollapse = Ground < Cells.X * Cells.Z * 0.5;
	for (const FIntVector& C : Alive)
	{
		bool bHeld = C.Y == 0 || !bCollapse;
		for (int32 Y = 0; Y < C.Y && bHeld; ++Y)
		{
			bHeld = Alive.Contains(FIntVector(C.X, Y, C.Z));
		}
		if (!bHeld)
		{
			Falling.Add(C);
		}
	}
	for (const FIntVector& C : Falling)
	{
		Alive.Remove(C);
	}
	Redraw();  // clear the old collision before chunks appear inside it
	for (const FIntVector& C : Smashed)
	{
		Shatter(C, At);
	}
	for (const FIntVector& C : Falling)
	{
		const FVector Lean = -GetActorForwardVector() * FMath::FRandRange(120.0, 320.0) + GetActorRightVector() * FMath::FRandRange(-80.0, 80.0);
		Mission->SpawnDebris(FVector(Cell * 0.94), Style.Wall, FTransform(GetActorQuat(), GetActorTransform().TransformPosition(Centre(C))), Lean, true);
	}
}

void ASBBuilding::Shatter(const FIntVector& C, const FVector& At)
{
	const FLinearColor Colours[] = { Style.Wall, Style.Trim, Style.Wall * 0.8f, SB::Hex(TEXT("b15634")) };
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Off(0, (i % 2 - 0.5) * Cell * 0.5, (i / 2 - 0.5) * Cell * 0.5);
		const FVector P = GetActorTransform().TransformPosition(Centre(C) + Off);
		const FVector Vel = (P - At).GetSafeNormal() * FMath::FRandRange(500.0, 1100.0) + FVector::UpVector * FMath::FRandRange(200.0, 600.0);
		Mission->SpawnDebris(FVector(170, 138, 138), Colours[FMath::RandHelper(4)], FTransform(GetActorQuat(), P), Vel, true);
	}
}

// --- Gate --------------------------------------------------------------------

ASBGate::ASBGate()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBGate::Setup(ASBMission* InMission)
{
	Mission = InMission;
	const FLinearColor Stone = SB::Hex(TEXT("a78b72")), Light = SB::Hex(TEXT("bd9c79"));
	FSBKit K, D;
	for (double s : { -1.0, 1.0 })
	{
		SolidBox(this, RootComponent, FVector(0, 550 * s, 400), FVector(460, 460, 800));
		SolidBox(this, RootComponent, FVector(0, 1050 * s, 300), FVector(140, 600, 600));
		K.Cyl(FVector(0, 550 * s, 390), 250, 780, Stone).Cyl(FVector(0, 550 * s, 790), 270, 50, Light).Cyl(FVector(0, 550 * s, 360), 258, 16, Light);
		for (int32 a = 0; a < 12; ++a)
		{
			const double T = a * UE_TWO_PI / 12;
			K.Box(FVector(FMath::Cos(T) * 238, 550 * s + FMath::Sin(T) * 238, 855), FVector(30, 80, 85), Light, FRotator(0, FMath::RadiansToDegrees(T), 0));
		}
		K.Box(FVector(0, 1050 * s, 300), FVector(140, 600, 600), Stone);
		D.Box(FVector(0, 160 * s, 0), FVector(40, 312, 540), SB::Hex(TEXT("894922")));
		for (int32 y = 0; y < 3; ++y)
		{
			D.Box(FVector(-22, 160 * s, -180 + y * 180.0), FVector(8, 310, 20), Ink);
		}
	}
	SolidBox(this, RootComponent, FVector(0, 0, 660), FVector(240, 700, 220));
	K.Box(FVector(0, 0, 660), FVector(240, 700, 220), Stone).Box(FVector(0, 0, 785), FVector(340, 800, 22), Timber);
	K.Box(FVector(0, 0, 880), FVector(260, 660, 150), SB::Hex(TEXT("ee842b"))).Box(FVector(0, 0, 1000), FVector(410, 880, 30), SB::Hex(TEXT("a63e1e")));
	K.Build(this, RootComponent);
	Door = SolidBox(this, RootComponent, FVector(0, 0, 270), FVector(60, 640, 540));
	D.Build(this, Door);
}

void ASBGate::Open()
{
	if (!bOpen)
	{
		bOpen = true;
		Door->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ASBGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bOpen || !Mission)
	{
		return;
	}
	Lift = FMath::Min(Lift + DeltaTime / 1.4, 1.0);
	Door->SetRelativeLocation(FVector(0, 0, 270 + 520 * FMath::SmoothStep(0.0, 1.0, Lift)));
	if (Mission->Hero && Mission->Hero->bActive)
	{
		const FVector P = GetActorTransform().InverseTransformPosition(Mission->Hero->GetActorLocation());
		if (FMath::Abs(P.Y) < 320 && P.X > -120 && P.X < 300)
		{
			Mission->Win();
		}
	}
}

// --- Bomb --------------------------------------------------------------------

ASBBomb::ASBBomb()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Disc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disc"));
	Disc->SetupAttachment(RootComponent);
	Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASBBomb::Setup(ASBMission* InMission)
{
	Mission = InMission;
	SolidBox(this, RootComponent, FVector(0, 0, 95), FVector(150, 180, 190));
	FSBKit K;
	K.Box(FVector(0, 0, 28), FVector(130, 180, 16), SB::Hex(TEXT("5f6e87"))).Box(FVector(0, 0, 95), FVector(70, 62, 110), Ink);
	for (double s : { -1.0, 1.0 })
	{
		K.Cyl(FVector(0, 58 * s, 100), 26, 130, SB::Hex(TEXT("afb8c3"))).Cyl(FVector(0, 58 * s, 140), 27, 5, SB::Hex(TEXT("ff822e"))).Cyl(FVector(0, 58 * s, 60), 27, 5, SB::Hex(TEXT("ff822e")));
	}
	K.Box(FVector(-36, 0, 120), FVector(4, 46, 26), SB::Hex(TEXT("ff412e"))).Ball(FVector(0, 0, 205), FVector(18), SB::Hex(TEXT("ff412e")));
	K.Build(this, RootComponent);
	Disc->SetStaticMesh(FSBKit::Mesh(FSBKit::EShape::Cylinder));
	Disc->SetRelativeScale3D(FVector(Ring / 50.0, Ring / 50.0, 0.04));
	Disc->SetRelativeLocation(FVector(0, 0, 5));
	Disc->SetMaterial(0, USBWorld::Get(this).Paint(SB::Hex(TEXT("ff412e"))));
}

void ASBBomb::OnBlast(const FVector& At, double Radius)
{
	if (!bDone && FVector::Dist(GetActorLocation() + FVector(0, 0, 100), At) < Radius)
	{
		bDone = true;
		Mission->Lose(NSLOCTEXT("SB", "LoseBomb", "Your missile set off the bomb!"));
	}
}

void ASBBomb::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDone || !bArmed || !Mission || !Mission->Hero)
	{
		return;
	}
	Disc->SetMaterial(0, USBWorld::Get(this).Paint(SB::Hex(TEXT("40f2f5"))));
	if (Mission->Hero->bActive && FVector::Dist2D(Mission->Hero->GetActorLocation(), GetActorLocation()) < Ring)
	{
		Progress += DeltaTime;
		if (Progress >= Need)
		{
			bDone = true;
			Mission->Win();
		}
	}
	else
	{
		Progress = FMath::Max(Progress - DeltaTime, 0.0);
	}
}
