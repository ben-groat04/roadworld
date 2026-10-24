// The milestone 6 street light playtest (case 1, round m6lights1): draws, with real mouse and key events (the player tool path),
// three residential streets in the open world and photographs them at the framings of the reference photos:
//   A (photo 103): a one-way residential street, straight 330 m, camera at the near end at 1.6 m looking along it;
//   B (photo 101): a two-way residential street (wider than the staggered minimum), camera at 1.6 m at one end;
//   C (photos 102 and 113): a T junction (side street onto a through street), camera in the side street at 1.6 m, and a corner view.
// Enabled with -CPPlaytestLights (adds the scenario after the road scenarios, which leave the world empty).
// Layout (sim metres east / north of the world centre): A at north -90 (east 60..390), B at north +40 (east 0..200), C through street at north +240 (east -240..-40) with its side street to north +320. Sites chosen from the ground grid (CPGRID log lines): the straight line between the end heights deviates under 0.35 m, because earthworks are not wired yet and the road follows a straight profile.

#include "CPPlaytestRoads.h"

#include "CPPlaytestRoadSteps.h"

namespace
{
using namespace CPPlaytestRoadSteps;

constexpr double EyeM = 1.6;
constexpr double FovV = 50.0;   // the prototype camera's vertical field of view

/** Camera free pose: position in sim metres east / north of the world centre, eye height above the ground, yaw degrees clockwise from north. */
void Eye(FBuilder& B, double EastM, double NorthM, double YawFromNorthDeg, double PitchDeg = 0.0, double Fov = FovV)
{
	B.Do(TEXT("free camera pose"), [=](FC& C)
	{
		const FVector2D Centre = C.Sim->WorldBoundsCm().GetCenter();
		const double X = Centre.X + NorthM * 100.0, Y = Centre.Y + EastM * 100.0;
		C.Pawn->SetFreePose(FVector(X, Y, C.Sim->GroundZCm(X, Y) + EyeM * 100.0), FRotator(PitchDeg, YawFromNorthDeg, 0.0), Fov);
	});
	B.Wait(60);
}

void Orbit(FBuilder& B, double DistM, double Az, double Polar, double East, double North)
{
	B.Do(TEXT("back to orbit camera"), [](FC& C) { C.Pawn->ClearFreePose(); });
	B.View(DistM, Az, Polar, East, North);
}

/** Logs the ground height (sim metres east / north of the centre) on a grid, to pick a flat site: "CPPlaytest LIGHTS height". */
void LogHeights(FBuilder& B)
{
	B.Do(TEXT("log ground heights"), [](FC& C)
	{
		const FVector2D Centre = C.Sim->WorldBoundsCm().GetCenter();
		for (int32 N = 400; N >= -400; N -= 50)
		{
			FString Row;
			for (int32 E = -400; E <= 400; E += 50)
			{
				Row += FString::Printf(TEXT("%4.0f "), C.Sim->GroundZCm(Centre.X + N * 100.0, Centre.Y + E * 100.0) / 100.0);
			}
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest LIGHTS height north %4d: %s"), N, *Row);
		}
	});
}

/** Clicks a straight stroke with a point every StepM metres (the player follows the ground with extra points; the road profile is
 *  interpolated between points, and earthworks are not wired yet, so a long straight profile would be buried by the ground bumps). */
void Stroke(FBuilder& B, double E0, double N0, double E1, double N1, double StepM)
{
	const double Len = FMath::Sqrt(FMath::Square(E1 - E0) + FMath::Square(N1 - N0));
	const int32 Count = FMath::Max(1, FMath::RoundToInt(Len / StepM));
	for (int32 I = 0; I <= Count; ++I)
	{
		const double T = double(I) / Count;
		B.Click(E0 + (E1 - E0) * T, N0 + (N1 - N0) * T);
		B.Wait(3);
	}
}

void LogGrid(FBuilder& B)
{
	B.Do(TEXT("log ground grid"), [](FC& C)
	{
		const FVector2D Centre = C.Sim->WorldBoundsCm().GetCenter();
		for (int32 N = -400; N <= 400; N += 10)
		{
			FString Row;
			for (int32 E = -400; E <= 400; E += 10)
			{
				Row += FString::Printf(TEXT("%.2f "), C.Sim->GroundZCm(Centre.X + N * 100.0, Centre.Y + E * 100.0) / 100.0);
			}
			UE_LOG(LogCPGame, Display, TEXT("CPGRID %d %s"), N, *Row);
		}
	});
}

void ScenarioLights(FBuilder& B)
{
	LogGrid(B);
	// Streets drawn with snap off (Shift) so the points land where aimed. The site is the flat plateau (ground about -2 m) east and
	// north-east of the world centre; the height grid of LogHeights shows it (the hills west of it are not wired for earthworks yet).
	B.View(1000.0, 0.0, 0.2, 75.0, 115.0);
	B.Wait(90);
	B.Shot(TEXT("30_lt_00_empty"));
	B.Press(EKeys::One);   // residential
	B.Wait(5);

	// A (photo 103): one-way (O), straight 330 m, west to east.
	B.Press(EKeys::O);
	B.ShiftDown();
	B.Wait(4);
	B.View(420.0, 0.0, 0.2, 225.0, -90.0);
	B.Wait(30);
	Stroke(B, 60, -90, 390, -90, 55);
	B.Press(EKeys::Enter);
	B.Wait(4);
	B.Press(EKeys::O);   // back to two-way for the next streets
	B.CheckGraph(TEXT("lights A: one-way street drawn"), 2, 1, TEXT(""));

	// B (photo 101): two-way, 200 m.
	B.View(300.0, 0.0, 0.2, 100.0, 40.0);
	B.Wait(30);
	Stroke(B, 0, 40, 200, 40, 50);
	B.Press(EKeys::Enter);
	B.Wait(4);
	B.CheckGraph(TEXT("lights B: two-way street drawn"), 4, 2, TEXT(""));

	// C (photos 102, 113): through street, then the side street from its far end onto the through street (snap on: a T).
	B.View(300.0, 0.0, 0.2, -140.0, 280.0);
	B.Wait(30);
	Stroke(B, -240, 240, -40, 240, 50);
	B.Press(EKeys::Enter);
	B.Wait(4);
	Stroke(B, -140, 320, -140, 265, 27.5);
	B.ShiftUp();
	B.Pointer(-140, 240);
	B.Click(-140, 240);
	B.CheckGraph(TEXT("lights C: T junction drawn"), 8, 5, TEXT(""));
	B.Wait(400);   // the tiles of the lights layer arrive through change sets
	B.Do(TEXT("pointer away"), [](FC& C) { C.Input->MoveMouse(FVector2D(5, 5)); });

	// Overviews.
	B.View(1000.0, 0.0, 0.2, 75.0, 115.0);
	B.Wait(90);
	B.Shot(TEXT("31_lt_overview_topdown"));
	B.View(260.0, 0.0, 0.2, 225.0, -90.0);
	B.Wait(90);
	B.Shot(TEXT("31_lt_A_topdown"));
	B.View(220.0, 0.0, 0.2, 100.0, 40.0);
	B.Wait(90);
	B.Shot(TEXT("31_lt_B_topdown"));
	B.View(200.0, 0.0, 0.2, -140.0, 280.0);
	B.Wait(90);
	B.Shot(TEXT("31_lt_C_topdown"));

	// Photo 103 framing: near end of A, 1.6 m, looking along the street (east), on the footway beside it.
	Eye(B, 53.0, -94.5, 90.0);
	B.Shot(TEXT("32_lt_A_photo103"));
	// Photo 101 framing: west end of B, on the kerb side, looking east.
	Eye(B, -7.0, 35.5, 90.0);
	B.Shot(TEXT("32_lt_B_photo101"));
	// Photos 102 / 113 framing: in the side street, looking south at the junction, and from the through street looking east past the mouth.
	Eye(B, -136.5, 310.0, 180.0);
	B.Shot(TEXT("32_lt_C_photo102_side"));
	Eye(B, -200.0, 235.5, 90.0);
	B.Shot(TEXT("32_lt_C_photo113_through"));
	Eye(B, -134.0, 265.0, 200.0, -2.0);
	B.Shot(TEXT("32_lt_C_corner"));
	// A column close up (photo 103 near column).
	Eye(B, 90.0, -92.0, 60.0, 8.0, 50.0);
	B.Shot(TEXT("32_lt_A_closeup"));
	Orbit(B, 90.0, 0.5, 1.2, 100.0, -90.0);
	B.Wait(60);
	B.Shot(TEXT("33_lt_A_oblique"));
	Orbit(B, 600.0, 0.0, 0.5, 75.0, 115.0);
}
}  // namespace

void AppendCPPlaytestLights(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	ScenarioLights(B);
}
