// The milestone 2 part of the scripted playtest: drawing roads with the real mouse and keyboard events into the real
// tool manager, then undo and redo, checking the road graph through the sim facade after each step. Since m2fix every
// scenario also asserts what the player sees and what the engine drew: the road surface and marking meshes (vertex
// counts from the render layers), the control points of the new edge at the clicked positions, the exact undo stack
// depth, the open stroke's point count and the HUD words (CPPlaytestRoadSteps.h).
//
// World used (sim metres, east / north of the world centre, which is the sim origin), camera high over the origin:
//   A  straight          (-80, 0) -> (80, 0)
//   S  S-curve, 4 points (-80, 50) (-30, 80) (30, 30) (80, 60), finished with Enter
//   T  (0, -70) then a click ON road A at (0, 0): snaps to the road and finishes by itself, splitting A
// Clicks are made with Shift held (snapping off) so the points land exactly where aimed, except T's last click.

#include "CPPlaytestRoads.h"

#include "CPPlaytestRoadSteps.h"

namespace
{
using namespace CPPlaytestRoadSteps;

void ScenarioRoads(FBuilder& B)
{
	B.View();
	B.Shot(TEXT("10_m2_00_empty"));
	B.CheckRoadMesh(TEXT("empty world: no road meshes"), false);
	B.CheckUndoDepth(TEXT("empty world: undo depth 0"), 0);

	// A: straight, 2 points, finished with Enter.
	B.ShiftDown();
	B.Click(-80, 0);
	B.CheckStrokePoints(TEXT("A: one click opens a stroke with 1 point"), 1);
	B.Shot(TEXT("10_m2_01_a_first_point"));
	B.Pointer(80, 0);
	B.AssertGhost(TEXT("A: ghost ribbon from the first point to the cursor"), true, false);
	B.AssertGhostDepthTestOff();
	B.Shot(TEXT("10_m2_02_a_ghost"));
	B.Click(80, 0);
	B.CheckStrokePoints(TEXT("A: second click makes 2 points"), 2);
	B.Press(EKeys::Enter);
	B.CheckGraph(TEXT("A: straight road, 2 clicks + Enter"), 2, 1, TEXT("10_m2_03_a_done.png"));
	B.CheckStrokePoints(TEXT("A: Enter closes the stroke"), 0);
	B.CheckEdgeEnds(TEXT("A: the edge's control points are the clicked points"), -80, 0, 80, 0);
	B.CheckRoadMesh(TEXT("A: road surface and markings are drawn"), true);
	B.CheckUndoDepth(TEXT("A: one command on the undo stack"), 1);
	B.AssertRoadsOnGround(TEXT("A (straight, world centre)"));
	B.AssertRegrade(TEXT("A drawn (first road)"), 1, 4);
	B.Pointer(0, 0);
	B.AssertPickOnRenderedGround(TEXT("on the new road A"), 0, 0, 0.001);

	// S: S-curve, 4 points, finished with Enter.
	B.Click(-80, 50);
	B.Click(-30, 80);
	B.Click(30, 30);
	B.Click(80, 60);
	B.CheckStrokePoints(TEXT("S: 4 clicks make 4 points"), 4);
	B.Shot(TEXT("10_m2_04_s_ghost"));
	B.Press(EKeys::Enter);
	B.CheckGraph(TEXT("S: S-curve, 4 clicks + Enter"), 4, 2, TEXT("10_m2_05_s_done.png"));
	B.CheckEdgeEnds(TEXT("S: first and last control points are the clicked ends"), -80, 50, 80, 60);
	B.CheckUndoDepth(TEXT("S: two commands on the undo stack"), 2);
	B.AssertRoadsOnGround(TEXT("A and S (4-point curve)"));
	B.AssertRegrade(TEXT("S drawn (second road, road A untouched)"), 1, 4);

	// T: start south of A, then click ON A (snap on): the road ends by itself and A is split at the junction.
	B.Click(0, -70);
	B.ShiftUp();
	B.Pointer(0, 0);
	B.AssertHud(TEXT("T: pointer on road A says snap: road"), {TEXT("snap: road")});
	B.Shot(TEXT("10_m2_06_t_snap_to_road"));
	B.Click(0, 0);
	B.CheckGraph(TEXT("T: click on road A finishes the road and splits A (2 new nodes, A becomes 2 edges + T)"), 6, 4, TEXT("10_m2_07_t_done.png"));
	B.CheckUndoDepth(TEXT("T: three commands on the undo stack"), 3);
	B.AssertRoadsOnGround(TEXT("A, S and T (T joins A: two split edges)"));
	B.AssertRegrade(TEXT("T drawn (joins A: A is split in two)"), 4, 4);
	B.CheckStrokePoints(TEXT("T: the auto-finish closed the stroke"), 0);

	// Undo three times (Ctrl+Z), checking each step, the meshes and the stack depth.
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckGraph(TEXT("undo 1 (T)"), 4, 2, TEXT("10_m2_08_undo1.png"));
	B.CheckUndoDepth(TEXT("undo 1: depth 2"), 2);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckGraph(TEXT("undo 2 (S)"), 2, 1, TEXT("10_m2_09_undo2.png"));
	B.CheckUndoDepth(TEXT("undo 2: depth 1"), 1);
	B.CheckRoadMesh(TEXT("undo 2: road A is still drawn"), true);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.AssertRegrade(TEXT("undo of the last road"), 1, 4);
	B.AssertGroundNatural(TEXT("every road undone (A, S and T were all over the world centre)"), {FVector2D(-80, 0), FVector2D(0, 0), FVector2D(80, 0), FVector2D(-30, 80), FVector2D(30, 30), FVector2D(80, 60), FVector2D(0, -70), FVector2D(-40, 10)});
	B.CheckGraph(TEXT("undo 3 (A)"), 0, 0, TEXT("10_m2_10_undo3.png"));
	B.CheckUndoDepth(TEXT("undo 3: depth 0 (exactly 3 commands were undone)"), 0);
	B.CheckRoadMesh(TEXT("undo 3: the road meshes are gone"), false);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckUndoDepth(TEXT("a fourth Ctrl+Z on an empty stack changes nothing"), 0);

	// Redo twice (Ctrl+Y).
	B.Chord(EKeys::LeftControl, EKeys::Y);
	B.CheckGraph(TEXT("redo 1 (A)"), 2, 1, TEXT("10_m2_11_redo1.png"));
	B.CheckRoadMesh(TEXT("redo 1: road A is drawn again"), true);
	B.CheckEdgeEnds(TEXT("redo 1: A is back with its control points"), -80, 0, 80, 0);
	B.Chord(EKeys::LeftControl, EKeys::Y);
	B.CheckGraph(TEXT("redo 2 (S)"), 4, 2, TEXT("10_m2_12_redo2.png"));
	B.CheckUndoDepth(TEXT("redo 2: depth 2"), 2);
	B.CheckCanRedo(TEXT("redo 2: T is still redoable"), true);
	// A new stroke clears the redo stack.
	B.ShiftDown();
	B.Click(-60, -10);
	B.Click(-60, -40);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("new road after undo: counts"), 6, 3, TEXT(""));
	B.CheckCanRedo(TEXT("a new stroke clears the redo stack"), false);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckGraph(TEXT("undo of the new road"), 4, 2, TEXT(""));
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.CheckGraph(TEXT("scenario reset: empty"), 0, 0, TEXT(""));
	B.CheckUndoDepth(TEXT("scenario reset: depth 0"), 0);
	// Back to the state the next scenarios expect: A and S drawn (two commands).
	B.ShiftDown();
	B.Click(-80, 0);
	B.Click(80, 0);
	B.Press(EKeys::Enter);
	B.Click(-80, 50);
	B.Click(-30, 80);
	B.Click(30, 30);
	B.Click(80, 60);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("A and S redrawn for the next scenarios"), 4, 2, TEXT(""));
}

