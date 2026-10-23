// The milestone 2 "every state" playtest: draws, with real mouse and key events, the states the prototype screenshots
// show (docs/progress/2026-10-11-prototype-ui/02..28) and takes one picture of each at a prototype-like oblique
// framing, so each can be set beside its prototype screenshot. Each state logs the tool HUD text
// ("CPPlaytest M2 HUD [label]: ...") and, since m2fix, ASSERTS the words the prototype screenshot shows (snap word, header,
// refusal and advisory texts, readout lines, ghost colour), so a wrong state fails instead of waiting for a human to read a picture.
//
// Layout (sim metres east / north of the world centre): the states are drawn on the flat valley floor south-east of the
// centre (about (380, -170), ground within +-3 m over 300 m; chosen from a terrain survey, see docs/progress/m2fix).
// R0 is an arched road (-100,0) (0,12) (100,0) relative to that spot; the other strokes are drawn south of it (north is up in the
// pictures). Three "natural terrain" states follow on the real hills, valley and scarp (the prototype's 16, 17 and a slope road).

#include "CPPlaytestRoads.h"

#include "CPPlaytestRoadSteps.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
using namespace CPPlaytestRoadSteps;

constexpr double Dist = 340.0;      // metres, the prototype's mid-stroke screenshots are about this wide
constexpr double Polar = 0.95;      // radians from straight down (the prototype's start view)
const TCHAR CrossCh = 0x2715, WarnCh = 0x26A0;   // the prototype's error and advisory glyphs
const FString Cross = FString(1, &CrossCh) + TEXT(" ");
const FString Warn = FString(1, &WarnCh) + TEXT(" ");
constexpr double Ox = 380.0, Oy = -170.0;   // origin of the flat-valley layout, sim metres from the world centre

void Cl(FBuilder& B, double E, double N) { B.Click(E + Ox, N + Oy); }
void Pt(FBuilder& B, double E, double N) { B.Pointer(E + Ox, N + Oy); }
void ViewHere(FBuilder& B, double D, double Az, double Pol, double E, double N) { B.View(D, Az, Pol, E + Ox, N + Oy); }

/** One state: pointer position, a settle, a log of the HUD, the words and ghost it must show, a picture. */
void State(FBuilder& B, const FString& Name, double E, double N, TArray<FString> Contains, TArray<FString> Absent = {})
{
	Pt(B, E, N);
	B.Wait(4);
	B.LogHud(Name);
	B.AssertHud(Name, Contains, Absent);
	B.Shot(FString::Printf(TEXT("20_st_%s"), *Name));
}

void StateHere(FBuilder& B, const FString& Name, TArray<FString> Contains, TArray<FString> Absent = {})
{
	B.Wait(4);
	B.LogHud(Name);
	B.AssertHud(Name, Contains, Absent);
	B.Shot(FString::Printf(TEXT("20_st_%s"), *Name));
}

