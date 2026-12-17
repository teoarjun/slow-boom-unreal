// Layouts of the three missions, ported from the Godot version's level_data.gd.
// Coordinates go through SB::Pos, so they read the same as the original: x right, y up, -z forward.
#include "SBMission.h"
#include "SBPeople.h"
#include "SlowBoom.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"

#define LOCTEXT_NAMESPACE "SBLevels"

using SB::Hex;
using SB::Pos;
using SB::Size;

FText SBLevels::Name(int32 Level)
{
	const FText Names[] = { LOCTEXT("N0", "Chowk Lane"), LOCTEXT("N1", "The Bend"), LOCTEXT("N2", "Indraprastha International") };
	return Names[FMath::Clamp(Level, 0, Count - 1)];
}

FText SBLevels::Hint(int32 Level)
{
	const FText Hints[] = {
		LOCTEXT("H0", "Aim at the vehicles: one blast, many goons!"),
		LOCTEXT("H1", "Steer the missile round the corner. Goons are hiding there."),
		LOCTEXT("H2", "Hostages stand in blue rings. No blasts near them or the bomb!") };
	return Hints[FMath::Clamp(Level, 0, Count - 1)];
}

namespace
{
	const TCHAR* Walls[] = { TEXT("d99a45"), TEXT("cf7257"), TEXT("4fa79e"), TEXT("d9b75a"), TEXT("79b06c"), TEXT("d387a0"), TEXT("6496c4"), TEXT("a587c6") };
	const TCHAR* Awnings[] = { TEXT("f0433f"), TEXT("17a398"), TEXT("ff9f1c"), TEXT("3b78e0"), TEXT("9b4dca") };
	const TCHAR* Paints[] = { TEXT("f0433f"), TEXT("2f86eb"), TEXT("ffffff"), TEXT("ffc928"), TEXT("22b07d"), TEXT("ff7ab8") };

	/** One layout being built: seeded randomness and a kit for static scenery. */
	struct FBuilder
	{
		ASBMission& M;
		FRandomStream Rng;
		FSBKit Kit;

		FLinearColor AnyPaint() { return Hex(Paints[Rng.RandHelper(6)]); }

		void Road(const FVector& At, const FVector& Sz, const TCHAR* Colour = TEXT("5b6076")) { Kit.Box(At, Sz, Hex(Colour)); }

		void Ground(double X, double Z, double W, double D, const TCHAR* Colour)
		{
			M.AddSolid(Pos(X, -0.5, Z), Size(W, 1, D));
			Kit.Box(Pos(X, -0.5, Z), Size(W, 1, D), Hex(Colour));
		}

		void Wall(const FVector& At, const FVector& Sz, const TCHAR* Colour)
		{
			const FLinearColor C = Hex(Colour);
			M.AddSolid(At, Sz, &C);
		}

		/** Buildings from A to B (x, z metres), all facing Face. */
		void Row(FVector2D A, FVector2D B, FVector2D Face, int32 N)
		{
			const FVector2D Dir = (B - A).GetSafeNormal();
			const double Length = FVector2D::Distance(A, B);
			double At = 0.0;
			while (Length - At > 5.9)
			{
				const int32 W = Length - At > 8.9 && Rng.FRand() < 0.6f ? 3 : 2;
				const FVector2D C = A + Dir * (At + W * 1.5) - Face * 3.0;
				FSBBuildingStyle S;
				S.Wall = Hex(Walls[(N * 3 + Rng.RandHelper(2)) % 8]);
				S.Trim = Hex(Rng.RandHelper(2) ? TEXT("fff4dc") : TEXT("f3f0ff"));
				S.Awning = Hex(Awnings[Rng.RandHelper(5)]);
				S.bTiled = Rng.FRand() < 0.55f;
				M.AddBuilding(Pos(C.X, 0, C.Y), SB::Yaw(FMath::Atan2(Face.X, Face.Y)), FIntVector(W, Rng.RandRange(2, 4), 2), S);
				At += W * 3.0 + Rng.FRandRange(0.4f, 1.6f);
				++N;
			}
		}