void ScenarioRightClick(FBuilder& B)
{
	// Right CLICK (no drag) finishes a road with two points; a right DRAG rotates the camera and does not.
	B.ShiftDown();
	B.Click(-60, -40);
	B.Click(60, -40);
	B.Do(TEXT("right button down"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, true); });
	B.Wait(1);
	B.Do(TEXT("right button up"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, false); });
	B.Wait(3);
	B.CheckGraph(TEXT("right-click without a drag finishes the road"), 6, 3, TEXT("10_m2_13_right_click_finish.png"));
	B.CheckEdgeEnds(TEXT("right-click road: control points are the clicked points"), -60, -40, 60, -40);

	TSharedRef<double> AzimuthBefore = MakeShared<double>(0.0);
	B.Click(-60, -90);
	B.Click(60, -90);
	B.Do(TEXT("remember azimuth"), [AzimuthBefore](FC& C) { *AzimuthBefore = C.Pawn->GetAzimuth(); C.Input->MoveMouse(C.Input->Pointer()); });
	B.Do(TEXT("right button down"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, true); });
	B.Wait(2);
	B.Add(TEXT("right drag 120 px"), 12, [](FC& C, int32) { C.Input->MoveMouse(C.Input->Pointer() + FVector2D(10.0, 0.0)); });
	B.Do(TEXT("right button up"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, false); });
	B.Wait(3);
	B.Do(TEXT("check right drag"), [AzimuthBefore](FC& C)
	{
		const FStats S = Stats(C);
		const double Moved = FMath::Abs(C.Pawn->GetAzimuth() - *AzimuthBefore);
		C.Results->AddCheck(TEXT("right-drag rotates the camera and does not finish the road"), TEXT("6 nodes, 3 edges, the azimuth changed and the stroke is still open"),
			FString::Printf(TEXT("%d nodes, %d edges, azimuth moved %.3f rad, %d stroke points"), S.Nodes, S.Edges, Moved, C.PC->GetToolStrokePoints()), S.Nodes == 6 && S.Edges == 3 && Moved > 0.05 && C.PC->GetToolStrokePoints() == 2, TEXT("10_m2_14_right_drag.png"));
	});
	B.Shot(TEXT("10_m2_14_right_drag"));
	B.Press(EKeys::Escape);
	B.ShiftUp();
	B.CheckStrokePoints(TEXT("Esc cancels the open stroke (0 points left)"), 0);
	B.AssertCue(TEXT("after Esc the cue offers a new road"), TEXT("Click to start a road"));
	B.Do(TEXT("check cancel"), [](FC& C)
	{
		const FStats S = Stats(C);
		C.Results->AddCheck(TEXT("Esc cancels without touching the graph"), TEXT("6 nodes, 3 edges"), FString::Printf(TEXT("%d nodes, %d edges"), S.Nodes, S.Edges), S.Nodes == 6 && S.Edges == 3, FString());
	});
	B.CheckUndoDepth(TEXT("depth 3 before the stroke-undo scenario"), 3);
}

