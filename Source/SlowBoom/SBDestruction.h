#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SBWorld.h"
#include "SBDestruction.generated.h"

class ASBMission;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Expanding solid puffs and a flash. Placeholder until Niagara effects are in. */
UCLASS()
class ASBExplosion : public AActor
{
	GENERATED_BODY()
public:
	ASBExplosion();
	void Setup(double InRadius);
	virtual void Tick(float DeltaTime) override;
private:
	struct FPuff { TWeakObjectPtr<UStaticMeshComponent> Mesh; FVector Dir; double Size; };
	TArray<FPuff> Puffs;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
	double Radius = 500.0, Age = 0.0;
};

/** A flying chunk. Lethal chunks (building pieces) knock goons out and hurt hostages. */
UCLASS()
class ASBDebris : public AActor
{
	GENERATED_BODY()
public:
	ASBDebris();
	void Setup(const FVector& Size, const FLinearColor& Colour, const FVector& Velocity, bool bInLethal);
	void OnBlast(const FVector& At, double Radius);
	virtual void Tick(float DeltaTime) override;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	double Reach = 50.0;
	bool bLethal = false;
private:
	double Life = 7.0;
	FVector FullScale = FVector::OneVector;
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

struct FSBBuildingStyle
{
	FLinearColor Wall, Trim, Awning;
	bool bTiled = true, bGlass = false;
};

/** Block building. Cells in a blast shatter; cells that lose their support fall. Front is local -X. */
UCLASS()
class ASBBuilding : public AActor
{
	GENERATED_BODY()
public:
	ASBBuilding();
	void Setup(ASBMission* InMission, const FIntVector& InCells, const FSBBuildingStyle& InStyle);
	void OnBlast(const FVector& At, double Radius);
	int32 CellsLeft() const { return Alive.Num(); }
	FIntVector Cells = FIntVector(2, 3, 2);  ///< width, floors, depth
	bool bBroken = false;
private:
	UPROPERTY() TObjectPtr<ASBMission> Mission;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> View;
	FSBBuildingStyle Style;
	TSet<FIntVector> Alive;
	FVector Centre(const FIntVector& C) const;
	void Redraw();
	void AddCell(FSBKit& Detail, const FIntVector& C) const;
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
};
