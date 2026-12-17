#include "SBEffects.h"
#include "SBArt.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	FLinearColor Hot(const TCHAR* Hex, float Power) { FLinearColor C = SB::Hex(Hex) * Power; C.A = 1.0f; return C; }
}

ASBEffects::ASBEffects()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBEffects::BeginPlay()
{
	Super::BeginPlay();
	PuffMesh = FSBKit::Mesh(FSBKit::EShape::Sphere);  // smooth enough to bend into lumps
	RingMesh = SBArt::Mesh(TEXT("SM_Ring_Shockwave"));
	for (int32 i = 0; i < 4; ++i)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetUsingAbsoluteLocation(true);
		L->SetLightColor(FLinearColor(1.0f, 0.5f, 0.18f));
		L->SetCastShadows(false);
		L->SetIntensity(0.0f);
		L->RegisterComponent();
		Flashes.Add({ L });
	}
}

ASBEffects::FBit* ASBEffects::Emit(ELook Look, const FVector& At)
{
	UStaticMeshComponent* M = nullptr;
	if (!Idle.IsEmpty())
	{
		M = Idle.Pop().Get();
	}
	else if (Bits.Num() < Cap)
	{
		M = NewObject<UStaticMeshComponent>(this);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(RootComponent);
		M->SetUsingAbsoluteLocation(true);
		M->SetUsingAbsoluteRotation(true);
		M->SetUsingAbsoluteScale(true);
		M->bAffectDynamicIndirectLighting = false;
		M->RegisterComponent();
	}
	if (!M)
	{
		return nullptr;
	}
	M->SetStaticMesh(Look == ELook::Ring ? RingMesh : PuffMesh);
	M->SetMaterial(0, SBArt::Material(Look == ELook::Puff ? TEXT("M_SBPuff") : TEXT("M_SBGlow")));
	M->SetCastShadow(false);  // dozens of lumpy balls would swamp the shadow map
	M->SetWorldLocationAndRotation(At, Look == ELook::Puff ? FRotator(0, FMath::FRandRange(0.0, 360.0), 0) : FRotator::ZeroRotator);
	M->SetWorldScale3D(FVector(0.01));  // sized by the next Show
	M->SetVisibility(true);
	FBit& B = Bits.AddDefaulted_GetRef();
	B.Mesh = M;
	B.Look = Look;
	B.Seed = FMath::FRand();
	return &B;
}

void ASBEffects::Show(FBit& B)
{
	UStaticMeshComponent* M = B.Mesh.Get();
	const double T = FMath::Clamp(B.Age / B.Life, 0.0, 1.0);
	const double At = T * 3.0;
	const int32 I = FMath::Min(int32(At), 2);
	const FLinearColor C = FMath::Lerp(B.Colours[I], B.Colours[I + 1], float(At - I));
	if (B.Look == ELook::Ring)
	{
		const double Grow = FMath::Lerp(0.3, 1.7, 1.0 - FMath::Square(1.0 - T)) * B.Size / 100.0;
		M->SetWorldScale3D(FVector(Grow, Grow, B.Size * 0.004));
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.4 * FMath::Square(1.0 - T)));
		return;
	}
	if (B.Look == ELook::Spark)
	{
		// Stretched along its path, so it reads as a streak.
		const double S = B.Size * (1.0 - T) / 100.0;
		M->SetWorldScale3D(FVector(S * (1.0 + B.Velocity.Size() * 0.004), S, S));
		M->SetWorldRotation(B.Velocity.Rotation());
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 1.0));
		return;
	}
	M->SetWorldScale3D(FVector(B.Size / 100.0 * FMath::Lerp(0.55, 1.15, 1.0 - FMath::Pow(1.0 - T, 3.0))));
	const FLinearColor Dark = C * 0.42f;
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, FMath::SmoothStep(0.25, 1.0, T) * 1.4));
	M->SetCustomPrimitiveDataVector4(4, FVector4(Dark.R, Dark.G * 0.75f, Dark.B * 0.8f, B.Seed));
}

void ASBEffects::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	for (int32 i = Bits.Num() - 1; i >= 0; --i)
	{
		FBit& B = Bits[i];
		B.Age += DeltaTime;
		if (B.Age >= B.Life || !B.Mesh.IsValid())
		{
			if (B.Mesh.IsValid())
			{
				B.Mesh->SetVisibility(false);
				Idle.Add(B.Mesh);
			}
			Bits.RemoveAtSwap(i);
			continue;
		}
		B.Velocity = B.Velocity * FMath::Exp(-B.Drag * DeltaTime) + FVector(0, 0, B.Lift * DeltaTime);
		B.Mesh->AddWorldOffset(B.Velocity * DeltaTime);
		Show(B);
	}
	for (FFlash& F : Flashes)
	{
		F.Age += DeltaTime;
		if (F.Light.IsValid())
		{
			F.Light->SetIntensity(F.Power * FMath::Square(FMath::Max(1.0 - F.Age / 0.45, 0.0)));
		}
	}
}

