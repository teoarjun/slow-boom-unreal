#include "SBPeople.h"
#include "SBGame.h"
#include "SBMission.h"
#include "SBMissile.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr double HalfHeight = 88.0;
	const FLinearColor Skin = SB::Hex(TEXT("c98250"));
	const FLinearColor Dark = SB::Hex(TEXT("2b2d4a"));
}

void SBFigure::Build(AActor* Owner, USceneComponent* Parent, const FLinearColor& Top, const FLinearColor& Legs, bool bHandsUp, bool bLauncher)
{
	FSBKit K;
	for (double s : { -1.0, 1.0 })
	{
		K.Cyl(FVector(0, 11 * s, 44), 9, 78, Legs).Box(FVector(6, 11 * s, 5), FVector(30, 13, 10), Dark);
		if (bHandsUp)
		{
			K.Cyl(FVector(0, 30 * s, 165), 6, 62, Top, FRotator(0, 0, 14 * s)).Ball(FVector(0, 38 * s, 199), FVector(15), Skin);
		}
		else
		{
			K.Cyl(FVector(18, 25 * s, 118), 6, 55, Top, FRotator(-55, 0, 0)).Ball(FVector(42, 24 * s, 103), FVector(14), Skin);
		}
	}
	K.Cyl(FVector(0, 0, 112), 21, 58, Top).Ball(FVector(0, 0, 140), FVector(42, 50, 24), Top);
	K.Ball(FVector(0, 0, 163), FVector(30, 27, 34), Skin).Ball(FVector(-3, 0, 170), FVector(32, 30, 28), Dark);
	if (bLauncher)
	{
		K.Cyl(FVector(5, 31, 150), 8, 108, Dark, FRotator(90, 0, 0)).Cyl(FVector(58, 31, 150), 10, 10, SB::Hex(TEXT("ffa64d")), FRotator(90, 0, 0));
	}
	else if (!bHandsUp)
	{
		K.Box(FVector(45, 10, 112), FVector(70, 6, 10), Dark);
	}
	K.Build(Owner, Parent);
}

// --- Hero --------------------------------------------------------------------

ASBHero::ASBHero()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(35, HalfHeight);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
	Figure = CreateDefaultSubobject<USceneComponent>(TEXT("Figure"));
	Figure->SetupAttachment(RootComponent);
	Figure->SetRelativeLocation(FVector(0, 0, -HalfHeight));
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->MaxWalkSpeed = 700;
	M->MaxAcceleration = 6000;
	M->BrakingDecelerationWalking = 6000;
	M->GroundFriction = 8;
	M->AirControl = 0.8f;
	M->JumpZVelocity = 750;
	M->GravityScale = 2000.0f / 980.0f;
	M->bOrientRotationToMovement = false;
}

void ASBHero::BeginPlay()
{
	Super::BeginPlay();
	SBFigure::Build(this, Figure, SB::Hex(TEXT("f6e7c8")), SB::Hex(TEXT("34406e")), false, true);
}

FVector ASBHero::Feet() const { return GetActorLocation() - FVector(0, 0, HalfHeight); }