void ScenarioStates(FBuilder& B)
{
	const FString Resi = TEXT("DRAW · Residential street");
	ViewHere(B, Dist, 0.0, Polar, 0.0, -80.0);

	// 02 idle: the pointer is over the sky or the HUD, not over the ground (viewport top edge).
	B.PointerFraction(0.5, 0.0);
	StateHere(B, TEXT("s02_idle"), {Resi});

	// 03 hover, free.
	State(B, TEXT("s03_hover_free"), 0, -45, {Resi, TEXT("snap: free")}, {TEXT("span")});
	B.AssertGhost(TEXT("s03: no ghost before the first click"), false, false);

	// R0, the road the snap states point at: arched, three points, Shift held so the points land where aimed.
	B.ShiftDown();
	Cl(B, -100, 0);
	Cl(B, 0, 12);
	Cl(B, 100, 0);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("states: R0 drawn"), 2, 1, TEXT(""));
	B.CheckEdgeEnds(TEXT("states: R0 control points are the clicked ends"), -100 + Ox, 0 + Oy, 100 + Ox, 0 + Oy);
	B.CheckRoadMesh(TEXT("states: R0 road surface and markings are drawn"), true);
	B.CheckUndoDepth(TEXT("states: R0 is one command"), 1);
	B.AssertRoadsOnGround(TEXT("states: R0 (arched, over the flat valley floor)"));

	// 05 / 06 / 07 / 08 / 09: the snap kinds with no stroke open.
	State(B, TEXT("s05_snap_end"), 100, 0, {TEXT("snap: end")});
	State(B, TEXT("s06_snap_road"), 0, 12, {TEXT("snap: road")});
	State(B, TEXT("s07_snap_extension_guide"), 140, -6, {TEXT("snap: guide")});
	State(B, TEXT("s08_snap_offset_guide"), 0, 40, {TEXT("snap: guide")});
	State(B, TEXT("s08b_snap_offset_guide_other"), -45, 50, {TEXT("snap: guide")});
	State(B, TEXT("s09_hover_free_second"), 0, 95, {TEXT("snap: free")});

	// 04 / 10 / 11: a stroke with the angle and length snap, then with Shift (snap off).
	Cl(B, -70, -80);
	Cl(B, -30, -55);
	State(B, TEXT("s04_midstroke"), 30, -45, {Resi, TEXT("snap: angle"), TEXT("span"), TEXT("bearing"), TEXT("R at cursor"), TEXT("min R"), TEXT("grade"), TEXT("max"), TEXT("total")});
	B.AssertGhost(TEXT("s04: white ghost along the stroke"), true, false);
	B.CheckGrades(TEXT("s04_midstroke"));
	B.Press(EKeys::Escape);
	Cl(B, -50, -90);
	State(B, TEXT("s10_snap_angle_length"), 0, -75, {TEXT("snap: angle"), TEXT("span"), TEXT("grade")});
	B.CheckGrades(TEXT("s10_snap_angle_length"));
	B.ShiftDown();
	State(B, TEXT("s11_shift_snap_off"), -2, -77, {TEXT("snap off"), TEXT("snap: free")});
	// 12 min span: the cursor within 4 m of the only point, Shift held (so no snap to the length grid).
	B.ShiftUp();
	B.Press(EKeys::Escape);
	B.ShiftDown();
	ViewHere(B, 40.0, 0.0, Polar, 60.0, -100.0);
	Cl(B, 60, -100);
	State(B, TEXT("s12_error_min_span"), 62.5, -100.0, {Cross + TEXT("segment shorter than 4 m"), TEXT("snap: free")}, {TEXT("span "), TEXT("bearing")});
	B.AssertGhost(TEXT("s12: no ghost under a min-span error"), false, false);
	ViewHere(B, Dist, 0.0, Polar, 0.0, -80.0);
	B.Press(EKeys::Escape);
	// 13 too tight: two points 10 m apart and a hairpin back.
	Cl(B, 50, -130);
	Cl(B, 60, -130);
	State(B, TEXT("s13_error_too_tight"), 60, -121, {TEXT("too tight"), TEXT("edge folds"), TEXT("below comfortable")});
	B.AssertGhost(TEXT("s13: the ghost turns red on an error"), true, true);
	B.Press(EKeys::Escape);
	B.ShiftUp();

	// 14 radius advisory (B road): a bend tighter than comfortable.
	B.Press(EKeys::Two);
	Cl(B, -80, -150);
	Cl(B, -40, -130);
	State(B, TEXT("s14_advisory_radius"), -30, -100, {TEXT("B road / main road"), Warn + TEXT("radius"), TEXT("below comfortable 180 m for B road / main road")});
	B.AssertGhost(TEXT("s14: advisories leave the ghost white"), true, false);
	B.Press(EKeys::Escape);
	B.Press(EKeys::One);

	// 15 grade advisory: residential street, raised 10 m over 40 m (Shift+PgUp = 5 m steps).
	B.ShiftDown();
	Cl(B, 100, -130);
	B.Press(EKeys::PageUp);
	B.Press(EKeys::PageUp);
	State(B, TEXT("s15_advisory_grade"), 100, -90, {TEXT("(+10 m)"), TEXT("above advisory 10%")});
	B.CheckGrades(TEXT("s15_advisory_grade"));
	B.Press(EKeys::Escape);
	// 16 bridge: the cursor 25 m above the ground.
	Cl(B, -120, -140);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	State(B, TEXT("s16_advisory_bridge"), -30, -140, {TEXT("(+25 m)"), TEXT("fill over 12 m wall cap: becomes a bridge")});
	B.CheckGrades(TEXT("s16_advisory_bridge"));
	B.Press(EKeys::Escape);
	// 17 tunnel: the cursor 25 m below the ground.
	Cl(B, -120, -150);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageDown); }
	State(B, TEXT("s17_advisory_tunnel"), -30, -150, {TEXT("(-25 m)"), TEXT("cut over 12 m wall cap: becomes a tunnel")});
	B.CheckGrades(TEXT("s17_advisory_tunnel"));
	B.Press(EKeys::Escape);
	B.ShiftUp();

	// 18 / 19 / 20 / 21 / 22: road types and one-way. The same two clicks for each, with the pointer on the third spot.
	auto TypeStroke = [&B](const FKey& Type, const FString& Name, bool bOneWay, TArray<FString> Contains, TArray<FString> Absent)
	{
		B.Press(Type);
		if (bOneWay) { B.Press(EKeys::O); }
		Cl(B, -90, -150);
		Cl(B, -50, -135);
		State(B, Name, 0, -105, Contains, Absent);
		B.CheckGrades(Name);
		B.Press(EKeys::Escape);
		if (bOneWay) { B.Press(EKeys::O); }
	};
	TypeStroke(EKeys::Three, TEXT("s18_type3_dual_ghost"), false, {TEXT("DRAW · A road / dual c'way"), TEXT("snap: angle"), TEXT("below comfortable 720 m for A road / dual c'way")}, {TEXT("single carriageway"), TEXT("one-way")});
	TypeStroke(EKeys::Four, TEXT("s19_type4_motorway_ghost"), false, {TEXT("DRAW · Motorway"), TEXT("below comfortable 1020 m for Motorway")}, {TEXT("one-way")});
	TypeStroke(EKeys::Three, TEXT("s20_type3_single_carriageway_O"), true, {TEXT("A road / dual c'way · single carriageway")}, {TEXT("one-way")});
	TypeStroke(EKeys::One, TEXT("s21_type1_oneway"), true, {TEXT("Residential street · one-way")}, {TEXT("single carriageway")});
	TypeStroke(EKeys::Two, TEXT("s22_type2_b_road_ghost"), false, {TEXT("DRAW · B road / main road"), TEXT("below comfortable 180 m for B road / main road")}, {TEXT("one-way")});
	B.Press(EKeys::One);

	// 26 three points: two clicks and the pointer on the third spot (ghost to the cursor, readouts), then the third click and Enter. 27 finished.
	B.ShiftDown();
	Cl(B, -100, -165);
	Cl(B, 0, -165);
	B.ShiftUp();
	State(B, TEXT("s26_stroke_3pts_before_finish"), 100, -165, {Resi, TEXT("span"), TEXT("bearing"), TEXT("grade"), TEXT("total")}, {TEXT("segment shorter")});
	B.AssertCue(TEXT("s26: the cue says how to finish"), TEXT("Enter or right-click"));
	B.CheckGrades(TEXT("s26_stroke_3pts_before_finish"));
	B.ShiftDown();
	Cl(B, 100, -165);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("states: second road finished"), 4, 2, TEXT(""));
	B.CheckEdgeEnds(TEXT("states: second road ends are the first and last clicks"), -100 + Ox, -165 + Oy, 100 + Ox, -165 + Oy);
	B.CheckUndoDepth(TEXT("states: two commands"), 2);
	B.AssertRoadsOnGround(TEXT("states: R0 and the second road"));
	State(B, TEXT("s27_finished_road_idle"), 100, -165, {TEXT("snap: end")});
	ViewHere(B, 130.0, 0.0, 0.2, 0.0, -165.0);
	StateHere(B, TEXT("s27b_finished_topdown"), {Resi});
	ViewHere(B, 90.0, 0.5, 1.2, 60.0, -165.0);
	StateHere(B, TEXT("s27c_finished_low_oblique"), {Resi});
	ViewHere(B, Dist, 0.0, Polar, 0.0, -80.0);

	// 28 crossing refused: a street across R0 whose height differs by a few metres where they cross (Shift+PgUp: +5 m).
	// The ghost turns red and the text appears while hovering (as prototype 28); a click there is refused and adds no point.
	B.ShiftDown();
	Cl(B, -20, -40);
	B.Press(EKeys::PageUp);
	Pt(B, -20, 60);
	B.Wait(4);
	B.LogHud(TEXT("s28_error_crossing_too_close"));
	B.AssertHud(TEXT("s28_error_crossing_too_close"), {Cross + TEXT("crossing too close vertically"), TEXT("raise/lower to junction or clear")});
	B.AssertGhost(TEXT("s28: the refused crossing shows the red ghost ribbon"), true, true);
	B.Shot(TEXT("20_st_s28_error_crossing_too_close"));
	B.Click(-20 + Ox, 60 + Oy);
	B.Wait(4);
	B.AssertHud(TEXT("s28 after the refused click: the reason stays on screen"), {TEXT("crossing too close vertically")});
	B.AssertGhost(TEXT("s28 after the refused click: the ghost stays red"), true, true);
	B.AssertHudCount(TEXT("s28 after the refused click: the reason is printed once"), TEXT("crossing too close vertically"), 1);
	B.CheckStrokePoints(TEXT("s28: the refused click added no point"), 1);
	B.CheckGraph(TEXT("s28: the refused crossing built nothing"), 4, 2, TEXT(""));
	B.Shot(TEXT("20_st_s28b_after_refused_click"));
	B.Press(EKeys::Escape);
	B.CheckStrokePoints(TEXT("s28: Esc cancels the refused stroke"), 0);
	B.ShiftUp();

	// ---- natural terrain (survey: docs/progress/m2fix/INDEX.md). The ghost has to be seen THROUGH hills: its material has depth test off.
	B.ShiftDown();
	B.LowSun(true);   // review pictures only: a low raking sun so the relief reads (the sandbox sun is high)
	// n1: a road from the plateau across the valley: the profile is far above the valley floor -> bridge advisory (the prototype's 16 over water; this world has no water).
	B.View(1100.0, 0.0, Polar, 100.0, -100.0);
	B.Click(-250, -100);
	B.Pointer(450, -100);
	B.Wait(4);
	B.LogHud(TEXT("n1_bridge_over_valley"));
	B.AssertHud(TEXT("n1_bridge_over_valley"), {TEXT("fill over 12 m wall cap: becomes a bridge"), TEXT("span")});
	B.AssertGhost(TEXT("n1: ghost over the valley"), true, false);
	B.AssertGhostVsGround(TEXT("n1: the bridge ghost runs above the valley floor"), true, false);
	B.CheckGrades(TEXT("n1_bridge_over_valley"));
	B.Shot(TEXT("20_st_n1_bridge_over_valley"));
	B.View(520.0, 0.35, 1.15, 100.0, -100.0);
	B.Pointer(450, -100);
	B.Wait(4);
	B.Shot(TEXT("20_st_n1b_bridge_over_valley_low"));
	B.Press(EKeys::Escape);
	// n2: a road through a spur: the profile is far BELOW the hilltop -> the ghost runs under the hill and must still be visible.
	B.View(330.0, 0.0, Polar, -40.0, -240.0);
	B.Click(-100, -300);
	B.Pointer(20, -180);
	B.Wait(4);
	B.LogHud(TEXT("n2_tunnel_under_hill"));
	B.AssertHud(TEXT("n2_tunnel_under_hill"), {TEXT("cut over 12 m wall cap: becomes a tunnel")});
	B.AssertGhost(TEXT("n2: ghost under the hill"), true, false);
	B.AssertGhostDepthTestOff();
	B.CheckGrades(TEXT("n2_tunnel_under_hill"));
	B.AssertGhostVsGround(TEXT("n2: the tunnel ghost runs under the hill (and is drawn through it)"), false, true);
	B.Shot(TEXT("20_st_n2_tunnel_under_hill"));
	B.View(180.0, 0.9, 1.25, -40.0, -240.0);
	B.Wait(4);
	B.Shot(TEXT("20_st_n2b_tunnel_under_hill_low"));
	B.Press(EKeys::Escape);
	// n3: a finished 4-point road down the scarp: surface and markings exist, ends are the clicked points.
	B.View(330.0, 0.0, 1.0, -150.0, 0.0);
	B.Click(-300, 0);
	B.Click(-200, 0);
	B.Click(-100, 0);
	B.Click(0, 0);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("n3: road over the scarp"), 6, 3, TEXT(""));
	B.CheckEdgeEnds(TEXT("n3: scarp road ends are the clicked ends"), -300, 0, 0, 0);
	B.CheckRoadMesh(TEXT("n3: road surface and markings exist on the slope"), true);
	B.AssertRoadsOnGround(TEXT("n3: all three roads, one of them down the scarp"));
	B.Pointer(-150, 40);
	B.DumpGroundDiffMap(TEXT("diffmap_n3_scarp_mid"), -150, 0, 40);
	B.DumpGroundDiffMap(TEXT("diffmap_n3_scarp_end_west"), -300, 0, 30);
	StateHere(B, TEXT("n3_road_on_scarp"), {Resi});
	B.View(150.0, 0.7, 1.3, -150.0, 0.0);
	StateHere(B, TEXT("n3b_road_on_scarp_low"), {Resi});
	B.LowSun(false);
}

