#pragma once

// Step-building helpers shared by the milestone 2 road scenarios (CPPlaytestRoads.cpp, CPPlaytestRoadStates.cpp):
// project a sim-metre position to the screen, click it, press keys, check the graph counts, take a screenshot.
// World coordinates here are sim metres east / north of the world centre (the sim origin).

#include "CoreMinimal.h"

#include "../CPCameraPawn.h"
#include "../CPPlayerController.h"
#include "../CityPainterLog.h"
#include "CPPlaytestTypes.h"
#include "CPSimWorld.h"
#include "CPWorldSubsystem.h"

#include "CPMarkingsLayer.h"
#include "CPOverlayComponent.h"
#include "CPRenderSubsystem.h"
#include "CPRoadSurfaceLayer.h"
#include "Tools/CPTool.h"

#include "Engine/World.h"

namespace CPPlaytestRoadSteps
{
using FC = FCPPlaytestContext;

inline FVector2D ScreenOf(FC& C, double EastM, double NorthM)
{
	const double XCm = NorthM * 100.0, YCm = EastM * 100.0;   // CPFrame: UE.X = sim north, UE.Y = sim east (centimetres)
	FVector2D Screen = FVector2D::ZeroVector;
	C.PC->ProjectWorldLocationToScreen(FVector(XCm, YCm, C.Sim->GroundZCm(XCm, YCm)), Screen, false);
	return Screen;
}

struct FStats
{
	int32 Nodes = -1, Edges = -1;
};

inline FStats Stats(FC& C)
{
	FStats S;
	if (const FCPSimWorld* Sim = C.Sim ? C.Sim->GetSim() : nullptr)
	{
		const FCPGraphStats G = Sim->GraphStats();
		S.Nodes = static_cast<int32>(G.Nodes);
		S.Edges = static_cast<int32>(G.Edges);
	}
	return S;
}

struct FBuilder
{
	TArray<FCPPlaytestStep>& Steps;

	void Add(const TCHAR* Label, int32 Frames, TFunction<void(FC&, int32)> OnFrame)
	{
		FCPPlaytestStep S;
		S.Label = Label;
		S.Frames = Frames;
		S.OnFrame = MoveTemp(OnFrame);
		Steps.Add(MoveTemp(S));
	}
	void Do(const TCHAR* Label, TFunction<void(FC&)> Fn)
	{
		Add(Label, 1, [Fn](FC& C, int32) { Fn(C); });
	}
	void Wait(int32 Frames = 3) { Add(TEXT("wait"), Frames, nullptr); }
	void Shot(const FString& Name)
	{
		Do(TEXT("screenshot"), [Name](FC& C) { C.Results->RequestShot(Name); });
		Wait(5);
	}

