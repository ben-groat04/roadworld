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
const TCHAR CrossCh = 0x2715, WarnCh = 0x25B2;   // the prototype's error and advisory glyphs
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
	// n1: a road from the plateau across the valley: the profile is far above the valley floor -> bridge advisory (the prototype's 16 over water; this world has no water).
	B.View(1100.0, 0.0, Polar, 100.0, -100.0);
	B.Click(-250, -100);
	B.Pointer(450, -100);
	B.Wait(4);
	B.LogHud(TEXT("n1_bridge_over_valley"));
	B.AssertHud(TEXT("n1_bridge_over_valley"), {TEXT("fill over 12 m wall cap: becomes a bridge"), TEXT("span")});
	B.AssertGhost(TEXT("n1: ghost over the valley"), true, false);
	B.CheckGrades(TEXT("n1_bridge_over_valley"));
	B.Shot(TEXT("20_st_n1_bridge_over_valley"));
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
	StateHere(B, TEXT("n3_road_on_scarp"), {Resi});
	B.View(150.0, 0.7, 1.3, -150.0, 0.0);
	StateHere(B, TEXT("n3b_road_on_scarp_low"), {Resi});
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
}