// Ctrl+Z / Ctrl+Y while a stroke is open (docs/unreal-ui-parity.md I.1): Ctrl+Z removes the last point, then cancels, and only
// then undoes finished roads; Ctrl+Y is refused while a stroke is open. A stroke is never left pointing at a road that was undone.
// Ctrl+Shift+Z is redo, so Shift (snap off for the clicks) is released around the undo chord.
void UndoKey(FBuilder& B)
{
	B.ShiftUp();
	B.Chord(EKeys::LeftControl, EKeys::Z);
	B.ShiftDown();
}

void ScenarioStrokeUndo(FBuilder& B)
{
	B.ShiftDown();
	B.Click(-60, -120);
	B.Click(0, -120);
	B.CheckStrokePoints(TEXT("open stroke: 2 points"), 2);
	UndoKey(B);
	B.CheckStrokePoints(TEXT("Ctrl+Z with an open stroke removes its last point"), 1);
	B.CheckUndoDepth(TEXT("Ctrl+Z with an open stroke leaves the finished roads alone (depth 3)"), 3);
	B.CheckGraph(TEXT("graph unchanged by the point undo"), 6, 3, TEXT(""));
	UndoKey(B);
	B.CheckStrokePoints(TEXT("second Ctrl+Z cancels the stroke (0 points)"), 0);
	B.CheckUndoDepth(TEXT("still depth 3"), 3);
	UndoKey(B);
	B.CheckUndoDepth(TEXT("with no stroke open Ctrl+Z undoes the last finished road (depth 2)"), 2);
	B.CheckGraph(TEXT("the right-click road is gone"), 4, 2, TEXT(""));
	B.Click(-60, -120);
	B.Chord(EKeys::LeftControl, EKeys::Y);
	B.Wait(3);
	B.AssertHud(TEXT("Ctrl+Y inside a stroke says why it did nothing"), {TEXT("finish or cancel the stroke first")});
	B.Shot(TEXT("31_ctrl_y_in_stroke"));
	B.CheckStrokePoints(TEXT("Ctrl+Y with an open stroke does nothing to the stroke"), 1);
	B.CheckUndoDepth(TEXT("Ctrl+Y with an open stroke is refused (depth stays 2)"), 2);
	B.CheckCanRedo(TEXT("the redo stack is kept for after the stroke"), true);
	B.Press(EKeys::Escape);
	B.Chord(EKeys::LeftControl, EKeys::Y);
	B.CheckUndoDepth(TEXT("Ctrl+Y with no stroke redoes the road (depth 3)"), 3);
	B.CheckGraph(TEXT("graph back to 6 nodes, 3 edges"), 6, 3, TEXT(""));

	// Backspace takes the last point, like the prototype.
	B.Click(-60, -120);
	B.Click(0, -120);
	B.Press(EKeys::BackSpace);
	B.CheckStrokePoints(TEXT("Backspace removes the last point"), 1);
	B.Press(EKeys::BackSpace);
	B.CheckStrokePoints(TEXT("Backspace on the last point ends the stroke"), 0);
}