		void Tree(double X, double Z)
		{
			const FVector P = Pos(X, 0, Z);
			M.AddSolid(P + FVector(0, 0, 130), FVector(60, 60, 260));
			Kit.Cyl(P + FVector(0, 0, 130), 14, 260, Hex(TEXT("6e4a30")));
			Kit.Ball(P + FVector(0, 0, 340), FVector(260, 260, 210), Hex(TEXT("4f8f3d"))).Ball(P + FVector(60, 50, 410), FVector(180, 180, 150), Hex(TEXT("6aa84a")));
		}

		void Stall(double X, double Z, const TCHAR* Cloth)
		{
			const FVector P = Pos(X, 0, Z);
			M.AddSolid(P + FVector(0, 0, 55), FVector(200, 90, 110));
			Kit.Box(P + FVector(0, 0, 50), FVector(200, 90, 100), Hex(TEXT("8c5431"))).Box(P + FVector(0, 0, 225), FVector(230, 140, 10), Hex(Cloth));
			for (double s : { -1.0, 1.0 })
			{
				Kit.Cyl(P + FVector(100 * s, 0, 112), 4, 224, Hex(TEXT("3a3d5c")));
			}
			for (int32 i = 0; i < 6; ++i)
			{
				Kit.Ball(P + FVector(-80 + i * 32, 0, 110), FVector(26), Hex(Awnings[i % 5]));
			}
		}

		void Lamp(const FVector& P, const FVector& Toward)
		{
			Kit.Cyl(P + FVector(0, 0, 240), 7, 480, Hex(TEXT("3a3d5c"))).Box(P + Toward * 60 + FVector(0, 0, 480), FVector(20) + Toward.GetAbs() * 110, Hex(TEXT("3a3d5c")));
		}

		void Dashes(const FVector& A, const FVector& B)
		{
			const FVector Dir = (B - A).GetSafeNormal();
			for (double D = 0; D < FVector::Dist(A, B); D += 600)
			{
				Kit.Box(A + Dir * D + FVector(0, 0, 6), FVector(15) + Dir.GetAbs() * 220 - FVector(0, 0, 13), Hex(TEXT("e8e4d4")));
			}
		}

		void Skyline(double X, double Z, double R)
		{
			const TCHAR* Blues[] = { TEXT("8fb0d8"), TEXT("a9c0e0"), TEXT("9cb9d4"), TEXT("b7c0de") };
			for (int32 i = 0; i < 58; ++i)
			{
				const double A = UE_TWO_PI * i / 58, Far = R * (1.0 + 0.14 * (i % 3)), H = Rng.FRandRange(12.0f, 30.0f) * (i % 7 == 0 ? 1.7 : 1.0);
				Kit.Box(Pos(X + FMath::Cos(A) * Far, H * 0.5 - 1, Z + FMath::Sin(A) * Far), Size(9, H, Rng.FRandRange(7.0f, 15.0f)), Hex(Blues[i % 4]), FRotator(0, FMath::RadiansToDegrees(A), 0));
			}
			Kit.Box(Pos(X, -1.2, Z), Size(R * 3.4, 0.4, R * 3.4), Hex(TEXT("9db8a0")));
		}

		/** Domed landmark blockout: inspired by Pune, never breakable. */
		void Monument(double X, double Z, double W, double D, double H, const TCHAR* Stone, int32 Domes)
		{
			Wall(Pos(X, H * 0.5, Z), Size(W, H, D), Stone);
			for (int32 i = 0; i < Domes; ++i)
			{
				const double T = Domes == 1 ? 0.0 : (double(i) / (Domes - 1) - 0.5) * 0.8;
				const bool bLong = D > W;
				const FVector P = Pos(X + (bLong ? 0 : T * W), H, Z + (bLong ? T * D : 0));
				Kit.Cyl(P + FVector(0, 0, 60), 170, 120, Hex(TEXT("f0e2c4"))).Ball(P + FVector(0, 0, 130), FVector(340, 340, 380), Hex(TEXT("e6c27a"))).Cone(P + FVector(0, 0, 370), 18, 130, Hex(TEXT("ffc928")));
			}
		}
	};

	template <typename T> T* Part(ASBMission& M)
	{
		T* C = NewObject<T>(&M);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(M.GetRootComponent());
		return C;
	}

