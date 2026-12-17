#include "SBWorld.h"
#include "SBArt.h"
#include "SlowBoom.h"
#include "EngineFontServices.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"

double SB::RealDelta() { return FMath::Clamp(FApp::GetDeltaTime(), 0.0, 0.1); }

USBWorld& USBWorld::Get(const UObject* Context)
{
	return *Context->GetWorld()->GetSubsystem<USBWorld>();
}

void USBWorld::SlowTo(double Scale, double Speed)
{
	if (!FMath::IsNearlyEqual(Scale, Target))
	{
		From = Current;
		Alpha = 0.0;
	}
	Target = Scale;
	Rate = Speed;
}

void USBWorld::ResetTime()
{
	Target = 1.0;
	Alpha = 1.0;
	Apply(1.0);
}

void USBWorld::Apply(double Scale)
{
	Current = Scale;
	UGameplayStatics::SetGlobalTimeDilation(this, Scale);
	UGameplayStatics::SetGlobalPitchModulation(this, FMath::Lerp(0.45, 1.0, Scale), 0.0f);
}

void USBWorld::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Alpha = FMath::Min(Alpha + SB::RealDelta() * Rate * 0.35, 1.0);
	const double Want = Alpha < 1.0 ? FMath::Lerp(From, Target, FMath::SmoothStep(0.0, 1.0, Alpha)) : Target;
	if (!FMath::IsNearlyEqual(Want, Current))
	{
		Apply(Want);
	}
}

TStatId USBWorld::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USBWorld, STATGROUP_Tickables);
}

UMaterialInstanceDynamic* USBWorld::Paint(const FLinearColor& Colour)
{
	const uint32 Key = Colour.ToFColor(true).ToPackedARGB();
	if (const TObjectPtr<UMaterialInstanceDynamic>* Found = Paints.Find(Key))
	{
		return *Found;
	}
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
	M->SetVectorParameterValue(TEXT("Color"), Colour);
	Paints.Add(Key, M);
	return M;
}

UMaterialInstanceDynamic* USBWorld::Toon(const FSBTint& T)
{
	TObjectPtr<UMaterialInstanceDynamic>& M = Toons.FindOrAdd(FCrc::MemCrc32(&T, sizeof(T)));
	if (!M)
	{
		M = UMaterialInstanceDynamic::Create(SBArt::Material(TEXT("M_SBToon")), this);
		const TPair<const TCHAR*, FLinearColor> Colours[] = { { TEXT("Wall"), T.Wall }, { TEXT("Ground"), T.Ground }, { TEXT("Trim"), T.Trim }, { TEXT("Awning"), T.Awning }, { TEXT("Paint"), T.Paint }, { TEXT("SignLight"), T.SignLight } };
		for (const auto& C : Colours) { M->SetVectorParameterValue(C.Key, C.Value); }
		const TPair<const TCHAR*, float> Numbers[] = { { TEXT("Grain"), T.Grain }, { TEXT("Dirt"), T.Dirt }, { TEXT("Windows"), T.Windows }, { TEXT("Rim"), T.Rim }, { TEXT("Matte"), T.Matte } };
		for (const auto& N : Numbers) { M->SetScalarParameterValue(N.Key, N.Value); }
	}
	return M;
}

UMaterialInstanceDynamic* USBWorld::Sign(const FString& Text, const FLinearColor& Back, const FLinearColor& Ink, const FIntPoint& Pixels)
{
	TObjectPtr<UMaterialInstanceDynamic>& M = Signs.FindOrAdd(Text + Back.ToString() + Pixels.ToString());
	if (!M)
	{
		UTextureRenderTarget2D* Board = UKismetRenderingLibrary::CreateRenderTarget2D(this, Pixels.X, Pixels.Y, RTF_RGBA8_SRGB, Back, false);  // no mips: they would stay blank
		UKismetRenderingLibrary::ClearRenderTarget2D(this, Board, Back);
		UCanvas* Canvas = nullptr;
		FVector2D Size;
		FDrawToRenderTargetContext Context;
		UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Board, Canvas, Size, Context);
		if (Canvas)
		{
			const double Points = Size.Y * 0.62;
			const FVector2D Full = SBArt::Measure(Text, Points);
			const double K = FMath::Min(Size.X * 0.92 / FMath::Max(Full.X, 1.0), 1.0);
			SBArt::Write(*Canvas, Text, (Size - Full * K) * 0.5, Points * K, Ink);
			FEngineFontServices::Get().UpdateCache();  // new glyphs must reach the GPU before this draw does
		}
		UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
		M = UMaterialInstanceDynamic::Create(SBArt::Material(TEXT("M_SBSign")), this);
		M->SetTextureParameterValue(TEXT("Picture"), Board);
	}
	return M;
}

UStaticMesh* FSBKit::Mesh(EShape Shape)
{
	static const TCHAR* Paths[] = {
		TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
		TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cone.Cone") };
	return LoadObject<UStaticMesh>(nullptr, Paths[static_cast<uint8>(Shape)]);
}

FSBKit& FSBKit::Add(EShape S, const FVector& At, const FVector& Size, const FLinearColor& C, const FRotator& R)
{
	Parts.Add({ S, C, FTransform(R, At, Size / 100.0) });  // basic shapes are 100 cm across
	return *this;
}

TArray<UInstancedStaticMeshComponent*> FSBKit::Build(AActor* Owner, USceneComponent* Parent, bool bCollide) const
{
	TMap<TPair<uint8, uint32>, TArray<FTransform>> Groups;
	TMap<TPair<uint8, uint32>, FLinearColor> Colours;
	for (const FPart& P : Parts)
	{
		const TPair<uint8, uint32> Key(static_cast<uint8>(P.Shape), P.Colour.ToFColor(true).ToPackedARGB());
		Groups.FindOrAdd(Key).Add(P.Xf);
		Colours.Add(Key, P.Colour);
	}
	TArray<UInstancedStaticMeshComponent*> Out;
	USBWorld& World = USBWorld::Get(Owner);
	for (const auto& G : Groups)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Owner);
		C->SetStaticMesh(Mesh(static_cast<EShape>(G.Key.Key)));
		C->SetMaterial(0, World.Paint(Colours[G.Key]));
		if (bCollide)
		{
			C->SetCollisionObjectType(ECC_WorldStatic);
			C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			C->SetCollisionResponseToAllChannels(ECR_Block);
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		C->SetupAttachment(Parent);
		C->RegisterComponent();
		C->AddInstances(G.Value, false, false);
		Out.Add(C);
	}
	return Out;
}