// A stroke with one point: Enter and a click on the same spot are refused with the reason on screen; right-click cancels.
void ScenarioOnePoint(FBuilder& B)
{
	B.Click(-60, -120);
	B.CheckStrokePoints(TEXT("one-point stroke: 1 point"), 1);
	B.Press(EKeys::Enter);
	B.Wait(5);
	B.AssertHud(TEXT("Enter on a one-point stroke says why"), {TEXT("a road needs at least two points")});
	B.CheckStrokePoints(TEXT("Enter on one point keeps the stroke open"), 1);
	B.CheckGraph(TEXT("Enter on one point builds nothing"), 6, 3, TEXT(""));
	B.Shot(TEXT("30_one_point_enter"));
	B.Click(-60, -120);
	B.Wait(5);
	B.AssertHud(TEXT("a click on the only point is the min-span error"), {TEXT("segment shorter than 4 m")});
	B.CheckStrokePoints(TEXT("a click inside the min span adds no point"), 1);
	B.CheckGraph(TEXT("the refused click builds nothing"), 6, 3, TEXT(""));
	B.Do(TEXT("right button down"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, true); });
	B.Wait(1);
	B.Do(TEXT("right button up"), [](FC& C) { C.Input->MouseButton(EKeys::RightMouseButton, false); });
	B.Wait(3);
	B.CheckStrokePoints(TEXT("right-click with one point cancels the stroke"), 0);
	B.ShiftUp();
}

// Everything undone: exactly as many commands as were made, and nothing left on screen.
void ScenarioEmpty(FBuilder& B)
{
	B.CheckUndoDepth(TEXT("before the final undo: 3 commands"), 3);
	for (int32 I = 0; I < 3; ++I)
	{
		B.Chord(EKeys::LeftControl, EKeys::Z);
		B.CheckUndoDepth(FString::Printf(TEXT("final undo %d of 3: depth %d"), I + 1, 2 - I), 2 - I);
	}
	B.CheckGraph(TEXT("three undos empty the world"), 0, 0, TEXT(""));
	B.CheckRoadMesh(TEXT("no road meshes after the last undo"), false);
}
}  // namespace

void AppendCPPlaytestRoadScenarios(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	ScenarioRoads(B);
	ScenarioRightClick(B);
	ScenarioStrokeUndo(B);
	ScenarioOnePoint(B);
	ScenarioEmpty(B);
	B.AssertAllRegrades(TEXT("roads run"));
}