void ScenarioUndoAll(FBuilder& B)
{
	// Back to the empty world for the counted scenarios that follow: exactly the three roads of the states (R0, the second road, the scarp road).
	B.CheckUndoDepth(TEXT("states: three roads on the undo stack"), 3);
	for (int32 I = 0; I < 3; ++I)
	{
		B.Chord(EKeys::LeftControl, EKeys::Z);
	}
	B.CheckUndoDepth(TEXT("states: exactly 3 undos empty the stack"), 0);
	B.CheckGraph(TEXT("states: everything undone"), 0, 0, TEXT(""));
}

// ---- shallow-angle crossings (m2fix2). A street crosses R0 at 15, 20 and 28 degrees. The cursor height is tuned (through the tool session, as
// PgUp/PgDn would, in fractions of a metre) so the height difference where the two cross is a chosen number; the expectation is computed by hand
// from the live preview (the stroke's two points, the cursor, R0's centreline): a crossing under 1.0 m is joined (no error, white ghost, a junction when
// finished), from 1.0 to 5.3 m it is refused (red ghost, the reason with the same metres on screen, nothing built).
struct FCrossProbe
{
	bool bFound = false;
	double Dz = 0;       // metres between the stroke and R0 where they cross in plan
	double T = 0;        // fraction along the stroke segment
	double ZStart = 0, ZCursor = 0, ZR0 = 0;
};

