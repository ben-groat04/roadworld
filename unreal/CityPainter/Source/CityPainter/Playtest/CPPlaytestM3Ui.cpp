// The milestone 3 part of the scripted playtest: the DRAW tool's screen furniture (docs/progress/2026-10-11-prototype-ui,
// screenshots 01..30, 37..40 HUD and profile, 43, 44), driven with real mouse and key events through the viewport.
// Enabled with -CPPlaytestM3 (it replaces -CPPlaytestStates). Order:
//   1. panels on (help closed, profile shown): every road tool state of CPPlaytestRoadStates.cpp again, so each picture shows the
//      profile panel and the HUD the way the prototype's screenshots do (pictures 20_st_*); the world is left empty;
//   2. help (01): opened, shot, closed by a real click that must not place a point;
//   3. stroke profiles (37..40): a viaduct, a tunnel, a side view, a cut and fill on the slope;
//   4. tuning (23): the header clicked open, a slider dragged, the value read back from the sim;
//   5. frame stats (24), the profile toggle (25), the colour modes (29, 30) on a finished road;
//   6. inspect (43, 44): a scene JSON loaded, the connector overlay on and off;
//   7. everything undone, the panels put away again (the counted M2 scenarios after this one need them away).

#include "CPPlaytestRoads.h"

#include "CPPlaytestRoadSteps.h"

#include "../Tools/CPToolHudWidget.h"
#include "../Tools/CPToolManager.h"

#include "Engine/Engine.h"
#include "Misc/Paths.h"

namespace
{
using namespace CPPlaytestRoadSteps;

constexpr double Dist = 340.0;
constexpr double Polar = 0.95;

UCPToolManager* ToolsOf(FC& C) { return C.PC ? C.PC->GetTools() : nullptr; }
UCPToolHudWidget* HudOf(FC& C) { UCPToolManager* T = ToolsOf(C); return T ? T->GetHud() : nullptr; }

void Check(FC& C, const FString& What, const FString& Expect, const FString& Observed, bool bPass, const FString& Image = FString())
{
	C.Results->AddCheck(What, Expect, Observed, bPass, Image);
	UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3: %s -> %s (%s)"), *What, *Observed, bPass ? TEXT("ok") : TEXT("FAIL"));
}

void LeftDown(FBuilder& B) { B.Do(TEXT("left button down"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, true); }); B.Wait(2); }
void LeftUp(FBuilder& B) { B.Do(TEXT("left button up"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, false); }); B.Wait(3); }

void PanelsOn(FBuilder& B)
{
	// The M1 resize scenario leaves the window at 1000x600: the M3 pictures are 1600x900 like the prototype's.
	B.Do(TEXT("restore the window size"), [](FC& C) { GEngine->Exec(C.PC->GetWorld(), TEXT("r.SetRes 1600x900w")); GEngine->Exec(C.PC->GetWorld(), TEXT("DisableAllScreenMessages")); });
	B.Wait(10);
	B.Do(TEXT("panels on: help closed, profile shown"), [](FC& C)
	{
		if (UCPToolHudWidget* Hud = HudOf(C))
		{
			Hud->SetHelpOpen(false);
			Hud->SetProfileShown(true);
		}
	});
	B.Wait(6);
}

void ScenarioHelp(FBuilder& B)
{
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
	B.Do(TEXT("open the help"), [](FC& C) { if (UCPToolHudWidget* Hud = HudOf(C)) { Hud->SetHelpOpen(true); } });
	B.Wait(6);
	B.LogHud(TEXT("m01 help"));
	B.Shot(TEXT("30_m3_m01_help_open"));
	// A real click on the world must close the help and nothing else (no point placed).
	B.PointerFraction(0.5, 0.5);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check help closed by the click"), [](FC& C)
	{
		UCPToolHudWidget* Hud = HudOf(C);
		const FStats S = Stats(C);
		const bool bOk = Hud && !Hud->IsHelpOpen() && S.Nodes == 0 && S.Edges == 0;
		Check(C, TEXT("help: a click closes it and places nothing"), TEXT("help closed, 0 nodes 0 edges, no stroke open"),
			FString::Printf(TEXT("help open=%d, %d nodes, %d edges, hud: %s"), Hud ? Hud->IsHelpOpen() : -1, S.Nodes, S.Edges, *C.PC->GetToolHudText().Replace(TEXT("\n"), TEXT(" | "))), bOk);
	});
	B.Shot(TEXT("30_m3_m01_help_closed"));
}

