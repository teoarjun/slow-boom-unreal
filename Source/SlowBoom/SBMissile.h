#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBMissile.generated.h"

class ASBMission;
class UStaticMeshComponent;

/** Player-steered rocket. Steering runs in real time while the world runs slow. */
UCLASS()
class ASBMissile : public AActor
{
	GENERATED_BODY()
public:
	ASBMissile();
	void Setup(ASBMission* InMission, const FRotator& Heading);
	virtual void Tick(float DeltaTime) override;

	static constexpr double Speed = 4000.0, Boost = 1.7, MaxFuel = 5.0;
	double Fuel = MaxFuel;
	double Yaw = 0.0, Pitch = 0.0;
	TOptional<FVector> Autopilot;  ///< automated tests only
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Flame;
	double Roll = 0.0, TrailDebt = 0.0;
	void Boom(const FVector& At);
};

/** Slow, bright, dodgeable goon shot. */
UCLASS()
class ASBBullet : public AActor
{
	GENERATED_BODY()
public:
	ASBBullet();
	void Setup(ASBMission* InMission, const FVector& InVelocity);
	virtual void Tick(float DeltaTime) override;
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	FVector Velocity = FVector::ZeroVector;
	double Life = 3.0;
};
