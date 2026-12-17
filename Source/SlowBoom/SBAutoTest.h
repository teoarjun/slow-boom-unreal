#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBAutoTest.generated.h"

class ASBBuilding;
class ASBGameMode;
class ASBMission;

/**
 * Plays the real game and checks the rules, then exits with code 0 or 1.
 * Run with -SBAutoTest; add -SBShots=/some/dir (without -nullrhi) to save screenshots.
 */
UCLASS()
class ASBAutoTest : public AActor
{
	GENERATED_BODY()
public:
	ASBAutoTest();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
private:
	struct FStep
	{
		TFunction<void()> Begin;
		TFunction<bool()> Done;  ///< polled each frame; null means "after Wait real seconds"
		double Wait = 0.0;
	};
	TArray<FStep> Steps;
	int32 At = 0, Passed = 0, Failed = 0;
	double Elapsed = 0.0;
	bool bBegun = false;
	FString ShotDir;
	// Shared between steps
	int32 Before = 0, Kills = 0, CellsBefore = 0;
	double Mark = 0.0;
	TArray<FVector> Path;
	TWeakObjectPtr<ASBBuilding> Target;

	ASBGameMode& Game() const;
	ASBMission& M() const;
	void Do(TFunction<void()> F, double Wait = 0.0) { Steps.Add({ MoveTemp(F), nullptr, Wait }); }
	void Until(TFunction<bool()> Done, double Timeout) { Steps.Add({ nullptr, MoveTemp(Done), Timeout }); }
	void Check(bool bOk, const FString& What);
	void Snap(const FString& Name);
	void Shoot(const FVector& From, TFunction<TArray<FVector>()> Route, const FString& Tag = FString());
	void Launch(const FVector& From, const TArray<FVector>& Route);
	void MopUp(int32 Tries);
	void Script();
	double LastFrame = 0.0;
	TArray<double> Frames;  ///< real milliseconds per frame
};