FCrossProbe ProbeCrossing(FC& C)
{
	FCrossProbe P;
	const FCPToolFeedback* F = C.PC->GetToolFeedback();
	const FCPSimWorld* Sim = C.Sim->GetSim();
	if (!F || !F->bHasPreview || F->Preview.ClickedCm.Num() < 1 || Sim->EdgeSummaries().empty())
	{
		return P;
	}
	const FVector S = F->Preview.ClickedCm.Last(), E = F->Preview.CursorCm;   // UE cm: X = north, Y = east
	const double Ax = S.Y / 100.0, Ay = S.X / 100.0, Bx = E.Y / 100.0, By = E.X / 100.0;
	P.ZStart = S.Z / 100.0;
	P.ZCursor = E.Z / 100.0;
	const std::vector<CPFrame::FD3> R0 = Sim->EdgeCentreline(Sim->EdgeSummaries()[0].Id, 2.0);
	for (size_t K = 1; K < R0.size(); ++K)
	{
		const double Cx = R0[K - 1].X, Cy = R0[K - 1].Y, Dx = R0[K].X, Dy = R0[K].Y;
		const double Den = (Bx - Ax) * (Dy - Cy) - (By - Ay) * (Dx - Cx);
		if (FMath::Abs(Den) < 1e-12) { continue; }
		const double T = ((Cx - Ax) * (Dy - Cy) - (Cy - Ay) * (Dx - Cx)) / Den, U = ((Cx - Ax) * (By - Ay) - (Cy - Ay) * (Bx - Ax)) / Den;
		if (T > 0.0 && T < 1.0 && U >= 0.0 && U <= 1.0)
		{
			P.bFound = true;
			P.T = T;
			P.ZR0 = R0[K - 1].Z + (R0[K].Z - R0[K - 1].Z) * U;
			P.Dz = FMath::Abs(P.ZStart + T * (P.ZCursor - P.ZStart) - P.ZR0);
			return P;
		}
	}
	return P;
}

