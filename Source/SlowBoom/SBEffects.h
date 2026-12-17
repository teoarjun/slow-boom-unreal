#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBEffects.generated.h"

class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Fire, smoke, sparks and rings from one pool of meshes. Runs on game time, so slow motion stretches it. */
UCLASS()
class ASBEffects : public AActor
{
	GENERATED_BODY()
public:
	ASBEffects();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void Explosion(const FVector& At, double Radius);
	void Pop(const FVector& At);                              ///< a beaten goon turns into sparks
	void Trail(const FVector& At, const FVector& Backwards);  ///< one missile smoke puff
private:
	enum class ELook : uint8 { Puff, Spark, Ring };
	struct FBit
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FVector Velocity = FVector::ZeroVector;
		double Life = 1.0, Age = 0.0, Size = 1.0, Drag = 0.0, Lift = 0.0;
		ELook Look = ELook::Puff;
		FLinearColor Colours[4];
		float Seed = 0.0f;
	};
	struct FFlash { TWeakObjectPtr<UPointLightComponent> Light; double Age = 9.0, Power = 0.0; };
	static constexpr int32 Cap = 420;
	TArray<FBit> Bits;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Idle;
	TArray<FFlash> Flashes;
	int32 NextFlash = 0;
	UPROPERTY() TObjectPtr<UStaticMesh> PuffMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> RingMesh;
	FBit* Emit(ELook Look, const FVector& At);
	void Show(FBit& B);
};
