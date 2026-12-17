#pragma once

#include "CoreMinimal.h"

class AActor;
class FJsonObject;
class UFont;
class UAudioComponent;
class UCanvas;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UAnimSequence;
class UMaterialInterface;
class UTexture2D;

/** Colours and finish of M_SBToon. Slots multiply the colours painted in the mesh. Floats only: it is hashed as bytes. */
struct FSBTint
{
	FLinearColor Wall = FLinearColor::White, Ground = FLinearColor::White, Trim = FLinearColor::White;
	FLinearColor Awning = FLinearColor::White, Paint = FLinearColor::White, SignLight = FLinearColor::White;
	float Grain = 0.0f, Dirt = 0.0f, Windows = 0.0f, Rim = 0.0f, Matte = 0.82f;

	static FSBTint Prop() { FSBTint T; T.Rim = 0.12f; T.Matte = 0.6f; return T; }
	static FSBTint Street() { FSBTint T; T.Grain = 0.5f; return T; }
	static FSBTint Painted(const FLinearColor& C) { FSBTint T = Prop(); T.Paint = C; T.Matte = 0.4f; return T; }
};

/** Everything that comes from assets/ and data/ in the repo. */
namespace SBArt
{
	UStaticMesh* Mesh(const FString& Name);
	UMaterialInterface* Material(const TCHAR* Name);
	UAnimSequence* Clip(const TCHAR* Name);
	UTexture2D* Icon(const TCHAR* Name);
	UFont* Font();  ///< Baloo 2, with Devanagari

	/** Width and height of a line. Points is the font size. */
	FVector2D Measure(const FString& Text, double Points);
	/** Draw one line with full shaping. Canvas's own text functions place Hindi vowel signs and conjuncts wrongly. */
	void Write(UCanvas& Canvas, const FString& Text, const FVector2D& At, double Points, const FLinearColor& Colour, double Shadow = 0.0);

	/** Static mesh with a tint, no collision. */
	UStaticMeshComponent* Add(AActor* Owner, USceneComponent* Parent, const FString& Name, const FSBTint& Tint, const FTransform& At = FTransform::Identity);
	/** Rigged character with its weapon, feet at the parent's origin, facing +X. Id as in data/characters.json. */
	USkeletalMeshComponent* Person(AActor* Owner, USceneComponent* Parent, const FString& Id);

	TSharedPtr<FJsonObject> Level(int32 Level);
	FText Say(const TCHAR* Key);  ///< Hindi text from data/strings_hi.csv

	void Play(const UObject* Context, const TCHAR* Sound, double Decibels = 0.0, double PitchLow = 1.0, double PitchHigh = 1.0);
	UAudioComponent* Loop(AActor* Owner, const TCHAR* Sound, double Decibels = 0.0);
}