void ShallowCase(FBuilder& B, const FString& Name, double AngleDeg, double DzTarget, bool bExpectRefused)
{
	// The crossing point on R0 is near (15, 11.7) (R0 arches y = 12 - 0.0012 x^2); R0's tangent there is about -2 degrees.
	const double Phi = FMath::DegreesToRadians(AngleDeg - 2.0);
	const double Cx0 = 15.0, Cy0 = 11.7;
	const double SE = Cx0 - 70.0 * FMath::Cos(Phi), SN = Cy0 - 70.0 * FMath::Sin(Phi);
	const double EE = Cx0 + 55.0 * FMath::Cos(Phi), EN = Cy0 + 55.0 * FMath::Sin(Phi);
	ViewHere(B, 190.0, 0.0, Polar, 8.0, 5.0);
	Cl(B, SE, SN);
	Pt(B, EE, EN);
	// Two passes: the second removes what the first left (the preview follows the session on the next tick).
	for (int32 Pass = 1; Pass <= 2; ++Pass)
	{
	B.Do(TEXT("tune the cursor height"), [=](FC& C)
	{
		const FCrossProbe P = ProbeCrossing(C);
		if (!P.bFound || P.T < 0.2) { C.Results->AddCheck(Name + TEXT(": the stroke crosses R0 (pass ") + FString::FromInt(Pass) + TEXT(")"), TEXT("a plan crossing"), TEXT("none found"), false); return; }
		// Stroke height at the crossing = start + T * (cursor - start): shift the cursor by Delta so it is DzTarget above R0 there.
		const double Delta = (P.ZR0 + DzTarget - (P.ZStart + P.T * (P.ZCursor - P.ZStart))) / P.T;
		C.Sim->GetSim()->ToolSession()->AdjustHeight(Delta);
		C.Input->MoveMouse(C.Input->Pointer() + FVector2D(Pass == 1 ? 1.0 : -1.0, 0.0));   // the preview is recomputed when the pointer moves (not when the session changes under it)
		UE_LOG(LogCPGame, Display, TEXT("CPPlaytest SHALLOW [%s]: crossing at t=%.2f, R0 z %.2f, stroke z %.2f -> cursor shifted %+.2f m for a %.1f m difference"), *Name, P.T, P.ZR0, P.ZStart + P.T * (P.ZCursor - P.ZStart), Delta, DzTarget);
	});
	B.Wait(5);
	}

	B.Do(TEXT("check the crossing verdict"), [=](FC& C)
	{
		const FCrossProbe P = ProbeCrossing(C);
		const FString Hud = C.PC->GetToolHudText();
		const bool bRefused = Hud.Contains(TEXT("crossing too close vertically"));
		FString Observed = FString::Printf(TEXT("hand-computed difference %.2f m at t=%.2f (start z %.2f, cursor z %.2f, R0 z %.2f; join below 1.0, refuse below 5.3); HUD %s"), P.Dz, P.T, P.ZStart, P.ZCursor, P.ZR0, bRefused ? TEXT("refuses the crossing") : TEXT("shows no crossing error"));
		bool bOk = P.bFound && bRefused == bExpectRefused;
		if (bRefused)
		{
			// "crossing too close vertically (X.X m)": the printed metres are the hand-computed difference to 0.15 m.
			const int32 At = Hud.Find(TEXT("vertically ("));
			double Printed = -1;
			if (At != INDEX_NONE) { Printed = FCString::Atod(*Hud.Mid(At + 12)); }
			bOk = bOk && FMath::Abs(Printed - P.Dz) < 0.15;
			Observed += FString::Printf(TEXT(", printed %.1f m"), Printed);
		}
		C.Results->AddCheck(Name + TEXT(": the HUD verdict matches the hand computation"), bExpectRefused ? TEXT("refused, with the metres the hand computation gives") : TEXT("joined: no crossing error"), Observed, bOk);
	});
	B.AssertGhost(Name + TEXT(": ghost colour follows the verdict"), true, bExpectRefused);
	B.Shot(FString::Printf(TEXT("20_st_%s"), *Name));
}

