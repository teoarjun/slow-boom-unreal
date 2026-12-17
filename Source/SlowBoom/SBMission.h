#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBDestruction.h"
#include "SBMission.generated.h"

class ASBBullet;
class ASBCamera;
class ASBEffects;
class ASBGoon;
class ASBHero;
class ASBHostage;
class ASBMissile;

struct FSBResult
{
	bool bWon = false;
	int32 Level = 0, Stars = 0, Kills = 0, Total = 0, Shots = 0, Best = 0;
	double TimeLeft = 0.0;
	FText Why;
};

/** Rules of one mission: timer, missiles, chains, stars, win and lose. Layouts live in SBLevels. */
UCLASS()
class ASBMission : public AActor
{
	GENERATED_BODY()
public:
	ASBMission();
	void Setup(int32 InLevel, ASBHero* InHero, ASBCamera* InCamera);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// Events
	void Fire(const FVector& From);
	void OnMissileExploded(const FVector& At);
	void Blast(const FVector& At, double Radius);  ///< every explosion goes through here
	void OnGoonDown(ASBGoon* Goon);
	void GoonShot(const FVector& From, const FVector& At);
	void Win();
	void Lose(const FText& Why);
	int32 GoonsNeeded() const { return FMath::CeilToInt(GoonsTotal * Quota); }
	static int32 StarsFor(int32 Kills) { return Kills >= 6 ? 3 : Kills >= 4 ? 2 : Kills >= 2 ? 1 : 0; }
	int32 LevelStars() const;
	void Notify(const FText& Text, double Seconds = 4.0) { Notice = Text; NoticeLeft = Seconds; }

	// Building blocks for layouts. Positions are Unreal centimetres.
	void AddSolid(const FVector& At, const FVector& Size, double Yaw = 0.0);
	void AddGoon(const FVector& At, double Patrol, const FString& Character);
	ASBVehicle* AddVehicle(ESBVehicle Kind, const FVector& At, double Yaw, const FLinearColor& Paint = FLinearColor::Red);
	ASBBuilding* AddBuilding(const FVector& At, double Yaw, const FSBBuildingPlan& Plan);
	void AddHostage(const FVector& At, double Yaw, const FString& Character);
	void AddBomb(const FVector& At, double Yaw);
	void AddGate(const FVector& At, double Yaw);
	void SpawnDebris(const FString& Mesh, const FSBTint& Tint, const FVector& Size, const FVector& MeshScale, const FTransform& Xf, const FVector& Velocity, bool bLethal);

	template <typename T> T* Spawn(const FTransform& Xf)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		T* A = GetWorld()->SpawnActor<T>(T::StaticClass(), Xf, Params);
		Owned.Add(A);
		return A;
	}

	int32 Level = 0;
	double TimeLeft = 120.0, Quota = 0.75, Meter = 1.0;
	int32 Missiles = 8, GoonsTotal = 0, GoonsDown = 0, Shots = 0, ShotKills = 0, BestShot = 0;
	bool bFinale = false, bOver = false, bReadyToExit = false, bImpact = false;
	double NoticeLeft = 0.0, StarsLeft = 0.0;
	int32 LastStars = 0, LastKills = 0;
	FText Notice;
	FSBResult Result;

	UPROPERTY() TObjectPtr<ASBHero> Hero;
	UPROPERTY() TObjectPtr<ASBCamera> Camera;
	UPROPERTY() TObjectPtr<ASBMissile> Missile;
	UPROPERTY() TObjectPtr<ASBEffects> Effects;
	UPROPERTY() TObjectPtr<ASBGate> Gate;
	UPROPERTY() TObjectPtr<ASBBomb> Bomb;
	UPROPERTY() TArray<TObjectPtr<ASBGoon>> Goons;
	UPROPERTY() TArray<TObjectPtr<ASBHostage>> Hostages;
	UPROPERTY() TArray<TObjectPtr<ASBVehicle>> Vehicles;
	UPROPERTY() TArray<TObjectPtr<ASBBuilding>> Buildings;

private:
	static constexpr int32 DebrisCap = 110;
	UPROPERTY() TArray<TObjectPtr<AActor>> Owned;
	TArray<TWeakObjectPtr<ASBDebris>> Debris;
	double ImpactTime = 0.0, Quiet = 0.0;
	int32 LastBeep = 10;
	void DebrisHits();
	void EndImpact();
	void Finish(bool bWon, const FText& Why);
};

namespace SBLevels
{
	constexpr int32 Count = 3;
	FText Name(int32 Level);
	FText Place(int32 Level);
	FText Hint(int32 Level);
	void Build(ASBMission& M);
}
