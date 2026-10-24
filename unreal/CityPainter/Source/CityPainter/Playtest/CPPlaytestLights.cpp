// The milestone 6 street light playtest (case 1, round m6lights1): draws, with real mouse and key events (the player tool path),
// three residential streets in the open world and photographs them at the framings of the reference photos:
//   A (photo 103): a one-way residential street, straight 330 m, camera at the near end at 1.6 m looking along it;
//   B (photo 101): a two-way residential street (wider than the staggered minimum), camera at 1.6 m at one end;
//   C (photos 102 and 113): a T junction (side street onto a through street), camera in the side street at 1.6 m, and a corner view.
// Enabled with -CPPlaytestLights (adds the scenario after the road scenarios, which leave the world empty).
// Layout (sim metres east / north of the world centre): A at north +90, B at north -40, C through street at north -200.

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
	B.Wait(6);
}

void Orbit(FBuilder& B, double DistM, double Az, double Polar, double East, double North)
{
	B.Do(TEXT("back to orbit camera"), [](FC& C) { C.Pawn->ClearFreePose(); });
	B.View(DistM, Az, Polar, East, North);
}

void ScenarioLights(FBuilder& B)
{
	// Streets drawn with snap off (Shift) so the points land where aimed, from above at a distance that holds the whole street.
	B.View(640.0, 0.0, 0.2, 0.0, -50.0);
	B.Wait(10);
	B.Shot(TEXT("30_lt_00_empty"));
	B.Press(EKeys::One);   // residential

	// A: one-way (O), straight 330 m.
	B.Press(EKeys::O);
	B.ShiftDown();
	B.Click(-165, 90);
	B.Click(165, 90);
	B.Press(EKeys::Enter);
	B.Press(EKeys::O);   // back to two-way for the next streets
	B.CheckGraph(TEXT("lights A: one-way street drawn"), 2, 1, TEXT(""));

	// B: two-way, 200 m.
	B.Click(-100, -40);
	B.Click(100, -40);
	B.Press(EKeys::Enter);
	B.CheckGraph(TEXT("lights B: two-way street drawn"), 4, 2, TEXT(""));

	// C: through street, then the side street starting 90 m south of it... drawn from the side street's far end onto the through street (snap on).
	B.Click(-100, -200);
	B.Click(100, -200);
	B.Press(EKeys::Enter);
	B.Click(0, -110);
	B.ShiftUp();
	B.Pointer(0, -200);
	B.Click(0, -200);
	B.CheckGraph(TEXT("lights C: T junction drawn"), 8, 5, TEXT(""));
	B.Wait(30);   // the tiles of the lights layer arrive through change sets
	B.Do(TEXT("pointer away"), [](FC& C) { C.Input->MoveMouse(FVector2D(5, 5)); });

	// Overviews.
	B.View(700.0, 0.0, 0.2, 0.0, -50.0);
	B.Wait(20);
	B.Shot(TEXT("31_lt_overview_topdown"));
	B.View(260.0, 0.0, 0.2, 0.0, 90.0);
	B.Wait(10);
	B.Shot(TEXT("31_lt_A_topdown"));
	B.View(260.0, 0.0, 0.2, 0.0, -40.0);
	B.Wait(10);
	B.Shot(TEXT("31_lt_B_topdown"));
	B.View(200.0, 0.0, 0.2, 0.0, -160.0);
	B.Wait(10);
	B.Shot(TEXT("31_lt_C_topdown"));

	// Photo 103 framing: near end of A, 1.6 m, looking along the street (east), on the south footway.
	Eye(B, -172.0, 85.5, 90.0);
	B.Shot(TEXT("32_lt_A_photo103"));
	// Photo 101 framing: west end of B, on the kerb side, looking east.
	Eye(B, -106.0, -44.5, 90.0);
	B.Shot(TEXT("32_lt_B_photo101"));
	// Photos 102 / 113 framing: in the side street, looking south at the junction, and from the through street looking east past the mouth.
	Eye(B, 3.5, -115.0, 180.0);
	B.Shot(TEXT("32_lt_C_photo102_side"));
	Eye(B, -50.0, -204.5, 90.0);
	B.Shot(TEXT("32_lt_C_photo113_through"));
	Eye(B, 6.0, -190.0, 200.0, -2.0);
	B.Shot(TEXT("32_lt_C_corner"));
	// A column close up (photo 103 near column).
	Eye(B, -150.0, 84.0, 60.0, 8.0, 50.0);
	B.Shot(TEXT("32_lt_A_closeup"));
	Orbit(B, 90.0, 0.5, 1.2, -100.0, 90.0);
	B.Wait(6);
	B.Shot(TEXT("33_lt_A_oblique"));
	Orbit(B, 600.0, 0.0, 0.5, 0.0, -50.0);
}
}  // namespace

void AppendCPPlaytestLights(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	ScenarioLights(B);
}
