#include "SBMissile.h"
#include "SBGame.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SBWorld.h"
#include "SlowBoom.h"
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
	const FLinearColor Red = SB::Hex(TEXT("f0333a")), White = FLinearColor::White;
	FSBKit K;
	K.Cyl(FVector(-5, 0, 0), 20, 70, White, FRotator(90, 0, 0)).Ball(FVector(32, 0, 0), FVector(60, 39, 39), Red);
	K.Cyl(FVector(20, 0, 0), 21, 8, SB::Hex(TEXT("ffe03a")), FRotator(90, 0, 0)).Cyl(FVector(-48, 0, 0), 15, 20, SB::Hex(TEXT("3a3d5c")), FRotator(90, 0, 0));
	K.Ball(FVector(-72, 0, 0), FVector(60, 22, 22), SB::Hex(TEXT("ffa33a")));
	for (int32 i = 0; i < 4; ++i)
	{
		const FQuat Q = FRotator(0, 0, 45 + i * 90.0).Quaternion();
		K.Box(Q.RotateVector(FVector(-30, 29, 0)), FVector(30, 24, 4.5), Red, Q.Rotator());
	}
	K.Build(this, Body);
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
	FSBKit().Ball(FVector::ZeroVector, FVector(20), SB::Hex(TEXT("ff7a4a"))).Build(this, RootComponent);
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