void ScenarioStrokeProfiles(FBuilder& B)
{
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
	B.ShiftDown();
	// 37: a viaduct, the cursor 25 m above the ground, the profile panel showing the deck above the ground line.
	B.Click(-120, -140);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Pointer(-20, -140);
	B.Wait(6);
	B.LogHud(TEXT("m37 viaduct"));
	B.Do(TEXT("log profile (viaduct)"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3 profile [viaduct]: %s"), *H->GetProfileText()); } });
	B.Shot(TEXT("30_m3_m37_viaduct"));
	B.Press(EKeys::Escape);
	// 38: a tunnel.
	B.Click(-120, -150);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageDown); }
	B.Pointer(-20, -150);
	B.Wait(6);
	B.LogHud(TEXT("m38 tunnel"));
	B.Do(TEXT("log profile (tunnel)"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3 profile [tunnel]: %s"), *H->GetProfileText()); } });
	B.Shot(TEXT("30_m3_m38_tunnel"));
	B.Press(EKeys::Escape);
	// 39: the same viaduct seen from the side.
	B.Click(-120, -140);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Pointer(-20, -140);
	B.View(120.0, 1.5708, 1.45, -70.0, -140.0);
	B.Wait(4);
	B.Shot(TEXT("30_m3_m39_viaduct_side"));
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
	B.Press(EKeys::Escape);
	// 40: a road over the western hills: cut and fill bands in the profile.
	B.View(170.0, 0.0, 1.05, -240.0, -40.0);
	B.Click(-300, -90);
	B.Click(-240, -40);
	B.Pointer(-180, 10);
	B.Wait(6);
	B.LogHud(TEXT("m40 cut and fill"));
	B.Do(TEXT("log profile (slope)"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3 profile [slope]: %s"), *H->GetProfileText()); } });
	B.Shot(TEXT("30_m3_m40_cut_fill"));
	B.Press(EKeys::Escape);
	B.ShiftUp();
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
}

void ScenarioTuning(FBuilder& B)
{
	B.Do(TEXT("move pointer to the tuning header"), [](FC& C) { if (UCPToolHudWidget* Hud = HudOf(C)) { C.Input->MoveMouse(Hud->GetTuningHeaderPx()); } });
	B.Wait(3);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check tuning open"), [](FC& C)
	{
		UCPToolHudWidget* Hud = HudOf(C);
		Check(C, TEXT("tuning: a click on the header opens the panel"), TEXT("open"), Hud && Hud->IsTuningOpen() ? TEXT("open") : TEXT("closed"), Hud && Hud->IsTuningOpen());
	});
	B.Wait(4);
	B.Shot(TEXT("30_m3_m23_tuning_open"));
	// Drag the wall cap slider from its current place to 80 percent of its length: the sim's value must change.
	auto Before = MakeShared<double>(0.0);
	auto Index = MakeShared<int32>(-1);
	B.Do(TEXT("find the wall_cap slider"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		for (int32 I = 0; I < static_cast<int32>(F.size()); ++I)
		{
			if (F[I].Key == "wall_cap")
			{
				*Index = I;
				*Before = F[I].Value;
				const double Frac = (F[I].Value - F[I].Min) / (F[I].Max - F[I].Min);
				C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(I, static_cast<float>(Frac)));
			}
		}
	});
	B.Wait(3);
	LeftDown(B);
	B.Do(TEXT("drag the slider"), [Index](FC& C) { C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(*Index, 0.8f)); });
	B.Wait(4);
	LeftUp(B);
	B.Wait(20);   // the 120 ms regrade delay
	B.Do(TEXT("check the slider reached the sim"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		const double Now = (*Index >= 0) ? F[*Index].Value : -1.0;
		Check(C, TEXT("tuning: dragging the wall cap slider changes the sim value"), FString::Printf(TEXT("not %.2f"), *Before), FString::Printf(TEXT("%.2f"), Now), *Index >= 0 && FMath::Abs(Now - *Before) > 0.01);
	});
	B.Shot(TEXT("30_m3_m23_tuning_dragged"));
	// Put the value back (drag to where it was) so the later pictures use the defaults, then close the panel.
	B.Do(TEXT("restore the slider"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		if (*Index >= 0)
		{
			const double Frac = (*Before - F[*Index].Min) / (F[*Index].Max - F[*Index].Min);
			C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(*Index, 0.8f));
			(void)Frac;
		}
	});
	LeftDown(B);
	B.Do(TEXT("drag back"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		if (*Index >= 0)
		{
			C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(*Index, static_cast<float>((*Before - F[*Index].Min) / (F[*Index].Max - F[*Index].Min))));
		}
	});
	B.Wait(4);
	LeftUp(B);
	B.Wait(20);
	B.Do(TEXT("move pointer to the tuning header"), [](FC& C) { if (UCPToolHudWidget* Hud = HudOf(C)) { C.Input->MoveMouse(Hud->GetTuningHeaderPx()); } });
	B.Wait(3);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check tuning closed"), [](FC& C)
	{
		UCPToolHudWidget* Hud = HudOf(C);
		Check(C, TEXT("tuning: a second click closes the panel"), TEXT("closed"), Hud && Hud->IsTuningOpen() ? TEXT("open") : TEXT("closed"), Hud && !Hud->IsTuningOpen());
	});
}

