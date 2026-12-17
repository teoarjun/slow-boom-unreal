// Builds a mission from data/levels/L1..L3.json. Those files are already in Unreal centimetres and degrees.
#include "SBArt.h"
#include "SBMission.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInstanceDynamic.h"

using FObj = TSharedPtr<FJsonObject>;

namespace
{
	FText Line(int32 Level, const TCHAR* What)
	{
		return SBArt::Say(*FString::Printf(TEXT("L%d.%s"), FMath::Clamp(Level, 0, SBLevels::Count - 1) + 1, What));
	}

	FVector Vec(const FObj& O, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>>& A = O->GetArrayField(Field);
		return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber());
	}

	double Yaw(const FObj& O) { double Y = 0.0; O->TryGetNumberField(TEXT("yaw"), Y); return Y; }

	FLinearColor Colour(const FObj& O, const TCHAR* Field) { return SB::Hex(*O->GetStringField(Field)); }

	/** Null and missing fields are simply empty. */
	template <typename F> void Each(const FObj& O, const TCHAR* Field, F&& Body)
	{
		const TArray<TSharedPtr<FJsonValue>>* List;
		if (O->TryGetArrayField(Field, List))
		{
			for (const TSharedPtr<FJsonValue>& V : *List) { Body(V->AsObject()); }
		}
	}

	template <typename T> T* Part(ASBMission& M)
	{
		T* C = NewObject<T>(&M);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(M.GetRootComponent());
		return C;
	}

	void Light(ASBMission& M, const FObj& Look)
	{
		UDirectionalLightComponent* Sun = Part<UDirectionalLightComponent>(M);
		Sun->SetRelativeRotation((-Vec(Look, TEXT("direction_to_sun"))).Rotation());
		Sun->SetIntensity(Look->GetNumberField(TEXT("sun_intensity")) * 6.5);
		Sun->SetLightColor(FMath::Lerp(FLinearColor::White, Colour(Look, TEXT("sun_colour")), 0.5f));  // the atmosphere warms it further
		Sun->SetAtmosphereSunLight(true);
		Sun->LightSourceAngle = 1.2f;  // softer shadow edges with distance
		Sun->bCastCloudShadows = false;
		Sun->RegisterComponent();
		Part<USkyAtmosphereComponent>(M)->RegisterComponent();
		UExponentialHeightFogComponent* Fog = Part<UExponentialHeightFogComponent>(M);
		Fog->SetFogDensity(0.012f);
		Fog->SetFogHeightFalloff(0.12f);
		Fog->RegisterComponent();
		USkyLightComponent* Sky = Part<USkyLightComponent>(M);
		Sky->bRealTimeCapture = true;
		Sky->SetIntensity(1.8f);  // open shade should stay readable
		Sky->SetLightColor(Colour(Look, TEXT("ambient_colour")));
		Sky->RegisterComponent();
		if (UMaterialInterface* Cloud = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
		{
			UVolumetricCloudComponent* Clouds = Part<UVolumetricCloudComponent>(M);
			Clouds->SetMaterial(Cloud);
			Clouds->RegisterComponent();
		}
	}

	FSBTint Finish(const FString& Mesh)
	{
		FSBTint T = FSBTint::Street();
		if (Mesh.Contains(TEXT("Road"))) { T.Grain = 1.0f; T.Matte = 0.7f; }
		else if (Mesh.Contains(TEXT("Skyline"))) { T.Grain = 0.0f; T.Windows = 1.0f; }
		else { T.Dirt = 0.5f; }
		return T;
	}

	FSBTint Finish(const FObj& B)
	{
		FSBTint T = FSBTint::Street();
		T.Wall = Colour(B, TEXT("wall"));
		// Ground floor: the wall colour pulled towards brown, mixed as sRGB like the original.
		const FColor W = FColor::FromHex(B->GetStringField(TEXT("wall"))), Brown = FColor::FromHex(TEXT("b98f78"));
		auto Mix = [](uint8 A, uint8 C) { return uint8(FMath::RoundToInt(FMath::Lerp(float(A), float(C), 0.35f))); };
		T.Ground = FLinearColor(FColor(Mix(W.R, Brown.R), Mix(W.G, Brown.G), Mix(W.B, Brown.B)));
		T.Trim = Colour(B, TEXT("trim"));
		T.Awning = Colour(B, TEXT("awning"));
		T.Dirt = 1.0f;
		return T;
	}

	ESBVehicle Kind(const FString& Name)
	{
		static const TMap<FString, ESBVehicle> Kinds = {
			{ TEXT("rickshaw"), ESBVehicle::Rickshaw }, { TEXT("car"), ESBVehicle::Car }, { TEXT("tempo"), ESBVehicle::Tempo },
			{ TEXT("gas"), ESBVehicle::Gas }, { TEXT("tanker"), ESBVehicle::Tanker }, { TEXT("cart"), ESBVehicle::Cart } };
		return Kinds.FindRef(Name);
	}

	void Building(ASBMission& M, const FObj& O)
	{
		FSBBuildingPlan P;
		P.Size = FIntVector(O->GetIntegerField(TEXT("cells_wide")), O->GetIntegerField(TEXT("floors")), O->GetIntegerField(TEXT("cells_deep")));
		P.bGlass = O->GetBoolField(TEXT("glass"));
		P.Sign = O->GetStringField(TEXT("sign"));
		P.Tint = Finish(O);
		for (const TSharedPtr<FJsonValue>& V : O->GetArrayField(TEXT("cells")))
		{
			const TArray<TSharedPtr<FJsonValue>>& C = V->AsArray();
			FSBBuildingPlan::FCell& Cell = P.Cells.Add(FIntVector(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber()));
			Cell.Mesh = C[3]->AsString();
			if (!C[4]->IsNull()) { Cell.Detail = C[4]->AsString(); }
		}
		M.AddBuilding(Vec(O, TEXT("location")), Yaw(O), P);
	}
}

