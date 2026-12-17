#include "SBArt.h"
#include "SBAnim.h"
#include "SBWorld.h"
#include "SlowBoom.h"
#include "Animation/AnimSequence.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineFontServices.h"
#include "Fonts/FontCache.h"
#include "Internationalization/StringTableRegistry.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	FString DataPath(const FString& File) { return FPaths::ProjectDir() / TEXT("data") / File; }

	template <typename T> bool ReadJson(const FString& File, T& Out)
	{
		FString Raw;
		const bool bOk = FFileHelper::LoadFileToString(Raw, *DataPath(File)) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Out);
		UE_CLOG(!bOk, LogSlowBoom, Error, TEXT("Cannot read %s"), *DataPath(File));
		return bOk;
	}

	template <typename T> T* Load(const FString& Folder, const FString& Name)
	{
		T* A = LoadObject<T>(nullptr, *FString::Printf(TEXT("/Game/SlowBoom/%s/%s.%s"), *Folder, *Name, *Name));
		UE_CLOG(!A, LogSlowBoom, Error, TEXT("Missing asset %s/%s. Run Scripts/import.sh"), *Folder, *Name);
		return A;
	}

	struct FPerson { FString Mesh, Weapon; FName Bone; FVector Scale = FVector::OneVector; FTransform Grip; };

	FVector Vec(const TArray<TSharedPtr<FJsonValue>>& A) { return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()); }

	const TMap<FString, FPerson>& People()
	{
		static TMap<FString, FPerson> Map;
		TArray<TSharedPtr<FJsonValue>> List;
		if (Map.IsEmpty() && ReadJson(TEXT("characters.json"), List))
		{
			for (const TSharedPtr<FJsonValue>& V : List)
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				FPerson& P = Map.Add(O->GetStringField(TEXT("id")));
				P.Mesh = FPaths::GetBaseFilename(O->GetStringField(TEXT("file")));
				P.Scale = Vec(O->GetArrayField(TEXT("component_scale")));
				const TSharedPtr<FJsonObject>* W;
				if (O->TryGetObjectField(TEXT("weapon"), W))
				{
					P.Weapon = (*W)->GetStringField(TEXT("mesh"));
					P.Bone = FName((*W)->GetStringField(TEXT("bone")));
					const TSharedPtr<FJsonObject> R = (*W)->GetObjectField(TEXT("unreal_relative"));
					const TArray<TSharedPtr<FJsonValue>>& Q = R->GetArrayField(TEXT("quaternion_xyzw"));
					P.Grip = FTransform(FQuat(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber(), Q[3]->AsNumber()).GetNormalized(), Vec(R->GetArrayField(TEXT("location_cm"))));
				}
			}
		}
		return Map;
	}
}

UStaticMesh* SBArt::Mesh(const FString& Name)
{
	static TMap<FString, FString> Folders;
	TArray<TSharedPtr<FJsonValue>> List;
	if (Folders.IsEmpty() && ReadJson(TEXT("mesh_catalog.json"), List))
	{
		for (const TSharedPtr<FJsonValue>& V : List)
		{
			const FString Folder = FPaths::GetCleanFilename(V->AsObject()->GetStringField(TEXT("folder")));
			Folders.Add(V->AsObject()->GetStringField(TEXT("name")), Folder == TEXT("building_cells") ? TEXT("BuildingCells") : Folder);
		}
	}
	return Load<UStaticMesh>(TEXT("Meshes/") + Folders.FindRef(Name), Name);
}

UMaterialInterface* SBArt::Material(const TCHAR* Name) { return Load<UMaterialInterface>(TEXT("Materials"), Name); }
UAnimSequence* SBArt::Clip(const TCHAR* Name) { return Load<UAnimSequence>(TEXT("Characters"), Name); }
UTexture2D* SBArt::Icon(const TCHAR* Name) { return Load<UTexture2D>(TEXT("UI"), Name); }