void ScenarioPanelsAndColours(FBuilder& B)
{
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
	// A finished road to look at.
	B.ShiftDown();
	B.Click(-100, 0);
	B.Click(0, 20);
	B.Click(100, 0);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("m3: road drawn for the colour modes"), 2, 1, TEXT(""));
	B.PointerFraction(0.5, 0.0);
	// 24 frame stats.
	B.Press(EKeys::F);
	B.Wait(30);
	B.Do(TEXT("check frame stats"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		UCPToolHudWidget* Hud = HudOf(C);
		const FString Text = T ? T->GetPerfText() : FString();
		Check(C, TEXT("frame stats: F shows the panel with a frame time and draw calls"), TEXT("shown, text holds ms and draw calls"),
			FString::Printf(TEXT("shown=%d: %s"), Hud ? Hud->IsPerfShown() : -1, *Text.Replace(TEXT("\n"), TEXT(" | "))), Hud && Hud->IsPerfShown() && Text.Contains(TEXT("ms")));
	});
	B.Shot(TEXT("30_m3_m24_frame_stats"));
	B.Press(EKeys::F);
	// 25 profile hidden by P and back.
	B.Press(EKeys::P);
	B.Wait(6);
	B.Do(TEXT("check profile hidden"), [](FC& C)
	{
		UCPToolHudWidget* Hud = HudOf(C);
		Check(C, TEXT("profile: P hides the panel"), TEXT("hidden"), Hud && Hud->IsProfileShown() ? TEXT("shown") : TEXT("hidden"), Hud && !Hud->IsProfileShown());
	});
	B.Shot(TEXT("30_m3_m25_profile_hidden"));
	B.Press(EKeys::P);
	B.Wait(4);
	// 29 / 30 colour modes on the finished road.
	B.Press(EKeys::C);
	B.Wait(10);
	B.Do(TEXT("check curvature"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("colour: C once gives curvature"), TEXT("Curvature"), T && T->GetColourMode() == ECPColourMode::Curvature ? TEXT("Curvature") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Curvature);
	});
	B.LogHud(TEXT("m29 curvature"));
	B.Shot(TEXT("30_m3_m29_colour_curvature"));
	B.Press(EKeys::C);
	B.Wait(10);
	B.Do(TEXT("check gradient"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("colour: C twice gives gradient"), TEXT("Gradient"), T && T->GetColourMode() == ECPColourMode::Gradient ? TEXT("Gradient") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Gradient);
	});
	B.LogHud(TEXT("m30 gradient"));
	B.Shot(TEXT("30_m3_m30_colour_gradient"));
	B.View(90.0, 0.5, 1.2, 0.0, 10.0);
	B.Wait(4);
	B.Shot(TEXT("30_m3_m30_colour_gradient_close"));
	B.Press(EKeys::C);
	B.Wait(6);
	B.Do(TEXT("check plain"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("colour: C three times returns to plain"), TEXT("Plain"), T && T->GetColourMode() == ECPColourMode::Plain ? TEXT("Plain") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Plain);
	});
	B.View(Dist, 0.0, Polar, 0.0, -80.0);
}

void ScenarioInspect(FBuilder& B)
{
	B.Do(TEXT("load the interchange scene"), [](FC& C)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../../prototypes/road-draw/fixtures/interchange.json"));
		UCPToolManager* T = ToolsOf(C);
		const bool bOk = T && T->LoadScene(Path);
		Check(C, TEXT("inspect: the interchange scene loads"), TEXT("loaded, status bar with counts"), bOk ? T->GetInspectText() : TEXT("load failed"), bOk);
	});
	B.Wait(20);
	B.PointerFraction(0.5, 0.0);
	B.Wait(4);
	B.Shot(TEXT("30_m3_m43_inspect_connectors_on"));
	B.Press(EKeys::J);
	B.Wait(10);
	B.Do(TEXT("check connectors off"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		const FString Text = T ? T->GetInspectText() : FString();
		Check(C, TEXT("inspect: J turns the connector overlay off"), TEXT("status bar ends with connectors off"), Text, T && !T->AreConnectorsOn() && Text.Contains(TEXT("off")));
	});
	B.Shot(TEXT("30_m3_m44_inspect_connectors_off"));
	B.Press(EKeys::J);
	B.Do(TEXT("remove the scene"), [](FC& C) { if (UCPToolManager* T = ToolsOf(C)) { T->ClearScene(); } });
	B.Wait(10);
}

void ScenarioCleanup(FBuilder& B)
{
	for (int32 I = 0; I < 4; ++I)
	{
		B.Chord(EKeys::LeftControl, EKeys::Z);
	}
	B.CheckGraph(TEXT("m3: everything undone"), 0, 0, TEXT(""));
	B.Do(TEXT("put the tool panels away"), [](FC& C)
	{
		if (UCPToolHudWidget* Hud = HudOf(C))
		{
			Hud->SetHelpOpen(false);
			Hud->SetProfileShown(false);
		}
	});
	B.Wait(6);
}
}  // namespace

void AppendCPPlaytestM3Ui(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	PanelsOn(B);
	AppendCPPlaytestRoadStates(Out);   // every state again, now with the profile panel and the HUD in place; leaves the world empty
	ScenarioHelp(B);
	ScenarioStrokeProfiles(B);
	ScenarioTuning(B);
	ScenarioPanelsAndColours(B);
	ScenarioInspect(B);
	ScenarioCleanup(B);
}
