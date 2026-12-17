#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SBAnim.generated.h"

class UAnimSequence;

/** One clip with its own clock. */
struct FSBTrack
{
	const UAnimSequence* Clip = nullptr;
	double Time = 0.0;
	void Advance(double Delta, bool bLoop);
	double Left() const;
};

/** Everything the worker thread needs to build a pose: legs, then arms, then recoil, then flinch. */
struct FSBPose
{
	FSBTrack Legs, LegsOld, Arms, ArmsOld, Kick, Hit;
	float LegsIn = 1.0f, ArmsIn = 1.0f, ArmsWeight = 0.0f, KickWeight = 0.0f, HitWeight = 0.0f;
};

struct FSBAnimProxy : public FAnimInstanceProxy
{
	using FAnimInstanceProxy::FAnimInstanceProxy;
	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;
	FSBPose Pose;
};

/** Animation for every person, without a Blueprint. Legs follow speed; arms hold a separate pose. */
UCLASS(Transient)
class USBAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	static USBAnim* Of(const USkeletalMeshComponent* Mesh);
	void Walk(double Speed, double FullSpeed, bool bAir = false);
	void HoldArms(const TCHAR* Clip);  ///< nullptr: arms swing with the legs
	void Kick();
	void Flinch();
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	FSBPose Pose;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FSBAnimProxy(this); }
private:
	double Rate = 1.0;
	bool bHold = false;
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Clips;
	const UAnimSequence* Clip(const TCHAR* Name);
};