void ASBEffects::Explosion(const FVector& At, double R)
{
	auto Up = [] { FVector D = FMath::VRand(); D.Z = FMath::Abs(D.Z) * 0.8 + 0.05; return D; };
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector D = Up();
		if (FBit* B = Emit(ELook::Puff, At + D * R * 0.42 * FMath::FRand()))
		{
			B->Velocity = D * R * FMath::FRandRange(1.0, 2.4);
			B->Drag = 3.2;
			B->Lift = 260.0;
			B->Life = FMath::FRandRange(1.1, 1.9);
			B->Size = R * FMath::FRandRange(0.5, 0.95);
			B->Colours[0] = Hot(TEXT("ff5a1f"), 3.0f);
			B->Colours[1] = Hot(TEXT("b8604a"), 1.6f);
			B->Colours[2] = Hot(TEXT("8d7f94"), 1.1f);
			B->Colours[3] = Hot(TEXT("b5aec4"), 1.2f);
		}
	}
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector D = Up();
		if (FBit* B = Emit(ELook::Puff, At + D * R * 0.3 * FMath::FRand()))
		{
			B->Velocity = D * R * FMath::FRandRange(1.4, 3.6);
			B->Drag = 4.2;
			B->Lift = 200.0;
			B->Life = FMath::FRandRange(0.45, 0.75);
			B->Size = R * FMath::FRandRange(0.45, 0.85);
			B->Colours[0] = Hot(TEXT("ffe58a"), 6.0f);
			B->Colours[1] = Hot(TEXT("ffb52e"), 4.5f);
			B->Colours[2] = Hot(TEXT("ff7a1f"), 3.5f);
			B->Colours[3] = Hot(TEXT("e0392f"), 1.8f);
		}
	}
	for (int32 i = 0; i < 26; ++i)
	{
		if (FBit* B = Emit(ELook::Spark, At))
		{
			B->Velocity = Up() * R * FMath::FRandRange(2.0, 5.0);
			B->Drag = 1.0;
			B->Lift = -1400.0;
			B->Life = FMath::FRandRange(0.5, 1.1);
			B->Size = FMath::FRandRange(8.0, 18.0);
			B->Colours[0] = B->Colours[1] = Hot(TEXT("fff1cf"), 18.0f);
			B->Colours[2] = B->Colours[3] = Hot(TEXT("ff9a3c"), 10.0f);
		}
	}
	if (FBit* B = Emit(ELook::Ring, At))
	{
		B->Life = 0.4;
		B->Size = R;
		for (FLinearColor& C : B->Colours) { C = Hot(TEXT("fff3c4"), 4.0f); }
	}
	FFlash& F = Flashes[NextFlash++ % Flashes.Num()];
	if (F.Light.IsValid())
	{
		F.Light->SetWorldLocation(At + FVector(0, 0, 120));
		F.Light->SetAttenuationRadius(R * 5.0);
		F.Power = 420.0 * R;
		F.Age = 0.0;
	}
}

void ASBEffects::Pop(const FVector& At)
{
	for (int32 i = 0; i < 18; ++i)
	{
		if (FBit* B = Emit(ELook::Spark, At + FMath::VRand() * 40.0))
		{
			B->Velocity = FMath::VRand() * FMath::FRandRange(100.0, 420.0);
			B->Drag = 1.5;
			B->Life = FMath::FRandRange(0.4, 0.8);
			B->Size = FMath::FRandRange(10.0, 22.0);
			B->Colours[0] = Hot(TEXT("e9ffff"), 10.0f);
			B->Colours[1] = B->Colours[2] = B->Colours[3] = Hot(TEXT("62e6e8"), 7.0f);
		}
	}
}

void ASBEffects::Trail(const FVector& At, const FVector& Backwards)
{
	if (FBit* B = Emit(ELook::Puff, At))
	{
		B->Velocity = (Backwards + FMath::VRand() * 0.2) * FMath::FRandRange(100.0, 250.0);
		B->Life = 0.9;
		B->Size = FMath::FRandRange(18.0, 34.0);
		B->Colours[0] = Hot(TEXT("ffe03a"), 9.0f);
		B->Colours[1] = Hot(TEXT("ff8a24"), 2.5f);
		B->Colours[2] = Hot(TEXT("fff6ec"), 1.5f);
		B->Colours[3] = Hot(TEXT("dfe6f5"), 1.4f);
	}
}