void ScenarioShallowCrossing(FBuilder& B)
{
	ViewHere(B, 260.0, 0.0, Polar, 0.0, 0.0);
	B.ShiftDown();
	Cl(B, -100, 0);
	Cl(B, 0, 12);
	Cl(B, 100, 0);
	B.Press(EKeys::Enter);
	B.CheckGraph(TEXT("shallow: R0 drawn"), 2, 1, TEXT(""));
	// Refused at 15 and 28 degrees, 1.5 m apart vertically: red ghost, the reason, nothing built, the click adds no point.
	for (const double Angle : {15.0, 28.0})
	{
		const FString Name = FString::Printf(TEXT("s29_shallow_%.0fdeg_refused"), Angle);
		ShallowCase(B, Name, Angle, 1.5, true);
		B.AssertHudCount(Name + TEXT(": the reason is printed once"), TEXT("crossing too close vertically"), 1);
		B.Do(TEXT("click the cursor point"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, true); });
		B.Wait(1);
		B.Do(TEXT("button up"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, false); });
		B.Wait(4);
		B.CheckStrokePoints(Name + TEXT(": the refused click adds no point"), 1);
		B.CheckGraph(Name + TEXT(": nothing built"), 2, 1, TEXT(""));
		B.CheckUndoDepth(Name + TEXT(": R0 only"), 1);
		B.Do(TEXT("reset the height offset"), [](FC& C) { FCPToolSession* S = C.Sim->GetSim()->ToolSession(); S->AdjustHeight(-S->HeightOffsetM()); });
		B.Press(EKeys::Escape);
	}
	// Joined at 20 degrees, same height (0.3 m): no error, white ghost; finishing makes a junction (R0 and the new road each split in two).
	ShallowCase(B, TEXT("s30_shallow_20deg_joined"), 20.0, 0.3, false);
	B.Do(TEXT("click the cursor point"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, true); });
	B.Wait(1);
	B.Do(TEXT("button up"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, false); });
	B.Wait(4);
	B.CheckStrokePoints(TEXT("s30: the joined crossing accepts the second point"), 2);
	B.Press(EKeys::Enter);
	B.CheckGraph(TEXT("s30: finishing makes a junction (5 nodes, 4 edges)"), 5, 4, TEXT(""));
	B.AssertRoadsOnGround(TEXT("s30: R0 and the street through the junction"));
	ViewHere(B, 120.0, 0.0, 0.95, 15.0, 11.7);
	StateHere(B, TEXT("s30b_shallow_junction"), {TEXT("DRAW")});
	B.Do(TEXT("reset the height offset"), [](FC& C) { FCPToolSession* S = C.Sim->GetSim()->ToolSession(); S->AdjustHeight(-S->HeightOffsetM()); });
	B.ShiftUp();
	// Back to the empty world for the counted scenarios that follow.
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckUndoDepth(TEXT("shallow: two undos empty the stack"), 0);
	B.CheckGraph(TEXT("shallow: everything undone"), 0, 0, TEXT(""));
}

