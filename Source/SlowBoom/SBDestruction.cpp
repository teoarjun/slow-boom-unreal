#include "SBDestruction.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double Cell = 300.0;
	const FLinearColor Ink = SB::Hex(TEXT("2b2d4a"));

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

// --- Debris ------------------------------------------------------------------

ASBDebris::ASBDebris()
{
	PrimaryActorTick.bCanEverTick = true;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetCollisionObjectType(ECC_PhysicsBody);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Box->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
}

void ASBDebris::Setup(const FString& MeshName, const FSBTint& Tint, const FVector& Size, const FVector& MeshScale, const FVector& Velocity, bool bInLethal)
{
	bLethal = bInLethal;
	Reach = Size.Size() * 0.4;
	Life = FMath::FRandRange(5.0, 8.0);
	Box->SetBoxExtent(Size * 0.46);
	SBArt::Add(this, Box, MeshName, Tint, FTransform(FQuat::Identity, FVector::ZeroVector, MeshScale));
	Box->SetSimulatePhysics(true);
	Box->SetPhysicsLinearVelocity(Velocity);
	Box->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 250.0 * FMath::Clamp(150.0 / Size.Size(), 0.2, 1.4));
}

void ASBDebris::OnBlast(const FVector& At, double Radius)
{
	const FVector D = GetActorLocation() - At;
	if (D.Size() < Radius)
	{
		Box->AddImpulse((D.GetSafeNormal() + FVector::UpVector * 0.6) * 600.0, NAME_None, true);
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
		Box->SetSimulatePhysics(false);
		SetActorScale3D(FVector(FMath::Max(Life * 2.0, 0.01)));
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

	static const TCHAR* Meshes[] = { TEXT("SM_Rickshaw"), TEXT("SM_Car"), TEXT("SM_Tempo"), TEXT("SM_Gas"), TEXT("SM_Tanker"), TEXT("SM_Cart") };
	SBArt::Add(this, RootComponent, Meshes[static_cast<uint8>(Kind)], FSBTint::Painted(Paint));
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
		const FTransform Xf(FRotator(FMath::FRandRange(0.0, 60.0), FMath::FRandRange(0.0, 360.0), 0), C + Off);
		if (i < 9)
		{
			const FVector Vel = Push * 400.0 + FVector(FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(600.0, 1300.0));
			Mission->SpawnDebris(TEXT("SM_DebrisPanel"), FSBTint::Painted(Colours[i % 4]), Piece, Piece / 100.0, Xf, Vel, false);
		}
		else if (Kind != ESBVehicle::Gas)
		{
			const FVector Vel(FMath::FRandRange(-700.0, 700.0), FMath::FRandRange(-700.0, 700.0), FMath::FRandRange(500.0, 1100.0));
			Mission->SpawnDebris(TEXT("SM_Wheel"), FSBTint::Prop(), FVector(66, 24, 68), FVector::OneVector, Xf, Vel, false);
		}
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

void ASBBuilding::Setup(ASBMission* InMission, const FSBBuildingPlan& InPlan)
{
	Mission = InMission;
	Plan = InPlan;
	Cells = Plan.Size;
	Plan.Cells.GetKeys(Alive);
	Redraw();
	AddSign();
}

FVector ASBBuilding::Centre(const FIntVector& C) const
{
	return FVector(-(C.Z + 0.5 - Cells.Z * 0.5), C.X + 0.5 - Cells.X * 0.5, C.Y + 0.5) * Cell;
}

void ASBBuilding::AddSign()
{
	if (Plan.Sign.IsEmpty())
	{
		return;
	}
	const double Front = -(Cells.Z * 150.0 + 10.0);
	// Text faces the street: its right is local +Y, its normal local -X.
	const FQuat Face = FMatrix(FVector(0, 1, 0), FVector(0, 0, -1), FVector(-1, 0, 0), FVector::ZeroVector).ToQuat();
	FVector At(Front - 12, 0, 280);
	FVector2D Size(Cells.X * 246.0 * 0.94, 54);
	FLinearColor Back = Plan.Tint.Awning * 0.9f, Letters = SB::Hex(TEXT("fff1dc"));
	if (Plan.bGlass)
	{
		Size = FVector2D(Cells.X * 190.0, 170);
		At = FVector(Front, 0, Cells.Y * Cell + 150);
		Back = SB::Hex(TEXT("1d2a52"));
		Letters = SB::Hex(TEXT("cefaff"));
	}
	else
	{
		FSBTint T = Plan.Tint;
		T.Awning = Back;
		SignParts.Add(SBArt::Add(this, RootComponent, Cells.X >= 3 ? TEXT("SM_SignBoard_W3") : TEXT("SM_SignBoard_W2"), T, FTransform(FVector(Front, 0, 282))));
	}
	Back.A = 1.0f;
	UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
	P->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	P->SetMaterial(0, USBWorld::Get(this).Sign(Plan.Sign, Back, Letters, FIntPoint(1024, FMath::RoundToInt(1024 * Size.Y / Size.X))));
	P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	P->SetCastShadow(Plan.bGlass);
	P->SetupAttachment(RootComponent);
	P->SetRelativeTransform(FTransform(Face, At, FVector(Size.X / 100.0, Size.Y / 100.0, 1)));
	P->RegisterComponent();
	SignParts.Add(P);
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
	FSBKit Walls;
	TMap<FString, TArray<FTransform>> Looks;
	TSet<FString> Details;
	for (const FIntVector& C : Alive)
	{
		Walls.Box(Centre(C), FVector(Cell), FLinearColor::White);
		const FSBBuildingPlan::FCell& Look = Plan.Cells[C];
		Looks.FindOrAdd(Look.Mesh).Add(FTransform(Centre(C)));
		if (!Look.Detail.IsEmpty())
		{
			Looks.FindOrAdd(Look.Detail).Add(FTransform(Centre(C)));
			Details.Add(Look.Detail);
		}
	}
	for (UInstancedStaticMeshComponent* C : Walls.Build(this, RootComponent, true))
	{
		C->SetVisibility(false);  // collision only
		View.Add(C);
	}
	for (const auto& L : Looks)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetStaticMesh(SBArt::Mesh(L.Key));
		C->SetMaterial(0, USBWorld::Get(this).Toon(Plan.Tint));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(RootComponent);
		if (Details.Contains(L.Key))
		{
			C->SetCullDistances(0, 7000);
		}
		C->RegisterComponent();
		C->AddInstances(L.Value, false, false);
		View.Add(C);
	}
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
	for (UStaticMeshComponent* P : SignParts)
	{
		P->DestroyComponent();
	}
	SignParts.Reset();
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
		Mission->SpawnDebris(Plan.Cells[C].Mesh, Plan.Tint, FVector(Cell * 0.96), FVector::OneVector, FTransform(GetActorQuat(), GetActorTransform().TransformPosition(Centre(C))), Lean, true);
	}
}