	/** Morning, noon and golden hour of one bright day. */
	void Light(ASBMission& M)
	{
		struct FLook { FVector Sun; const TCHAR* Colour; float Lux; };
		const FLook Looks[] = {
			{ Pos(0.45, 0.6, -0.65), TEXT("fff0cf"), 8.0f }, { Pos(0.5, 0.8, -0.3), TEXT("fff6de"), 9.0f }, { Pos(-0.6, 0.35, -0.75), TEXT("ffdca0"), 8.0f } };
		const FLook& L = Looks[M.Level];
		UDirectionalLightComponent* Sun = Part<UDirectionalLightComponent>(M);
		Sun->SetRelativeRotation((-L.Sun).Rotation());
		Sun->SetIntensity(L.Lux);
		Sun->SetLightColor(Hex(L.Colour));
		Sun->SetAtmosphereSunLight(true);
		Sun->RegisterComponent();
		Part<USkyAtmosphereComponent>(M)->RegisterComponent();
		UExponentialHeightFogComponent* Fog = Part<UExponentialHeightFogComponent>(M);
		Fog->SetFogDensity(0.012f);
		Fog->SetFogHeightFalloff(0.15f);
		Fog->RegisterComponent();
		USkyLightComponent* Sky = Part<USkyLightComponent>(M);
		Sky->bRealTimeCapture = true;
		Sky->SetIntensity(2.6f);  // open shade should stay readable
		Sky->RegisterComponent();
		UPostProcessComponent* Post = Part<UPostProcessComponent>(M);
		Post->bUnbound = true;
		FPostProcessSettings& P = Post->Settings;
		P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = true;
		P.AutoExposureMinBrightness = 1.6f;  // near-fixed, so a mission never opens dark
		P.AutoExposureMaxBrightness = 2.2f;
		P.bOverride_AutoExposureBias = true;
		P.AutoExposureBias = 1.3f;
		P.bOverride_MotionBlurAmount = true;
		P.MotionBlurAmount = 0.25f;
		P.bOverride_BloomIntensity = true;
		P.BloomIntensity = 0.5f;
		Post->RegisterComponent();
	}

	void StreetOne(FBuilder& B)
	{
		ASBMission& M = B.M;
		M.TimeLeft = 150;
		M.Missiles = 9;
		B.Ground(0, -62, 70, 190, TEXT("bfa77c"));
		B.Road(Pos(0, 0.02, -62), Size(10, 0.06, 160));
		for (int32 s : { -1, 1 })
		{
			B.Road(Pos(6.6 * s, 0.05, -62), Size(3, 0.12, 160), TEXT("d6bd8c"));
			M.AddSolid(Pos(17.5 * s, 8, -62), Size(1, 18, 190));
			B.Wall(Pos(5.4 * s, 1.6, -70), Size(6.2, 3.2, 0.8), TEXT("a78b72"));  // a wall with one gap to thread
		}
		B.Row({ -8.4, 16 }, { -8.4, -88 }, { 1, 0 }, 0);
		B.Row({ -8.4, -120 }, { -8.4, -134 }, { 1, 0 }, 3);
		B.Row({ 8.4, 16 }, { 8.4, -134 }, { -1, 0 }, 6);
		M.AddSolid(Pos(0, 8, 18), Size(40, 18, 1));
		B.Dashes(Pos(0, 0, 12), Pos(0, 0, -132));
		for (int32 i = 0; i < 14; ++i)
		{
			const double s = i % 2 ? -1 : 1;
			B.Lamp(Pos(5.6 * s, 0, 8 - i * 10.5), FVector(0, -s, 0));
		}
		for (const FVector2D& T : { FVector2D(-6.8, 4), FVector2D(6.8, -24), FVector2D(-6.8, -60), FVector2D(6.8, -96) }) { B.Tree(T.X, T.Y); }
		for (const FVector2D& T : { FVector2D(6.5, 3), FVector2D(-6.5, -19), FVector2D(-6.5, -39), FVector2D(6.5, -62), FVector2D(6.5, -90), FVector2D(6.5, -123) }) { B.Stall(T.X, T.Y, Awnings[int32(FMath::Abs(T.Y)) % 5]); }
		B.Skyline(0, -60, 125);
		B.Monument(-13.5, -104, 8, 26, 9, TEXT("e8d3a6"), 3);

		M.AddVehicle(ESBVehicle::Rickshaw, Pos(3.2, 0, -26), SB::Yaw(0.3));
		M.AddVehicle(ESBVehicle::Rickshaw, Pos(0.4, 0, -29), SB::Yaw(-0.5));
		M.AddGoons(Pos(1.5, 0, -27.5), 5, 340);
		M.AddVehicle(ESBVehicle::Car, Pos(-2.8, 0, -50), SB::Yaw(0.2), B.AnyPaint());
		M.AddVehicle(ESBVehicle::Gas, Pos(-6.6, 0.1, -52), 0);
		M.AddVehicle(ESBVehicle::Car, Pos(1.6, 0, -54), SB::Yaw(-0.4), B.AnyPaint());
		M.AddGoons(Pos(-1, 0, -52), 6, 400);
		M.AddVehicle(ESBVehicle::Tempo, Pos(-2.6, 0, -84), SB::Yaw(0.15), Hex(TEXT("346ca9")));
		M.AddVehicle(ESBVehicle::Gas, Pos(1.8, 0, -86), 0);
		M.AddGoons(Pos(-0.5, 0, -85), 6, 400);
		M.AddVehicle(ESBVehicle::Car, Pos(3.0, 0, -110), SB::Yaw(0.1), B.AnyPaint());
		M.AddVehicle(ESBVehicle::Rickshaw, Pos(-0.6, 0, -113), SB::Yaw(0.9));
		M.AddVehicle(ESBVehicle::Gas, Pos(-6.4, 0.1, -114), 0);
		M.AddVehicle(ESBVehicle::Car, Pos(-3.6, 0, -117), SB::Yaw(0.1), B.AnyPaint());
		M.AddGoons(Pos(-0.5, 0, -114), 7, 460);
		M.AddGate(Pos(0, 0, -138), 0);
		M.Hero->Place(Pos(0, 0.1, 10), 0);
	}

