#include "SBPeople.h"
#include "SBAnim.h"
#include "SBArt.h"
#include "SBEffects.h"
#include "SBGame.h"
#include "SBMission.h"
#include "SBMissile.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr double HalfHeight = 88.0;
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
	Person = SBArt::Person(this, Figure, TEXT("meera"));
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
		SBArt::Play(this, TEXT("S_Hurt"));
		if (USBAnim* A = USBAnim::Of(Person)) { A->Flinch(); }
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
			if (USBAnim* A = USBAnim::Of(Person)) { A->Kick(); }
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
	if (USBAnim* A = USBAnim::Of(Person))
	{
		A->Walk(Flat.Size(), 700.0, GetCharacterMovement()->IsFalling() && GetVelocity().Z > 200.0);
		A->HoldArms(TEXT("A_Launcher"));
	}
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
}

void ASBGoon::Setup(ASBMission* InMission, double InPatrol, const FString& Character)
{
	Mission = InMission;
	Patrol = InPatrol;
	AddActorWorldOffset(FVector(0, 0, HalfHeight));
	Home = Goal = GetActorLocation();
	Shoot = FMath::FRandRange(1.0, 2.6);
	Think = FMath::FRand() * 0.3;
	Person = SBArt::Person(this, RootComponent, Character);
	Person->SetRelativeLocation(FVector(0, 0, -HalfHeight));
	if (USBAnim* A = USBAnim::Of(Person)) { A->HoldArms(TEXT("A_Gun")); }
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
	double Speed = 0.0;
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const double Away = FVector::Dist(Cam->GetCameraLocation(), GetActorLocation());
		Person->SetVisibility(Away > 190.0, true);  // never fill the screen
		if (Away > 6000.0)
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
			Speed = 180.0;
		}
		if (bStuck && Wait <= 0.0)
		{
			Wait = FMath::FRandRange(0.8, 2.5);
			Goal = Home + FVector(FMath::FRandRange(-Patrol, Patrol), FMath::FRandRange(-Patrol, Patrol), 0);
		}
	}
	if (USBAnim* A = USBAnim::Of(Person))
	{
		A->Walk(Speed, 300.0);
		A->HoldArms(bScared ? TEXT("A_HandsUp") : Speed > 0.0 ? nullptr : TEXT("A_Gun"));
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
	if (USBAnim* A = USBAnim::Of(Person)) { A->HoldArms(TEXT("A_HandsUp")); }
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
		// No blood: beaten goons dissolve into sparks.
		Mission->Effects->Pop(GetActorLocation());
		SBArt::Play(this, TEXT("S_Pop"), -10.0, 0.45, 0.6);
		Destroy();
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

void ASBHostage::Setup(ASBMission* InMission, const FString& Character)
{
	Mission = InMission;
	Person = SBArt::Person(this, RootComponent, Character);
	if (USBAnim* A = USBAnim::Of(Person))
	{
		A->Walk(0.0, 1.0);
		A->HoldArms(TEXT("A_HandsUp"));
	}
	UStaticMeshComponent* Ring = SBArt::Add(this, RootComponent, TEXT("SM_Ring_Hostage"), FSBTint(), FTransform(FVector(0, 0, 6)));
	Ring->SetMaterial(0, SBArt::Material(TEXT("M_SBGlow")));
	Ring->SetCustomPrimitiveDataVector4(0, FVector4(0.3, 2.2, 5.0, 0.9));
}

void ASBHostage::Cheer()
{
	if (USBAnim* A = USBAnim::Of(Person)) { A->HoldArms(TEXT("A_Wave")); }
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
		Mission->Lose(SBArt::Say(TEXT("Lose.Hostage")));
	}
}
