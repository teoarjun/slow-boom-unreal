#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SBWorld.generated.h"

struct FSBTint;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class UStaticMesh;
class UInstancedStaticMeshComponent;

/** Sole owner of time dilation, and cache of flat-colour materials. */
UCLASS()
class USBWorld : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static USBWorld& Get(const UObject* Context);

	/** Ease towards a time scale. Everything that wants slow motion asks here. */
	void SlowTo(double Scale, double Speed = 8.0);
	void ResetTime();
	double TimeScale() const { return Current; }

	UMaterialInstanceDynamic* Paint(const FLinearColor& Colour);
	UMaterialInstanceDynamic* Toon(const FSBTint& Tint);
	/** Shop sign: Hindi text drawn once into a texture. */
	UMaterialInstanceDynamic* Sign(const FString& Text, const FLinearColor& Back, const FLinearColor& Ink, const FIntPoint& Pixels);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Toons;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> Signs;
	double Current = 1.0, Target = 1.0, From = 1.0, Alpha = 1.0, Rate = 8.0;
	void Apply(double Scale);
};

/** Collects coloured primitives, then emits one instanced component per mesh and colour. */
class FSBKit
{
public:
	enum class EShape : uint8 { Box, Cylinder, Sphere, Cone };

	FSBKit& Box(const FVector& At, const FVector& Size, const FLinearColor& C, const FRotator& R = FRotator::ZeroRotator) { return Add(EShape::Box, At, Size, C, R); }
	/** Upright by default: Size is (diameter, diameter, height). */
	FSBKit& Cyl(const FVector& At, double Radius, double Height, const FLinearColor& C, const FRotator& R = FRotator::ZeroRotator) { return Add(EShape::Cylinder, At, FVector(Radius * 2, Radius * 2, Height), C, R); }
	FSBKit& Ball(const FVector& At, const FVector& Size, const FLinearColor& C) { return Add(EShape::Sphere, At, Size, C, FRotator::ZeroRotator); }
	FSBKit& Cone(const FVector& At, double Radius, double Height, const FLinearColor& C, const FRotator& R = FRotator::ZeroRotator) { return Add(EShape::Cone, At, FVector(Radius * 2, Radius * 2, Height), C, R); }

	TArray<UInstancedStaticMeshComponent*> Build(AActor* Owner, USceneComponent* Parent, bool bCollide = false) const;
	static UStaticMesh* Mesh(EShape Shape);

private:
	struct FPart { EShape Shape; FLinearColor Colour; FTransform Xf; };
	TArray<FPart> Parts;
	FSBKit& Add(EShape S, const FVector& At, const FVector& Size, const FLinearColor& C, const FRotator& R);
};