	/** L-shaped: the second half is hidden, so the missile has to turn. */
	void StreetTwo(FBuilder& B)
	{
		ASBMission& M = B.M;
		M.TimeLeft = 180;
		M.Missiles = 9;
		B.Ground(40, -40, 170, 140, TEXT("c2ac82"));
		B.Road(Pos(0, 0.02, -27), Size(9, 0.06, 90));
		B.Road(Pos(48, 0.02, -67.5), Size(87, 0.06, 9));
		B.Row({ -7.4, 16 }, { -7.4, -74 }, { 1, 0 }, 2);
		B.Row({ 7.4, 16 }, { 7.4, -59 }, { -1, 0 }, 9);
		B.Row({ 11, -75 }, { 36, -75 }, { 0, 1 }, 4);
		B.Row({ 50, -75 }, { 86, -75 }, { 0, 1 }, 7);
		B.Row({ 14.5, -60 }, { 86, -60 }, { 0, -1 }, 12);
		M.AddSolid(Pos(-16, 8, -30), Size(1, 18, 110));
		M.AddSolid(Pos(15.5, 8, -18), Size(1, 18, 70));
		M.AddSolid(Pos(40, 8, -88), Size(120, 18, 1));
		M.AddSolid(Pos(54, 8, -51), Size(78, 18, 1));
		M.AddSolid(Pos(0, 8, 18), Size(34, 18, 1));
		for (const FVector2D& T : { FVector2D(-5.8, -8), FVector2D(5.8, -44), FVector2D(30, -73), FVector2D(62, -62) }) { B.Tree(T.X, T.Y); }
		for (const FVector2D& T : { FVector2D(5.8, 3), FVector2D(-5.8, -18), FVector2D(5.8, -52) }) { B.Stall(T.X, T.Y, Awnings[int32(FMath::Abs(T.Y)) % 5]); }
		B.Dashes(Pos(0, 0, 12), Pos(0, 0, -56));
		B.Dashes(Pos(10, 0, -67.5), Pos(88, 0, -67.5));
		B.Skyline(40, -40, 130);
		B.Monument(1, -81, 12, 8, 8, TEXT("e0b98a"), 3);
		B.Monument(43, -80.5, 10, 8, 4, TEXT("8d8078"), 1);
		for (int32 i = 0; i < 8; ++i)
		{
			const double s = i % 2 ? -1 : 1;
			B.Lamp(Pos(5.2 * s, 0, 6 - i * 8.5), FVector(0, -s, 0));
			B.Lamp(Pos(14 + i * 10.0, 0, -67.5 + 5.2 * s), FVector(s, 0, 0));
		}
		for (int32 s : { -1, 1 })  // low arch: fly under it
		{
			B.Wall(Pos(4.6 * s, 2.5, -24), Size(3, 5, 1.2), TEXT("a78b72"));
		}
		B.Wall(Pos(0, 5.9, -24), Size(12.2, 1.8, 1.2), TEXT("b1895e"));

		M.AddVehicle(ESBVehicle::Rickshaw, Pos(-2.2, 0, -33), SB::Yaw(0.2));
		M.AddVehicle(ESBVehicle::Gas, Pos(1.2, 0, -36), 0);
		M.AddGoons(Pos(-0.5, 0, -35), 5, 320);
		M.AddVehicle(ESBVehicle::Car, Pos(-1.5, 0, -64), SB::Yaw(0.6), B.AnyPaint());
		M.AddVehicle(ESBVehicle::Gas, Pos(2.5, 0, -66), 0);
		M.AddGoons(Pos(0, 0, -65), 5, 320);
		M.AddVehicle(ESBVehicle::Tempo, Pos(27, 0, -66), SB::Yaw(UE_HALF_PI), Hex(TEXT("6c9e87")));
		M.AddVehicle(ESBVehicle::Rickshaw, Pos(32, 0, -69), SB::Yaw(1.2));
		M.AddVehicle(ESBVehicle::Gas, Pos(24, 0, -70), 0);
		M.AddGoons(Pos(28, 0, -67.5), 7, 400);
		M.AddVehicle(ESBVehicle::Car, Pos(54, 0, -66), SB::Yaw(UE_HALF_PI), B.AnyPaint());
		M.AddVehicle(ESBVehicle::Car, Pos(59, 0, -69.5), SB::Yaw(UE_HALF_PI + 0.2), B.AnyPaint());
		M.AddVehicle(ESBVehicle::Gas, Pos(50, 0, -69), 0);
		M.AddGoons(Pos(55, 0, -67.5), 7, 420);
		M.AddVehicle(ESBVehicle::Tempo, Pos(76, 0, -68.5), SB::Yaw(UE_HALF_PI), Hex(TEXT("c82d24")));
		M.AddGoons(Pos(75, 0, -67.5), 5, 360);
		M.AddGate(Pos(92, 0, -67.5), SB::Yaw(-UE_HALF_PI));
		M.Hero->Place(Pos(0, 0.1, 10), 0);
	}