	/** Camera over the world centre. Defaults are the milestone 2 overview; the states use a prototype-like oblique framing. */
	void View(double DistM = 380.0, double Azimuth = 0.0, double Polar = 0.25, double EastM = 0.0, double NorthM = 0.0)
	{
		Do(TEXT("set view"), [=](FC& C)
		{
			const FVector2D Centre = C.Sim->WorldBoundsCm().GetCenter();
			C.Pawn->SetView(FVector(Centre.X + NorthM * 100.0, Centre.Y + EastM * 100.0, 0.0), DistM, Azimuth, Polar);
		});
		Wait(3);
	}
	void Pointer(double East, double North)
	{
		Do(TEXT("pointer"), [=](FC& C) { C.Input->MoveMouse(ScreenOf(C, East, North)); });
		Wait(3);   // the tool recomputes its hover on the next player tick
	}
	/** Pointer at a viewport fraction (for the sky and the HUD). */
	void PointerFraction(double Fx, double Fy)
	{
		Do(TEXT("pointer (fraction)"), [=](FC& C)
		{
			int32 X = 0, Y = 0;
			C.PC->GetViewportSize(X, Y);
			C.Input->MoveMouse(FVector2D(X * Fx, Y * Fy));
		});
		Wait(3);
	}
	void Click(double East, double North)
	{
		Pointer(East, North);
		Do(TEXT("left button down"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, true); });
		Wait(1);
		Do(TEXT("left button up"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, false); });
		Wait(3);
	}
	void Press(const FKey& Key)
	{
		Do(TEXT("key down"), [Key](FC& C) { C.Input->KeyDown(Key); });
		Wait(1);
		Do(TEXT("key up"), [Key](FC& C) { C.Input->KeyUp(Key); });
		Wait(3);
	}
	void Chord(const FKey& Modifier, const FKey& Key)
	{
		Do(TEXT("modifier down"), [Modifier](FC& C) { C.Input->KeyDown(Modifier); });
		Wait(1);
		Press(Key);
		Do(TEXT("modifier up"), [Modifier](FC& C) { C.Input->KeyUp(Modifier); });
		Wait(2);
	}
	void ShiftDown() { Do(TEXT("Shift down (snap off)"), [](FC& C) { C.Input->KeyDown(EKeys::LeftShift); }); Wait(1); }
	void ShiftUp() { Do(TEXT("Shift up (snap on)"), [](FC& C) { C.Input->KeyUp(EKeys::LeftShift); }); Wait(2); }

	/** Logs the counts and checks them. Image names the screenshot taken right after (may be empty: no shot). */
	void CheckGraph(const FString& What, int32 ExpectNodes, int32 ExpectEdges, const FString& Image)
	{
		Do(TEXT("check graph"), [=](FC& C)
		{
			const FStats S = Stats(C);
			C.Results->AddCheck(What, FString::Printf(TEXT("%d nodes, %d edges"), ExpectNodes, ExpectEdges), FString::Printf(TEXT("%d nodes, %d edges"), S.Nodes, S.Edges),
				S.Nodes == ExpectNodes && S.Edges == ExpectEdges, Image);
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M2: %s -> %d nodes, %d edges"), *What, S.Nodes, S.Edges);
		});
		if (!Image.IsEmpty())
		{
			Shot(Image.Replace(TEXT(".png"), TEXT("")));
		}
	}
	/** Logs the tool HUD text and the ghost state with a label (what the player reads on screen). */
	void LogHud(const FString& Label)
	{
		Do(TEXT("log hud"), [Label](FC& C)
		{
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M2 HUD [%s]: %s"), *Label, *C.PC->GetToolHudText().Replace(TEXT("\n"), TEXT(" | ")));
		});
	}

	// ------------------------------------------------------------------ assertions on what the player sees (m2fix)

	/** Every Contains string is in the tool HUD text; no Absent string is. Observed = the HUD text as read on screen. */
	void AssertHud(const FString& Label, TArray<FString> Contains, TArray<FString> Absent = {})
	{
		Do(TEXT("assert hud"), [=](FC& C)
		{
			const FString Text = C.PC->GetToolHudText();
			const FString OneLine = Text.Replace(TEXT("\n"), TEXT(" | "));
			FString Missing;
			for (const FString& S : Contains)
			{
				if (!Text.Contains(S, ESearchCase::CaseSensitive)) { Missing += FString::Printf(TEXT(" missing '%s'"), *S); }
			}
			for (const FString& S : Absent)
			{
				if (Text.Contains(S, ESearchCase::CaseSensitive)) { Missing += FString::Printf(TEXT(" unexpected '%s'"), *S); }
			}
			C.Results->AddCheck(TEXT("HUD: ") + Label, TEXT("contains ") + FString::Join(Contains, TEXT(" | ")) + (Absent.Num() ? TEXT("; not ") + FString::Join(Absent, TEXT(" | ")) : FString()),
				Missing.IsEmpty() ? OneLine : Missing + TEXT(" in: ") + OneLine, Missing.IsEmpty());
		});
	}
	/** Needle occurs exactly Count times in the HUD text (a refusal must not be printed twice). */
	void AssertHudCount(const FString& Label, const FString& Needle, int32 Count)
	{
		Do(TEXT("assert hud count"), [=](FC& C)
		{
			const FString Text = C.PC->GetToolHudText();
			int32 N = 0;
			for (int32 At = Text.Find(Needle, ESearchCase::CaseSensitive); At != INDEX_NONE; At = Text.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, At + Needle.Len())) { ++N; }
			C.Results->AddCheck(TEXT("HUD: ") + Label, FString::Printf(TEXT("'%s' x %d"), *Needle, Count), FString::Printf(TEXT("x %d in: %s"), N, *Text.Replace(TEXT("\n"), TEXT(" | "))), N == Count);
		});
	}
	void AssertCue(const FString& Label, const FString& Contains)
	{
		Do(TEXT("assert cue"), [=](FC& C)
		{
			const FString Cue = C.PC->GetToolCueText();
			C.Results->AddCheck(TEXT("Cue: ") + Label, TEXT("contains ") + Contains, Cue, Cue.Contains(Contains, ESearchCase::CaseSensitive));
		});
	}
	void CheckStrokePoints(const FString& What, int32 Expect)
	{
		Do(TEXT("check stroke points"), [=](FC& C)
		{
			const int32 N = C.PC->GetToolStrokePoints();
			C.Results->AddCheck(What, FString::Printf(TEXT("%d points in the open stroke"), Expect), FString::Printf(TEXT("%d"), N), N == Expect);
		});
	}
	/** The command stack's undo depth (= finished roads that Ctrl+Z would remove) is exactly Expect. */
	void CheckUndoDepth(const FString& What, int32 Expect)
	{
		Do(TEXT("check undo depth"), [=](FC& C)
		{
			const FCPGraphStats G = C.Sim->GetSim()->GraphStats();
			C.Results->AddCheck(What, FString::Printf(TEXT("undo depth %d"), Expect), FString::Printf(TEXT("undo depth %d (can undo %d, can redo %d)"), int32(G.UndoDepth), G.bCanUndo, G.bCanRedo), int32(G.UndoDepth) == Expect);
		});
	}
	void CheckCanRedo(const FString& What, bool bExpect)
	{
		Do(TEXT("check can redo"), [=](FC& C)
		{
			const FCPGraphStats G = C.Sim->GetSim()->GraphStats();
			C.Results->AddCheck(What, bExpect ? TEXT("redo available") : TEXT("redo stack empty"), G.bCanRedo ? TEXT("redo available") : TEXT("redo stack empty"), G.bCanRedo == bExpect);
		});
	}
	/** Road surface and marking meshes: present (vertices > 0) or absent (0). */
	void CheckRoadMesh(const FString& What, bool bPresent)
	{
		Do(TEXT("check road mesh"), [=](FC& C)
		{
			const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
			const int64 Surface = R ? R->GetLayerVertexCount(FCPRoadSurfaceLayer::Name()) : -1;
			const int64 Marks = R ? R->GetLayerVertexCount(FCPMarkingsLayer::Name()) : -1;
			const bool bOk = bPresent ? (Surface > 0 && Marks > 0) : (Surface == 0 && Marks == 0);
			C.Results->AddCheck(What, bPresent ? TEXT("road surface and marking meshes have vertices") : TEXT("no road surface or marking vertices"),
				FString::Printf(TEXT("surface %lld vertices, markings %lld vertices"), Surface, Marks), bOk);
		});
	}
	/** Some edge starts and ends at the clicked points (within Tol metres in plan, either direction). */
	void CheckEdgeEnds(const FString& What, double AE, double AN, double BE, double BN, double Tol = 0.5)
	{
		Do(TEXT("check edge ends"), [=](FC& C)
		{
			double Best = 1e18;
			auto D = [](const CPFrame::FD3& P, double X, double Y) { return FMath::Sqrt(FMath::Square(P.X - X) + FMath::Square(P.Y - Y)); };
			for (const FCPEdgeSummary& E : C.Sim->GetSim()->EdgeSummaries())
			{
				Best = FMath::Min(Best, FMath::Max(D(E.A, AE, AN), D(E.B, BE, BN)));
				Best = FMath::Min(Best, FMath::Max(D(E.A, BE, BN), D(E.B, AE, AN)));
			}
			C.Results->AddCheck(What, FString::Printf(TEXT("an edge with ends at (%.0f,%.0f) and (%.0f,%.0f) within %.1f m"), AE, AN, BE, BN, Tol), FString::Printf(TEXT("closest edge end error %.3f m"), Best), Best <= Tol);
		});
	}
	/** The ghost: present or not, red or white. */
	void AssertGhost(const FString& What, bool bPresent, bool bRed)
	{
		Do(TEXT("assert ghost"), [=](FC& C)
		{
			const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
			const UCPOverlayComponent* O = R ? R->GetOverlay() : nullptr;
			const int32 V = O ? O->GetGhostVertexCount() : -1;
			const bool bRedNow = O && O->IsGhostRed();
			const bool bOk = O && ((V > 0) == bPresent) && (!bPresent || bRedNow == bRed);
			C.Results->AddCheck(What, bPresent ? (bRed ? TEXT("red ghost ribbon") : TEXT("white ghost ribbon")) : TEXT("no ghost ribbon"),
				FString::Printf(TEXT("%d ghost vertices, %s"), V, bRedNow ? TEXT("red") : TEXT("white")), bOk);
		});
	}
	void AssertGhostDepthTestOff()
	{
		Do(TEXT("assert ghost depth test"), [](FC& C)
		{
			const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
			const UCPOverlayComponent* O = R ? R->GetOverlay() : nullptr;
			const bool bOff = O && O->GhostDepthTestOff();
			C.Results->AddCheck(TEXT("ghost material draws through terrain (depth test off, white and red)"), TEXT("bDisableDepthTest on both ghost materials"), bOff ? TEXT("depth test off") : TEXT("depth test ON or material missing"), bOff);
		});
	}
	/** Logs the clicked points' heights, the ground under them, hand-computed chord grades and what the HUD reports; checks the hover segment's grade against the chord. */
	void CheckGrades(const FString& Label, bool bAssert = true)
	{
		Do(TEXT("check grades"), [=](FC& C)
		{
			const FCPToolFeedback* F = C.PC->GetToolFeedback();
			if (!F || !F->bHasPreview) { C.Results->AddCheck(TEXT("grades ") + Label, TEXT("a preview"), TEXT("none"), false); return; }
			const FCPUEToolPreview& P = F->Preview;
			TArray<FVector> Pts = P.ClickedCm;
			Pts.Add(P.CursorCm);
			FString Log;
			double MaxChord = 0, HoverChord = 0;
			for (int32 I = 0; I < Pts.Num(); ++I)
			{
				const double Gz = C.Sim->GroundZCm(Pts[I].X, Pts[I].Y) / 100.0;
				Log += FString::Printf(TEXT(" p%d(%.1f,%.1f) z=%.2f ground=%.2f;"), I, Pts[I].Y / 100.0, Pts[I].X / 100.0, Pts[I].Z / 100.0, Gz);
				if (I > 0)
				{
					const double Run = FVector::Dist2D(Pts[I], Pts[I - 1]) / 100.0, Rise = (Pts[I].Z - Pts[I - 1].Z) / 100.0;
					HoverChord = 100.0 * Rise / FMath::Max(Run, 1e-6);
					MaxChord = FMath::Max(MaxChord, FMath::Abs(HoverChord));
					Log += FString::Printf(TEXT(" chord%d=%+.1f%%;"), I, HoverChord);
				}
			}
			const FCPPreviewReadouts& R = P.Readouts;
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M2 GRADES [%s]:%s HUD grade %+.1f%% max %.1f%% (max chord %.1f%%)"), *Label, *Log, R.GradePct, R.MaxGradePct, MaxChord);
			if (bAssert && Pts.Num() >= 2)
			{
				const bool bOk = FMath::Abs(R.GradePct - HoverChord) <= 1.0 + 0.05 * FMath::Abs(HoverChord);
				C.Results->AddCheck(TEXT("HUD hover-segment grade equals the hand chord grade: ") + Label, FString::Printf(TEXT("%+.1f%% (rise over run of the last segment from the points' heights)"), HoverChord), FString::Printf(TEXT("HUD %+.1f%%, max %.1f%% (largest chord %.1f%%)"), R.GradePct, R.MaxGradePct, MaxChord), bOk);
			}
		});
	}
};
}  // namespace CPPlaytestRoadSteps
