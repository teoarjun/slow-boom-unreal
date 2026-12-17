#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SBPeople.generated.h"

class ASBMission;
class UCapsuleComponent;

/** Placeholder figure built from primitives. Feet at the parent's origin, facing +X. */
namespace SBFigure
{
	void Build(AActor* Owner, USceneComponent* Parent, const FLinearColor& Top, const FLinearColor& Legs, bool bHandsUp, bool bLauncher);
}

/** Third-person hero. The body turns to face where it runs. */
UCLASS()
class ASBHero : public ACharacter
{
	GENERATED_BODY()
public:
	ASBHero();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void Place(const FVector& Feet, double Yaw);
	void Hurt(double Amount);
	FVector Feet() const;
	FVector Head() const { return Feet() + FVector(0, 0, 160); }
	FRotator Aim() const { return FRotator(AimPitch, AimYaw, 0); }

	static constexpr double MaxHealth = 100.0;
	double Health = MaxHealth;
	double AimYaw = 0.0, AimPitch = -7.0;
	double SinceHurt = 99.0;
	bool bActive = false;  ///< false during flight, menus and results
	bool bFrontView = false;
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TObjectPtr<USceneComponent> Figure;
private:
	double Cooldown = 0.0, AimHold = 0.0, Face = 0.0, Stride = 0.0;
};

/** Patrols, fires slow dodgeable shots, and panics when a missile is in the air. */
UCLASS()
class ASBGoon : public AActor
{
	GENERATED_BODY()
public:
	ASBGoon();
	void Setup(ASBMission* InMission, double InPatrol);
	virtual void Tick(float DeltaTime) override;
	void OnBlast(const FVector& At, double Radius);
	void Die(const FVector& Push);
	FVector Feet() const;
	bool bAlive = true;
private:
	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<USceneComponent> Calm;
	UPROPERTY() TObjectPtr<USceneComponent> Panic;
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	FVector Home, Goal, Velocity = FVector::ZeroVector, Spin;
	double Patrol = 300.0, Wait = 0.0, Shoot = 2.0, Think = 0.0, DeadTime = 0.0;
	bool bSeen = false;
	void TurnTo(const FVector& At, double DeltaTime);
	bool CanSee(const FVector& P) const;
	void Tumble(double DeltaTime);
};

/** Airport only. Any blast or building chunk that reaches one fails the mission. */
UCLASS()
class ASBHostage : public AActor
{
	GENERATED_BODY()
public:
	ASBHostage();
	void Setup(ASBMission* InMission);
	void OnBlast(const FVector& At, double Radius);
	void Strike();
private:
	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	bool bHurt = false;
};