UFont* SBArt::Font()
{
	static TStrongObjectPtr<UFont> Font;
	if (!Font)
	{
		Font.Reset(NewObject<UFont>(GetTransientPackage(), TEXT("SBBaloo")));
		Font->FontCacheType = EFontCacheType::Runtime;
		Font->LegacyFontSize = 40;
		Font->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(TEXT("Bold"), FPaths::ProjectDir() / TEXT("assets/fonts/Baloo2-Bold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	return Font.Get();
}

static FShapedGlyphSequencePtr Shape(const FString& Text, double Points)
{
	const TSharedPtr<FSlateFontCache> Cache = FEngineFontServices::Get().GetFontCache();
	if (!Cache)
	{
		return nullptr;
	}
	return Cache->ShapeBidirectionalText(Text, FSlateFontInfo(SBArt::Font(), FMath::Max(Points, 4.0)), 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::FullShaping);
}

FVector2D SBArt::Measure(const FString& Text, double Points)
{
	const FShapedGlyphSequencePtr Line = Shape(Text, Points);
	return Line ? FVector2D(Line->GetMeasuredWidth(), Line->GetMaxTextHeight()) : FVector2D::ZeroVector;
}

void SBArt::Write(UCanvas& Canvas, const FString& Text, const FVector2D& At, double Points, const FLinearColor& Colour, double Shadow)
{
	if (const FShapedGlyphSequencePtr Line = Shape(Text, Points))
	{
		FCanvasShapedTextItem Item(At, Line.ToSharedRef(), Colour);
		if (Shadow > 0.0)
		{
			Item.EnableShadow(FLinearColor(0.02f, 0.013f, 0.12f, 0.9f), FVector2D(Shadow));
		}
		Canvas.DrawItem(Item);
	}
}

UStaticMeshComponent* SBArt::Add(AActor* Owner, USceneComponent* Parent, const FString& Name, const FSBTint& Tint, const FTransform& At)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetStaticMesh(Mesh(Name));
	C->SetMaterial(0, USBWorld::Get(Owner).Toon(Tint));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Parent);
	C->SetRelativeTransform(At);
	C->RegisterComponent();
	return C;
}

USkeletalMeshComponent* SBArt::Person(AActor* Owner, USceneComponent* Parent, const FString& Id)
{
	const FPerson* P = People().Find(Id);
	USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetRelativeRotation(FRotator(0, -90, 0));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	C->SetAnimInstanceClass(USBAnim::StaticClass());
	if (P)
	{
		C->SetSkeletalMeshAsset(Load<USkeletalMesh>(TEXT("Characters"), P->Mesh));
		C->SetRelativeScale3D(P->Scale);
	}
	FSBTint Tint;
	Tint.Rim = 0.5f;
	Tint.Matte = 0.65f;
	C->SetMaterial(0, USBWorld::Get(Owner).Toon(Tint));
	C->RegisterComponent();
	if (P && !P->Weapon.IsEmpty())
	{
		UStaticMeshComponent* W = Add(Owner, C, P->Weapon, FSBTint::Prop(), P->Grip);
		W->AttachToComponent(C, FAttachmentTransformRules::KeepRelativeTransform, P->Bone);
	}
	return C;
}

TSharedPtr<FJsonObject> SBArt::Level(int32 Level)
{
	TSharedPtr<FJsonObject> O;
	ReadJson(FString::Printf(TEXT("levels/L%d.json"), Level + 1), O);
	return O;
}

FText SBArt::Say(const TCHAR* Key)
{
	static const FName Table("SB_Game");
	if (!FStringTableRegistry::Get().FindStringTable(Table))
	{
		FStringTableRegistry::Get().Internal_LocTableFromFile(Table, TEXT("SlowBoom"), TEXT("data/strings_en.csv"), FPaths::ProjectDir());
	}
	return FText::FromStringTable(Table, Key);
}

void SBArt::Play(const UObject* Context, const TCHAR* Sound, double Decibels, double PitchLow, double PitchHigh)
{
	UGameplayStatics::PlaySound2D(Context, Load<USoundWave>(TEXT("Audio"), Sound), FMath::Pow(10.0, Decibels / 20.0), FMath::FRandRange(PitchLow, PitchHigh));
}

UAudioComponent* SBArt::Loop(AActor* Owner, const TCHAR* Sound, double Decibels)
{
	USoundWave* W = Load<USoundWave>(TEXT("Audio"), Sound);
	if (W)
	{
		W->bLooping = true;
	}
	UAudioComponent* A = NewObject<UAudioComponent>(Owner);
	A->SetupAttachment(Owner->GetRootComponent());
	A->SetSound(W);
	A->bAllowSpatialization = false;
	A->SetVolumeMultiplier(FMath::Pow(10.0, Decibels / 20.0));
	A->RegisterComponent();
	A->Play();
	return A;
}
