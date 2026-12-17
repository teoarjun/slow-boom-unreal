#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "SBCamera.generated.h"

class ASBMission;

enum class ESBCameraMode : uint8 { Hero, Missile, Impact, Menu };

/** One camera: behind the hero, behind the missile, around the explosion. Always moves in real time. */
UCLASS()
class ASBCamera : public ACameraActor
{
	GENERATED_BODY()
public:
	ASBCamera();
	virtual void Tick(float DeltaTime) override;
	void SetMode(ESBCameraMode InMode, bool bBlend = true);
	void Impact(const FVector& At);
	void NudgeFocus(const FVector& At);
	FVector AimPoint() const;  ///< world point under the crosshair

	double Shake = 0.0;
	ESBCameraMode Mode = ESBCameraMode::Menu;
	UPROPERTY() TObjectPtr<ASBMission> Mission;
private:
	FTransform Pose, From;
	FVector Focus = FVector::ZeroVector;
	TOptional<FVector> Pivot;
	double Orbit = 0.0, Distance = 1200.0, Blend = 1.0, Clock = 0.0, Fov = 85.0;
	FTransform HeroPose(const FVector& Feet) const;
	FVector Clear(const FVector& A, const FVector& B, double Gap = 0.0) const;
};
