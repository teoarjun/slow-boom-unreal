#include "SBMissile.h"
#include "SBArt.h"
#include "SBEffects.h"
#include "SBGame.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ASBMissile::ASBMissile()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
}

void ASBMissile::Setup(ASBMission* InMission, const FRotator& Heading)
{
	Mission = InMission;
	Yaw = Heading.Yaw;
	Pitch = FRotator::NormalizeAxis(Heading.Pitch);
	SetActorRotation(Heading);
	SBArt::Add(this, Body, TEXT("SM_Missile"), FSBTint::Prop());
	Flame = SBArt::Add(this, Body, TEXT("SM_MissileFlame"), FSBTint::Prop(), FTransform(FVector(-75, 0, 0)));
	SBArt::Play(this, TEXT("S_Launch"), 2.0);
	SBArt::Loop(this, TEXT("S_Whoosh"), -4.0);
}

void ASBMissile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mission || IsActorBeingDestroyed())
	{
		return;
	}
	const double Real = SB::RealDelta();
	FVector2D Turn = FVector2D::ZeroVector;
	bool bBoost = false, bDetonate = false;
	if (ASBController* PC = Cast<ASBController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Turn = PC->TakeLook() + FVector2D(PC->Move.X * 97.0, PC->Move.Y * 80.0) * Real;
		bBoost = PC->bBoost;
		bDetonate = PC->TakeFire();
	}
	if (Autopilot)
	{
		const FRotator To = (*Autopilot - GetActorLocation()).Rotation();
		Turn.X = FMath::Clamp(FRotator::NormalizeAxis(To.Yaw - Yaw), -3.4, 3.4);
		Turn.Y = FMath::Clamp(FRotator::NormalizeAxis(To.Pitch - Pitch), -3.4, 3.4);
	}
	Yaw += Turn.X;
	Pitch = FMath::Clamp(Pitch + Turn.Y, -80.0, 80.0);
	Roll = FMath::Lerp(Roll, FMath::Clamp(Turn.X * 16.0, -52.0, 52.0), 1.0 - FMath::Exp(-7.0 * Real));
	SetActorRotation(FRotator(Pitch, Yaw, 0));
	Body->SetRelativeRotation(FRotator(0, 0, Roll));

	const double Gain = bBoost ? Boost : 1.0;
	const FVector From = GetActorLocation();
	const FVector Step = GetActorForwardVector() * Speed * Gain * DeltaTime;
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(SB::GoonChannel);
	Solid.AddObjectTypesToQuery(SB::HostageChannel);
	FHitResult Hit;
	bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, From, From + Step + GetActorForwardVector() * 50.0, Solid);
	FVector At = Hit.ImpactPoint;
	if (!bHit)
	{
		// Proximity fuse: a near miss on a person still counts.
		FCollisionObjectQueryParams People(SB::GoonChannel);
		People.AddObjectTypesToQuery(SB::HostageChannel);
		bHit = GetWorld()->OverlapAnyTestByObjectType(From + Step, FQuat::Identity, People, FCollisionShape::MakeSphere(80));
		At = From + Step;
	}
	Fuel -= DeltaTime * Gain;
	if (bHit)
	{
		Boom(At);
	}
	else if (Fuel <= 0.0 || bDetonate)
	{
		Boom(From);
	}
	else
	{
		SetActorLocation(From + Step);
		Flame->SetRelativeScale3D(FVector(Gain * FMath::FRandRange(0.85, 1.25), 1, 1));
		for (TrailDebt += DeltaTime; TrailDebt > 0.0; TrailDebt -= 0.022)
		{
			Mission->Effects->Trail(From - GetActorForwardVector() * 110.0 + Step * (1.0 - TrailDebt / FMath::Max(double(DeltaTime), 0.001)), -GetActorForwardVector());
		}
	}
}

void ASBMissile::Boom(const FVector& At)
{
	Mission->OnMissileExploded(At);
	Destroy();
}

ASBBullet::ASBBullet()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASBBullet::Setup(ASBMission* InMission, const FVector& InVelocity)
{
	Mission = InMission;
	Velocity = InVelocity;
	UStaticMeshComponent* B = SBArt::Add(this, RootComponent, TEXT("SM_Bullet"), FSBTint());
	B->SetMaterial(0, SBArt::Material(TEXT("M_SBGlow")));
	B->SetCastShadow(false);
	B->SetCustomPrimitiveDataVector4(0, FVector4(12.0, 3.0, 1.0, 1.0));
	SBArt::Play(this, TEXT("S_Shot"), -10.0, 0.9, 1.2);
}

void ASBBullet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Life -= DeltaTime;
	const FVector From = GetActorLocation(), To = From + Velocity * DeltaTime;
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, From, To, Objects))
	{
		if (ASBHero* Hero = Cast<ASBHero>(Hit.GetActor()))
		{
			Hero->Hurt(9.0);
		}
		Destroy();
	}
	else if (Life <= 0.0)
	{
		Destroy();
	}
	else
	{
		SetActorLocation(To);
	}
}
