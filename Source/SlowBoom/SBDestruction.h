#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBArt.h"
#include "SBWorld.h"
#include "SBDestruction.generated.h"

class ASBMission;
class UBoxComponent;
class UStaticMeshComponent;

/** A flying chunk. Lethal chunks (building pieces) knock goons out and hurt hostages. */
UCLASS()
class ASBDebris : public AActor
{
	GENERATED_BODY()
public:
	ASBDebris();
	/** Size is the piece; the mesh is scaled by MeshScale inside it. */
	void Setup(const FString& MeshName, const FSBTint& Tint, const FVector& Size, const FVector& MeshScale, const FVector& Velocity, bool bInLethal);
	void OnBlast(const FVector& At, double Radius);
	virtual void Tick(float DeltaTime) override;

	UPROPERTY() TObjectPtr<UBoxComponent> Box;
	double Reach = 50.0;
	bool bLethal = false;
private:
	double Life = 7.0;
};

UENUM()
enum class ESBVehicle : uint8 { Rickshaw, Car, Tempo, Gas, Tanker, Cart };

/** Anything that chains. A blast lights a short fuse, so explosions ripple like dominoes. */
UCLASS()
class ASBVehicle : public AActor
{
	GENERATED_BODY()
public:
	ASBVehicle();
	void Setup(ASBMission* InMission, ESBVehicle InKind, const FLinearColor& InPaint);
	void OnBlast(const FVector& At, double Radius);
	virtual void Tick(float DeltaTime) override;
	bool IsLit() const { return bLit; }
private:
	UPROPERTY() TObjectPtr<UBoxComponent> Body;
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	ESBVehicle Kind = ESBVehicle::Car;
	FLinearColor Paint;
	FVector Push = FVector::ZeroVector;
	double Fuse = 0.0;
	bool bLit = false;
	void Explode();
};

/** One building from a level file. */
struct FSBBuildingPlan
{
	struct FCell { FString Mesh, Detail; };
	FIntVector Size = FIntVector(2, 3, 2);  ///< width, floors, depth
	TMap<FIntVector, FCell> Cells;          ///< column, floor, depth
	FSBTint Tint;
	FString Sign;
	bool bGlass = false;
};

/** Cells in a blast shatter; cells that lose their support fall. Front is local -X. */
UCLASS()
class ASBBuilding : public AActor
{
	GENERATED_BODY()
public:
	ASBBuilding();
	void Setup(ASBMission* InMission, const FSBBuildingPlan& InPlan);
	void OnBlast(const FVector& At, double Radius);
	int32 CellsLeft() const { return Alive.Num(); }
	FIntVector Cells = FIntVector(2, 3, 2);  ///< width, floors, depth
	bool bBroken = false;
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> View;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SignParts;
	FSBBuildingPlan Plan;
	TSet<FIntVector> Alive;
	FVector Centre(const FIntVector& C) const;
	void Redraw();
	void AddSign();
	void Shatter(const FIntVector& C, const FVector& At);
};

/** Street exit. Opens once enough goons are beaten; walking through wins. */
UCLASS()
class ASBGate : public AActor
{
	GENERATED_BODY()
public:
	ASBGate();
	void Setup(ASBMission* InMission);
	void Open();
	virtual void Tick(float DeltaTime) override;
	bool bOpen = false;
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TObjectPtr<UBoxComponent> Door;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Veil;
	double Lift = 0.0;
};

/** Airport finale. Stand in the ring to defuse; a blast that reaches it fails the mission. */
UCLASS()
class ASBBomb : public AActor
{
	GENERATED_BODY()
public:
	ASBBomb();
	void Setup(ASBMission* InMission);
	void OnBlast(const FVector& At, double Radius);
	virtual void Tick(float DeltaTime) override;
	static constexpr double Ring = 260.0;
	static constexpr double Need = 3.0;
	double Progress = 0.0;
	bool bArmed = false, bDone = false;
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Disc;
	double NextBeep = 0.0;
};