void ASBHero::Place(const FVector& At, double Yaw)
{
	SetActorLocation(At + FVector(0, 0, HalfHeight + 2), false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	AimYaw = Face = Yaw;
	AimPitch = -7.0;
	Figure->SetWorldRotation(FRotator(0, Yaw, 0));
}

void ASBHero::Hurt(double Amount)
{
	if (bActive && Health > 0.0)
	{
		Health = FMath::Max(Health - Amount, 0.0);
		SinceHurt = 0.0;
	}
}

void ASBHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SinceHurt += DeltaTime;
	Cooldown -= DeltaTime;
	AimHold -= DeltaTime;
	if (SinceHurt > 4.0 && Health > 0.0)
	{
		Health = FMath::Min(Health + 18.0 * DeltaTime, MaxHealth);
	}
	ASBController* PC = Cast<ASBController>(GetController());
	if (PC && bActive && Mission)
	{
		const FVector2D Look = PC->TakeLook();
		AimYaw = FRotator::NormalizeAxis(AimYaw + Look.X);
		AimPitch = FMath::Clamp(AimPitch + Look.Y, -63.0, 43.0);
		bFrontView = PC->bFrontView;
		const FVector Dir = FRotator(0, AimYaw, 0).RotateVector(FVector(PC->Move.Y, PC->Move.X, 0)).GetClampedToMaxSize(1.0);
		GetCharacterMovement()->MaxWalkSpeed = PC->bBoost ? 1000 : 700;
		AddMovementInput(Dir);
		if (PC->TakeJump())
		{
			Jump();
		}
		if (PC->TakeFire() && Cooldown <= 0.0 && !bFrontView)
		{
			Cooldown = 0.5;
			AimHold = 0.8;
			Face = AimYaw;
			Mission->Fire(Feet() + FRotator(0, AimYaw, 0).RotateVector(FVector(50, 28, 150)));
		}
	}
	const FVector Flat = GetVelocity() * FVector(1, 1, 0);
	if (AimHold > 0.0)
	{
		Face = AimYaw;
	}
	else if (Flat.Size() > 60.0)
	{
		Face = Flat.Rotation().Yaw;
	}
	const FQuat Want = FRotator(0, Face, 0).Quaternion();
	Figure->SetWorldRotation(FQuat::Slerp(Figure->GetComponentQuat(), Want, 1.0 - FMath::Exp(-14.0 * DeltaTime)));
	Stride += Flat.Size() * DeltaTime * 0.02;  // a light bob until real animation is in
	Figure->SetRelativeLocation(FVector(0, 0, -HalfHeight + FMath::Abs(FMath::Sin(Stride)) * FMath::Min(Flat.Size() * 0.01, 7.0)));
}

// --- Goon --------------------------------------------------------------------

ASBGoon::ASBGoon()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	RootComponent = Capsule;
	Capsule->InitCapsuleSize(35, HalfHeight);
	Capsule->SetCollisionObjectType(SB::GoonChannel);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Calm = CreateDefaultSubobject<USceneComponent>(TEXT("Calm"));
	Panic = CreateDefaultSubobject<USceneComponent>(TEXT("Panic"));
	for (USceneComponent* C : { Calm.Get(), Panic.Get() })
	{
		C->SetupAttachment(RootComponent);
		C->SetRelativeLocation(FVector(0, 0, -HalfHeight));
	}
}

void ASBGoon::Setup(ASBMission* InMission, double InPatrol)
{
	Mission = InMission;
	Patrol = InPatrol;
	AddActorWorldOffset(FVector(0, 0, HalfHeight));
	Home = Goal = GetActorLocation();
	Shoot = FMath::FRandRange(1.0, 2.6);
	Think = FMath::FRand() * 0.3;
	const TCHAR* Tops[] = { TEXT("8a2be2"), TEXT("d62f4b"), TEXT("7a35c9") };
	const FLinearColor Top = SB::Hex(Tops[FMath::RandHelper(3)]);
	SBFigure::Build(this, Calm, Top, SB::Hex(TEXT("3a2a66")), false, false);
	SBFigure::Build(this, Panic, Top, SB::Hex(TEXT("3a2a66")), true, false);
	Panic->SetVisibility(false, true);
}

FVector ASBGoon::Feet() const { return GetActorLocation() - FVector(0, 0, HalfHeight); }

void ASBGoon::TurnTo(const FVector& At, double DeltaTime)
{
	const FRotator Want(0, (At - GetActorLocation()).Rotation().Yaw, 0);
	SetActorRotation(FQuat::Slerp(GetActorQuat(), Want.Quaternion(), 1.0 - FMath::Exp(-9.0 * DeltaTime)));
}

bool ASBGoon::CanSee(const FVector& P) const
{
	const FVector From = Feet() + FVector(0, 0, 150);
	FHitResult Hit;
	return FVector::Dist(From, P) < 3000.0 && !GetWorld()->LineTraceSingleByObjectType(Hit, From, P, FCollisionObjectQueryParams(ECC_WorldStatic));
}