FText SBLevels::Name(int32 Level) { return Line(Level, TEXT("Name")); }
FText SBLevels::Place(int32 Level) { return Line(Level, TEXT("Place")); }
FText SBLevels::Hint(int32 Level) { return Line(Level, TEXT("Hint")); }

void SBLevels::Build(ASBMission& M)
{
	const FObj L = SBArt::Level(M.Level);
	if (!L)
	{
		return;
	}
	USceneComponent* Root = M.GetRootComponent();
	M.TimeLeft = L->GetNumberField(TEXT("time_seconds"));
	M.Missiles = L->GetIntegerField(TEXT("missiles"));
	M.Quota = L->GetNumberField(TEXT("goon_quota"));
	M.bFinale = L->GetBoolField(TEXT("is_finale"));
	Light(M, L->GetObjectField(TEXT("look")));

	Each(L, TEXT("meshes"), [&](const FObj& O)
	{
		const FString Mesh = O->GetStringField(TEXT("mesh"));
		FVector Scale = FVector::OneVector;
		const TArray<TSharedPtr<FJsonValue>>* S;
		double Uniform;
		if (O->TryGetArrayField(TEXT("scale"), S)) { Scale = Vec(O, TEXT("scale")); }
		else if (O->TryGetNumberField(TEXT("scale"), Uniform)) { Scale = FVector(Uniform); }
		SBArt::Add(&M, Root, Mesh, Finish(Mesh), FTransform(FRotator(0, Yaw(O), 0), Vec(O, TEXT("location")), Scale));
	});

	const FObj* Props;
	if (L->TryGetObjectField(TEXT("props"), Props))
	{
		for (const auto& Kv : (*Props)->Values)
		{
			const FString Name(Kv.Key);
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(&M);
			C->SetStaticMesh(SBArt::Mesh(Name));
			C->SetMaterial(0, USBWorld::Get(&M).Toon(FSBTint::Prop()));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(Root);
			C->RegisterComponent();
			TArray<FTransform> At;
			Each(*Props, *Name, [&](const FObj& O) { At.Add(FTransform(FRotator(0, Yaw(O), 0), Vec(O, TEXT("location")))); });
			C->AddInstances(At, false, false);
		}
	}

	Each(L, TEXT("collision_boxes"), [&](const FObj& O) { M.AddSolid(Vec(O, TEXT("location")), Vec(O, TEXT("size")), Yaw(O)); });
	Each(L, TEXT("buildings"), [&](const FObj& O) { Building(M, O); });
	Each(L, TEXT("vehicles"), [&](const FObj& O) { M.AddVehicle(Kind(O->GetStringField(TEXT("kind"))), Vec(O, TEXT("location")), Yaw(O), Colour(O, TEXT("paint"))); });
	Each(L, TEXT("goons"), [&](const FObj& O) { M.AddGoon(Vec(O, TEXT("location")), O->GetNumberField(TEXT("patrol_radius")), O->GetStringField(TEXT("character"))); });
	Each(L, TEXT("hostages"), [&](const FObj& O) { M.AddHostage(Vec(O, TEXT("location")), Yaw(O), O->GetStringField(TEXT("character"))); });

	const FObj* One;
	if (L->TryGetObjectField(TEXT("gate"), One)) { M.AddGate(Vec(*One, TEXT("location")), Yaw(*One)); }
	if (L->TryGetObjectField(TEXT("bomb"), One)) { M.AddBomb(Vec(*One, TEXT("location")), Yaw(*One)); }
	const FObj Start = L->GetObjectField(TEXT("player_start"));
	M.Hero->Place(Vec(Start, TEXT("location")), Yaw(Start));
}