// A long road over gentle relief (m2fix2): 500 m east along n = 650 where the natural ground climbs from 3.5 m to 16 m at grades up to 6.8%
// (chosen from the 25 m terrain survey, docs/progress/m2fix/terrain_survey.txt). The terrain must meet the carriageway along the whole
// length (cuts and fills graded), checked as numbers by AssertRoadsOnGround, and pictured top-down and from the driver's seat.
void ScenarioRelief(FBuilder& B)
{
	B.ShiftDown();
	B.View(560.0, 0.0, 0.5, 100.0, 650.0);
	B.Click(-150, 650);
	B.Click(50, 650);
	B.Click(200, 650);
	B.Click(350, 650);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("relief: a 500 m road drawn"), 2, 1, TEXT(""));
	B.AssertRoadsOnGround(TEXT("relief: 500 m over gentle relief (grades to 6.8%)"), 200);
	B.AssertRegrade(TEXT("relief: 500 m road drawn"), 1, 8);
	B.LowSun(true);
	B.Pointer(300, 700);
	B.AssertPickOnRenderedGround(TEXT("relief: pointer beside the road"), 300, 700);
	B.DumpGroundDiffMap(TEXT("diffmap_s31_relief_west_end"), -140, 650, 30);
	StateHere(B, TEXT("s31_relief_topdown"), {TEXT("DRAW")});
	B.View(110.0, 1.5708, 1.36, -120.0, 650.0);
	B.Pointer(-100, 700);
	StateHere(B, TEXT("s31b_relief_drivers_eye"), {TEXT("DRAW")});
	B.View(260.0, 0.6, 1.2, 100.0, 650.0);
	B.Pointer(100, 700);
	StateHere(B, TEXT("s31c_relief_oblique"), {TEXT("DRAW")});
	B.LowSun(false);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckUndoDepth(TEXT("relief: the road is undone"), 0);
	B.AssertRegrade(TEXT("relief: undo of the 500 m road"), 1, 8);
	B.AssertGroundNatural(TEXT("relief: road undone"), {FVector2D(-150, 650), FVector2D(50, 650), FVector2D(200, 650), FVector2D(350, 650), FVector2D(100, 640)});
	B.CheckGraph(TEXT("relief: empty again"), 0, 0, TEXT(""));
}

void ScenarioSurvey(FBuilder& B)
{
	// -CPPlaytestSurvey: logs the terrain height on a 25 m grid (sim metres, east across, north down) so scenario coordinates are chosen from numbers.
	B.Do(TEXT("terrain survey"), [](FC& C)
	{
		for (int32 N = 1000; N >= -1000; N -= 25)
		{
			FString Row;
			for (int32 E = -1000; E <= 1000; E += 25)
			{
				Row += FString::Printf(TEXT("%d "), FMath::RoundToInt(C.Sim->GroundZCm(N * 100.0, E * 100.0) / 10.0));
			}
			UE_LOG(LogCPGame, Display, TEXT("SURVEY n=%d: %s"), N, *Row);
		}
	});
}
}  // namespace

void AppendCPPlaytestRoadStates(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	if (FParse::Param(FCommandLine::Get(), TEXT("CPPlaytestSurvey"))) { ScenarioSurvey(B); return; }
	ScenarioStates(B);
	ScenarioUndoAll(B);
	ScenarioShallowCrossing(B);
	ScenarioRelief(B);
	B.AssertAllRegrades(TEXT("states run"));
}