void ASBBuilding::Shatter(const FIntVector& C, const FVector& At)
{
	const FLinearColor Colours[] = { Plan.Tint.Wall, Plan.Tint.Trim, Plan.Tint.Wall * 0.8f, SB::Hex(TEXT("e8835a")) };
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Off(0, (i % 2 - 0.5) * Cell * 0.5, (i / 2 - 0.5) * Cell * 0.5);
		const FVector P = GetActorTransform().TransformPosition(Centre(C) + Off);
		const FVector Vel = (P - At).GetSafeNormal() * FMath::FRandRange(500.0, 1100.0) + FVector::UpVector * FMath::FRandRange(200.0, 600.0);
		FSBTint T;
		T.Wall = Colours[FMath::RandHelper(4)];
		Mission->SpawnDebris(TEXT("SM_DebrisChunk"), T, FVector(180, 143, 143), FVector::OneVector, FTransform(GetActorQuat(), P), Vel, true);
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
	FSBTint Stone = FSBTint::Street();
	Stone.Dirt = 0.6f;
	for (double s : { -1.0, 1.0 })
	{
		SolidBox(this, RootComponent, FVector(0, 550 * s, 400), FVector(460, 460, 800));
		SolidBox(this, RootComponent, FVector(0, 1050 * s, 300), FVector(140, 600, 600));
	}
	SolidBox(this, RootComponent, FVector(0, 0, 660), FVector(240, 700, 220));
	SBArt::Add(this, RootComponent, TEXT("SM_Gate_Stonework"), Stone);
	Door = SolidBox(this, RootComponent, FVector(0, 0, 270), FVector(60, 640, 540));
	SBArt::Add(this, Door, TEXT("SM_Gate_Doors"), FSBTint::Prop(), FTransform(FVector(0, 0, -270)));
	Veil = NewObject<UStaticMeshComponent>(this);
	Veil->SetStaticMesh(FSBKit::Mesh(FSBKit::EShape::Box));
	Veil->SetMaterial(0, SBArt::Material(TEXT("M_SBGlow")));
	Veil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Veil->SetCastShadow(false);
	Veil->SetupAttachment(RootComponent);
	Veil->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0, 0, 270), FVector(0.4, 6.3, 5.4)));
	Veil->SetVisibility(false);
	Veil->RegisterComponent();
	const FLinearColor C = SB::Hex(TEXT("40f2f5")) * 1.5f;
	Veil->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.16));
}

void ASBGate::Open()
{
	if (!bOpen)
	{
		bOpen = true;
		Door->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Veil->SetVisibility(true);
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
	SBArt::Add(this, RootComponent, TEXT("SM_Bomb"), FSBTint::Prop());
	Disc->SetStaticMesh(SBArt::Mesh(TEXT("SM_Ring_Bomb")));
	Disc->SetRelativeScale3D(FVector(1, 1, 3));
	Disc->SetRelativeLocation(FVector(0, 0, 8));
	Disc->SetMaterial(0, SBArt::Material(TEXT("M_SBGlow")));
	Disc->SetCustomPrimitiveDataVector4(0, FVector4(5.0, 0.35, 0.2, 0.9));
}

void ASBBomb::OnBlast(const FVector& At, double Radius)
{
	if (!bDone && FVector::Dist(GetActorLocation() + FVector(0, 0, 100), At) < Radius)
	{
		bDone = true;
		Mission->Lose(SBArt::Say(TEXT("Lose.Bomb")));
	}
}

void ASBBomb::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDone || !bArmed || !Mission || !Mission->Hero)
	{
		return;
	}
	Disc->SetCustomPrimitiveDataVector4(0, FVector4(0.3, 4.4, 4.6, 0.9));
	if (Mission->Hero->bActive && FVector::Dist2D(Mission->Hero->GetActorLocation(), GetActorLocation()) < Ring)
	{
		Progress += DeltaTime;
		NextBeep -= DeltaTime;
		if (NextBeep <= 0.0)
		{
			NextBeep = 1.0 / 3.0;
			const double Pitch = 1.0 + Progress / Need * 0.3;
			SBArt::Play(this, TEXT("S_Beep"), -6.0, Pitch, Pitch);
		}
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
