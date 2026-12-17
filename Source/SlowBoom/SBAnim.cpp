#include "SBAnim.h"
#include "SBArt.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"

void FSBTrack::Advance(double Delta, bool bLoop)
{
	if (Clip)
	{
		const double Length = Clip->GetPlayLength();
		Time = bLoop && Length > 0.0 ? FMath::Fmod(Time + Delta, Length) : FMath::Min(Time + Delta, Length);
	}
}

double FSBTrack::Left() const { return Clip ? Clip->GetPlayLength() - Time : 0.0; }

void FSBAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Pose = CastChecked<USBAnim>(Instance)->Pose;
}

namespace
{
	void Sample(const FSBTrack& Track, FPoseContext& Out)
	{
		if (Track.Clip)
		{
			FAnimationPoseData Data(Out);
			Track.Clip->GetAnimationPose(Data, FAnimExtractContext(Track.Time, false));
		}
		else
		{
			Out.ResetToRefPose();
		}
	}

	/** Blend a clip over the pose. With Mask, only the marked bones move. */
	void Layer(FPoseContext& Out, const FSBTrack& Track, float Weight, const TArray<bool, TInlineAllocator<96>>* Mask)
	{
		if (Weight <= 0.001f || !Track.Clip)
		{
			return;
		}
		FPoseContext Over(Out);
		Sample(Track, Over);
		for (const FCompactPoseBoneIndex Bone : Out.Pose.ForEachBoneIndex())
		{
			if (!Mask || (*Mask)[Bone.GetInt()])
			{
				Out.Pose[Bone].BlendWith(Over.Pose[Bone], FMath::Min(Weight, 1.0f));
			}
		}
	}
}

bool FSBAnimProxy::Evaluate(FPoseContext& Output)
{
	Sample(Pose.Legs, Output);
	Layer(Output, Pose.LegsOld, 1.0f - Pose.LegsIn, nullptr);

	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	TArray<bool, TInlineAllocator<96>> Arms;
	Arms.Init(false, Output.Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
	{
		const FName Name = Bones.GetReferenceSkeleton().GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt());
		const FCompactPoseBoneIndex Parent = Output.Pose.GetParentBoneIndex(Bone);
		Arms[Bone.GetInt()] = Name == TEXT("Shoulder_L") || Name == TEXT("Shoulder_R") || (Parent.IsValid() && Arms[Parent.GetInt()]);
	}
	if (Pose.ArmsWeight > 0.001f)
	{
		// Settle on one arm pose first, then lay it over the legs.
		FPoseContext Held(Output);
		Held.Pose = Output.Pose;
		Layer(Held, Pose.Arms, 1.0f, &Arms);
		Layer(Held, Pose.ArmsOld, 1.0f - Pose.ArmsIn, &Arms);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			Output.Pose[Bone].BlendWith(Held.Pose[Bone], Pose.ArmsWeight);
		}
	}
	Layer(Output, Pose.Kick, Pose.KickWeight, &Arms);
	Layer(Output, Pose.Hit, Pose.HitWeight, nullptr);
	Output.Pose.NormalizeRotations();
	return true;
}

USBAnim* USBAnim::Of(const USkeletalMeshComponent* Mesh) { return Mesh ? Cast<USBAnim>(Mesh->GetAnimInstance()) : nullptr; }

const UAnimSequence* USBAnim::Clip(const TCHAR* Name)
{
	TObjectPtr<UAnimSequence>& C = Clips.FindOrAdd(Name);
	if (!C)
	{
		C = SBArt::Clip(Name);
	}
	return C;
}

void USBAnim::Walk(double Speed, double FullSpeed, bool bAir)
{
	const UAnimSequence* Want = Clip(bAir ? TEXT("A_Jump") : Speed > 60.0 ? TEXT("A_Run") : TEXT("A_Idle"));
	Rate = Speed > 60.0 && !bAir ? Speed / FullSpeed : 1.0;
	if (Pose.Legs.Clip != Want)
	{
		Pose.LegsOld = Pose.Legs;
		Pose.LegsIn = Pose.Legs.Clip ? 0.0f : 1.0f;
		Pose.Legs = { Want, 0.0 };
	}
}

void USBAnim::HoldArms(const TCHAR* Name)
{
	bHold = Name != nullptr;
	const UAnimSequence* Want = bHold ? Clip(Name) : Pose.Arms.Clip;
	if (Pose.Arms.Clip != Want)
	{
		Pose.ArmsOld = Pose.Arms;
		Pose.ArmsIn = Pose.Arms.Clip ? 0.0f : 1.0f;
		Pose.Arms = { Want, 0.0 };
	}
}

void USBAnim::Kick() { Pose.Kick = { Clip(TEXT("A_Kick")), 0.0 }; }
void USBAnim::Flinch() { Pose.Hit = { Clip(TEXT("A_Hit")), 0.0 }; }

void USBAnim::NativeUpdateAnimation(float Delta)
{
	Super::NativeUpdateAnimation(Delta);
	Pose.Legs.Advance(Delta * Rate, true);
	Pose.LegsOld.Advance(Delta, true);
	Pose.Arms.Advance(Delta, true);
	Pose.LegsIn = FMath::Min(Pose.LegsIn + Delta / 0.14f, 1.0f);
	Pose.ArmsIn = FMath::Min(Pose.ArmsIn + Delta / 0.14f, 1.0f);
	Pose.ArmsWeight = FMath::FInterpConstantTo(Pose.ArmsWeight, bHold ? 1.0f : 0.0f, Delta, 7.0f);
	auto Shot = [Delta](FSBTrack& T, float& Weight, double In, double Out)
	{
		T.Advance(Delta, false);
		Weight = T.Clip ? FMath::Clamp(FMath::Min(T.Time / In, T.Left() / Out), 0.0, 1.0) : 0.0;
	};
	Shot(Pose.Kick, Pose.KickWeight, 0.04, 0.22);
	Shot(Pose.Hit, Pose.HitWeight, 0.06, 0.2);
}
