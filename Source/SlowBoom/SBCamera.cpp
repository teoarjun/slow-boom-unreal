#include "SBCamera.h"
#include "SBGame.h"
#include "SBMissile.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ASBCamera::ASBCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;  // after everything it follows has moved
	UCameraComponent* C = GetCameraComponent();
	C->bConstrainAspectRatio = false;
	C->PostProcessBlendWeight = 1.0f;
	FPostProcessSettings& P = C->PostProcessSettings;
	P.bOverride_AutoExposureMethod = true;
	P.AutoExposureMethod = AEM_Manual;  // fixed, so a mission never opens dark and blasts do not dim the street
	P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	P.AutoExposureApplyPhysicalCameraExposure = false;
	P.bOverride_AutoExposureBias = true;
	P.AutoExposureBias = 0.75f;
	P.bOverride_ColorSaturation = true;
	P.ColorSaturation = FVector4(1.12, 1.12, 1.12, 1.0);
	P.bOverride_ColorContrast = true;
	P.ColorContrast = FVector4(1.05, 1.05, 1.05, 1.0);
	P.bOverride_MotionBlurAmount = true;
	P.MotionBlurAmount = 0.1f;
	P.bOverride_BloomIntensity = true;
	P.BloomIntensity = 0.5f;
}

void ASBCamera::SetMode(ESBCameraMode InMode, bool bBlend)
{
	Mode = InMode;
	From = Pose;
	Blend = bBlend ? 0.0 : 1.0;
	if (!bBlend)
	{
		Pivot.Reset();
	}
}

void ASBCamera::Impact(const FVector& At)
{
	Focus = At;
	const FVector Back = Pose.GetLocation() - At;
	Orbit = FMath::Atan2(Back.Y, Back.X);
	Distance = 1200.0;
	SetMode(ESBCameraMode::Impact);
}

void ASBCamera::NudgeFocus(const FVector& At)
{
	if (Mode == ESBCameraMode::Impact)
	{
		Focus = FMath::Lerp(Focus, At, 0.45);
		Distance = FMath::Min(Distance + 120.0, 1800.0);
	}
}

FVector ASBCamera::Clear(const FVector& A, const FVector& B, double Gap) const
{
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, A, B, FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		return B;
	}
	return FMath::Lerp(A, Hit.ImpactPoint, FMath::Clamp(1.0 - Gap / FMath::Max(double(Hit.Distance), 1.0), 0.3, 0.88));
}

FTransform ASBCamera::HeroPose(const FVector& Feet) const
{
	const ASBHero& H = *Mission->Hero;
	const FRotator R = H.bFrontView ? FRotator(-5, H.Figure->GetComponentRotation().Yaw + 180, 0) : H.Aim();
	const FVector P = Feet + FVector(0, 0, 165);
	const FVector Side = H.bFrontView ? FVector::ZeroVector : FRotationMatrix(R).GetUnitAxis(EAxis::Y) * 75.0;
	return FTransform(R, Clear(P, P + Side - R.Vector() * (H.bFrontView ? 260.0 : 420.0)));
}

FVector ASBCamera::AimPoint() const
{
	// The settled pose, not the mid-blend one, so quick shots still go where you look.
	const FTransform T = HeroPose(Mission->Hero->Feet());
	const FVector D = T.GetRotation().GetForwardVector(), End = T.GetLocation() + D * 20000.0;
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(SB::GoonChannel);
	FHitResult Hit;
	return GetWorld()->LineTraceSingleByObjectType(Hit, T.GetLocation() + D * 460.0, End, Objects) ? Hit.ImpactPoint : End;
}

void ASBCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Real = SB::RealDelta();
	Clock += Real;
	FTransform Want = Pose;
	double WantFov = 85.0;
	const ASBController* PC = Cast<ASBController>(UGameplayStatics::GetPlayerController(this, 0));
	const bool bBoost = PC && PC->bBoost;
	if (Mode == ESBCameraMode::Menu || !Mission)
	{
		const double A = FMath::Sin(Clock * 0.12);
		const FVector Eye = SB::Pos(1.5 + A * 2.0, 4.5, 6);
		Want = FTransform((SB::Pos(-A * 2.0, 2.5, -40) - Eye).Rotation(), Eye);
	}
	else if (Mode == ESBCameraMode::Hero)
	{
		const FVector At = Mission->Hero->Feet();
		if (!Pivot || FVector::Dist(*Pivot, At) > 300.0)
		{
			Pivot = At;
		}
		Pivot = FMath::Lerp(*Pivot, At, 1.0 - FMath::Exp(-11.0 * Real));
		Want = HeroPose(*Pivot);
		WantFov = bBoost && Mission->Hero->GetVelocity().Size() > 800.0 ? 88.0 : 85.0;
	}
	else if (Mode == ESBCameraMode::Missile && Mission->Missile)
	{
		const FVector At = Mission->Missile->GetActorLocation();
		const FQuat Q = FQuat::Slerp(Pose.GetRotation(), Mission->Missile->GetActorQuat(), 1.0 - FMath::Exp(-11.0 * Real));
		FVector Eye = At + Q.RotateVector(FVector(-260, 0, 55));
		Eye.Z = FMath::Max(Eye.Z, 30.0);
		Want = FTransform(Q, Eye);
		WantFov = bBoost ? 105.0 : 95.0;
	}
	else if (Mode == ESBCameraMode::Impact)
	{
		Orbit += 0.22 * Real;
		const FVector Eye = Clear(Focus + FVector(0, 0, 300), Focus + FVector(FMath::Cos(Orbit) * Distance, FMath::Sin(Orbit) * Distance, 550 + Distance * 0.15), 160.0);
		Want = FTransform((Focus + FVector(0, 0, 150) - Eye).Rotation(), Eye);
		WantFov = 80.0;
	}
	if (Blend < 1.0)
	{
		Blend = FMath::Min(Blend + Real / 0.4, 1.0);
		const double E = FMath::SmoothStep(0.0, 1.0, Blend);
		Want = FTransform(FQuat::Slerp(From.GetRotation(), Want.GetRotation(), E), FMath::Lerp(From.GetLocation(), Want.GetLocation(), E));
	}
	Pose = Want;
	Fov = FMath::Lerp(Fov, WantFov, 1.0 - FMath::Exp(-6.0 * Real));
	Shake = FMath::Max(Shake - Real * 1.6, 0.0);
	const FVector Jitter = Pose.GetRotation().RotateVector(FVector(0, FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0))) * Shake * Shake * 16.0;
	SetActorLocationAndRotation(Pose.GetLocation() + Jitter, Pose.GetRotation());
	GetCameraComponent()->SetFieldOfView(Fov);
}