void ASBGoon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bAlive)
	{
		Tumble(DeltaTime);
		return;
	}
	if (!Mission || !Mission->Hero)
	{
		return;
	}
	const bool bScared = Mission->Missile != nullptr;
	if (Panic->IsVisible() != bScared)
	{
		Panic->SetVisibility(bScared, true);
		Calm->SetVisibility(!bScared, true);
	}
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		if (FVector::DistSquared(Cam->GetCameraLocation(), GetActorLocation()) > FMath::Square(6000.0))
		{
			return;  // far away: stand still and cost nothing
		}
	}
	Think -= DeltaTime;
	if (Think <= 0.0)
	{
		Think = 0.3;
		bSeen = Mission->Hero->bActive && CanSee(Mission->Hero->Head());
	}
	if (bScared)
	{
		TurnTo(Mission->Missile->GetActorLocation(), DeltaTime);
	}
	else if (bSeen)
	{
		TurnTo(Mission->Hero->GetActorLocation(), DeltaTime);
		Shoot -= DeltaTime;
		if (Shoot <= 0.0)
		{
			Shoot = FMath::FRandRange(1.6, 2.8);
			Mission->GoonShot(Feet() + GetActorQuat().RotateVector(FVector(90, 10, 112)), Mission->Hero->Feet() + FVector(0, 0, 100));
		}
	}
	else
	{
		Wait -= DeltaTime;
		const FVector To = (Goal - GetActorLocation()) * FVector(1, 1, 0);
		bool bStuck = To.Size() < 50.0;
		if (!bStuck && Wait <= 0.0)
		{
			FHitResult Hit;
			AddActorWorldOffset(To.GetSafeNormal() * 180.0 * DeltaTime, true, &Hit);
			TurnTo(Goal, DeltaTime);
			bStuck = Hit.bBlockingHit;
		}
		if (bStuck && Wait <= 0.0)
		{
			Wait = FMath::FRandRange(0.8, 2.5);
			Goal = Home + FVector(FMath::FRandRange(-Patrol, Patrol), FMath::FRandRange(-Patrol, Patrol), 0);
		}
	}
}

void ASBGoon::OnBlast(const FVector& At, double Radius)
{
	const FVector C = Feet() + FVector(0, 0, 90);
	if (FVector::Dist(C, At) < Radius + 40.0)
	{
		Die((C - At).GetSafeNormal() * 900.0 + FVector(0, 0, 700));
	}
}

void ASBGoon::Die(const FVector& Push)
{
	if (!bAlive)
	{
		return;
	}
	bAlive = false;
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Velocity = Push;
	Spin = FMath::VRand() * 500.0;
	Panic->SetVisibility(true, true);
	Calm->SetVisibility(false, true);
	Mission->OnGoonDown(this);
}

void ASBGoon::Tumble(double DeltaTime)
{
	DeadTime += DeltaTime;
	Velocity.Z -= 1600.0 * DeltaTime;
	AddActorWorldOffset(Velocity * DeltaTime);
	AddActorLocalRotation(FRotator(Spin.X, Spin.Y, Spin.Z) * DeltaTime);
	if (DeadTime > 0.9 || (Feet().Z < 10.0 && DeadTime > 0.2))
	{
		Destroy();  // no blood: beaten goons simply vanish
	}
}

// --- Hostage -----------------------------------------------------------------

ASBHostage::ASBHostage()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->SetupAttachment(RootComponent);
	Capsule->InitCapsuleSize(40, HalfHeight);
	Capsule->SetRelativeLocation(FVector(0, 0, HalfHeight));
	Capsule->SetCollisionObjectType(SB::HostageChannel);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
}

void ASBHostage::Setup(ASBMission* InMission)
{
	Mission = InMission;
	SBFigure::Build(this, RootComponent, SB::Hex(TEXT("ff9f1c")), SB::Hex(TEXT("2f5fd0")), true, false);
	FSBKit().Cyl(FVector(0, 0, 3), 70, 4, SB::Hex(TEXT("4fb8ff"))).Build(this, RootComponent);
}

void ASBHostage::OnBlast(const FVector& At, double Radius)
{
	if (FVector::Dist(GetActorLocation() + FVector(0, 0, 90), At) < Radius + 50.0)
	{
		Strike();
	}
}

void ASBHostage::Strike()
{
	if (!bHurt)
	{
		bHurt = true;
		Mission->Lose(NSLOCTEXT("SB", "LoseHostage", "A hostage was hurt. Steer carefully!"));
	}
}
