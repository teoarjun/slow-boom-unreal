#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSlowBoom, Log, All);

namespace SB
{
	// Object channels, declared in Config/DefaultEngine.ini.
	constexpr ECollisionChannel GoonChannel = ECC_GameTraceChannel1;
	constexpr ECollisionChannel HostageChannel = ECC_GameTraceChannel2;

	// Layouts come from the Godot version: metres, +X right, +Y up, -Z forward.
	// Unreal: centimetres, +X forward, +Y right, +Z up.
	inline FVector Pos(double X, double Y, double Z) { return FVector(-Z, X, Y) * 100.0; }
	inline FVector Size(double X, double Y, double Z) { return FVector(Z, X, Y) * 100.0; }
	inline double Yaw(double Radians) { return -FMath::RadiansToDegrees(Radians); }
	inline FLinearColor Hex(const TCHAR* Code) { return FLinearColor(FColor::FromHex(Code)); }

	/** Frame time that ignores slow motion. */
	double RealDelta();
}