	void Airport(FBuilder& B)
	{
		ASBMission& M = B.M;
		M.bFinale = true;
		M.TimeLeft = 240;
		M.Missiles = 10;
		M.Quota = 0.8;
		B.Ground(0, -40, 150, 150, TEXT("7fa565"));
		B.Road(Pos(0, 0.02, -24), Size(112, 0.04, 88));
		for (int32 i = 0; i < 9; ++i)
		{
			B.Kit.Box(Pos(-40 + i * 10, 0.05, -22), Size(0.18, 0.02, 60), Hex(TEXT("ffd02e")));
		}
		for (int32 s : { -1, 1 })
		{
			M.AddSolid(Pos(56 * s, 8, -35), Size(1, 18, 120));
			B.Kit.Box(Pos(55 * s, 1.5, -32), Size(0.2, 3, 102), Hex(TEXT("5fb7e8")));
			for (double Z : { 2.0, -28.0, -58.0 })
			{
				B.Kit.Cyl(Pos(50 * s, 6.5, Z), 18, 1300, Hex(TEXT("5f6e87"))).Box(Pos(49.6 * s, 12.8, Z), Size(0.3, 0.6, 3.4), Hex(TEXT("eef6ff")));
			}
		}
		M.AddSolid(Pos(0, 8, 20), Size(114, 18, 1));
		M.AddSolid(Pos(0, 8, -82), Size(114, 18, 1));
		B.Kit.Box(Pos(0, 1.5, 19), Size(112, 3, 0.2), Hex(TEXT("5fb7e8")));
		B.Skyline(0, -40, 120);

		// Parked airliner, unbreakable
		const FVector P = Pos(-32, 0, -34);
		const FRotator R(0, SB::Yaw(0.5), 0);
		auto At = [&](double X, double Y, double Z) { return P + R.RotateVector(FVector(X, Y, Z)); };
		const FLinearColor White = Hex(TEXT("f4f6fa")), Orange = Hex(TEXT("ff7a2e"));
		B.Kit.Cyl(At(0, 0, 340), 180, 1800, White, (R.Quaternion() * FRotator(90, 0, 0).Quaternion()).Rotator()).Ball(At(900, 0, 340), FVector(360), White).Ball(At(-900, 0, 340), FVector(360), White);
		B.Kit.Box(At(-30, 0, 300), FVector(300, 2300, 24), White, R).Box(At(-930, 0, 620), FVector(220, 20, 420), Orange, R).Box(At(-950, 0, 420), FVector(150, 800, 16), White, R);
		for (double s : { -1.0, 1.0 })
		{
			B.Kit.Cyl(At(30, 460 * s, 210), 75, 280, Orange, (R.Quaternion() * FRotator(90, 0, 0).Quaternion()).Rotator()).Cyl(At(-100, 220 * s, 90), 50, 180, Hex(TEXT("2b2d4a")));
		}
		M.AddSolid(P + FVector(0, 0, 340), FVector(1500, 1200, 340));

		FSBBuildingStyle T;
		T.Wall = Hex(TEXT("f0e6d2"));
		T.Trim = Hex(TEXT("ff8a3d"));
		T.bGlass = true;
		T.bTiled = false;
		M.AddBuilding(Pos(-19, 0, -66), 0, FIntVector(5, 3, 2), T);
		M.AddBuilding(Pos(0, 0, -66), 0, FIntVector(7, 4, 2), T);
		M.AddBuilding(Pos(19, 0, -66), 0, FIntVector(5, 3, 2), T);
		M.AddBuilding(Pos(38, 0, -58), 0, FIntVector(1, 6, 1), T);

		M.AddBomb(Pos(0, 0, -50));
		for (const FVector2D& H : { FVector2D(-13, -54), FVector2D(-11, -55), FVector2D(-12, -52.5), FVector2D(13, -54), FVector2D(11, -55), FVector2D(12, -52.5) }) { M.AddHostage(Pos(H.X, 0, H.Y)); }
		M.AddVehicle(ESBVehicle::Cart, Pos(-3, 0, -14), SB::Yaw(0.4));
		M.AddVehicle(ESBVehicle::Cart, Pos(0, 0, -16), SB::Yaw(-0.2));
		M.AddVehicle(ESBVehicle::Car, Pos(3.5, 0, -15), SB::Yaw(1.3), Hex(TEXT("346ca9")));
		M.AddGoons(Pos(0, 0, -15), 6, 420);
		M.AddVehicle(ESBVehicle::Tanker, Pos(24, 0, -30), SB::Yaw(1.1), Hex(TEXT("c82d24")));
		M.AddVehicle(ESBVehicle::Cart, Pos(19, 0, -34), SB::Yaw(0.2));
		M.AddGoons(Pos(23, 0, -30), 7, 500);
		M.AddVehicle(ESBVehicle::Tempo, Pos(-22, 0, -22), SB::Yaw(0.8), Hex(TEXT("6c9e87")));
		M.AddVehicle(ESBVehicle::Cart, Pos(-18, 0, -25), SB::Yaw(1.0));
		M.AddVehicle(ESBVehicle::Gas, Pos(-25, 0, -26), 0);
		M.AddGoons(Pos(-22, 0, -24), 6, 440);
		M.AddVehicle(ESBVehicle::Car, Pos(38, 0, -50), SB::Yaw(0.4), Hex(TEXT("d9dde2")));
		M.AddGoons(Pos(37, 0, -50), 4, 300);
		M.AddGoons(Pos(0, 0, -40), 4, 300);
		M.AddVehicle(ESBVehicle::Cart, Pos(0.5, 0, -39.5), 0);
		for (const FVector2D& C : { FVector2D(-8, 4), FVector2D(8, 4), FVector2D(0, -2) }) { B.Wall(Pos(C.X, 0.6, C.Y), Size(4, 1.2, 0.8), TEXT("dd6e28")); }
		M.Hero->Place(Pos(0, 0.1, 12), 0);
	}
}

void SBLevels::Build(ASBMission& M)
{
	FBuilder B{ M, FRandomStream(100 + M.Level), FSBKit() };
	Light(M);
	switch (M.Level)
	{
	case 0: StreetOne(B); break;
	case 1: StreetTwo(B); break;
	default: Airport(B); break;
	}
	B.Kit.Build(&M, M.GetRootComponent());
}

#undef LOCTEXT_NAMESPACE
