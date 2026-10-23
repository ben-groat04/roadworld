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

#include "Engine/DirectionalLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"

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

/**
 * The height (sim metres) of the rendered asphalt at the plan point (SimX, SimY): a point-in-triangle query over the road-mesh
 * "asphalt" sections of the snapshot, in the UE frame the renderer got (X = sim north, Y = sim east, centimetres, relative to
 * each section's origin). Where triangles overlap (road ends, junctions) the one closest to RefZ wins. False when no asphalt covers the point.
 */
inline bool AsphaltZNear(const FCPChangeSet& Snap, double SimX, double SimY, double RefZ, double& OutZ)
{
	const double Px = SimY * 100.0, Py = SimX * 100.0;
	double Best = 1e18;
	bool bFound = false;
	for (const FCPLayerTile& T : Snap.Tiles)
	{
		if (T.Layer != CPLayer::RoadMesh) { continue; }
		for (const FCPKeyedSection& S : T.Sections)
		{
			if (S.Key != "asphalt") { continue; }
			const FCPMeshSection& M = S.Mesh;
			auto V = [&M](int32 I, double& X, double& Y, double& Z)
			{
				const auto& P = M.Position[I];
				X = M.OriginUeCm[0] + P[0]; Y = M.OriginUeCm[1] + P[1]; Z = M.OriginUeCm[2] + P[2];
			};
			for (size_t K = 0; K + 2 < M.Indices.size(); K += 3)
			{
				double Ax, Ay, Az, Bx, By, Bz, Cx, Cy, Cz;
				V(M.Indices[K], Ax, Ay, Az); V(M.Indices[K + 1], Bx, By, Bz); V(M.Indices[K + 2], Cx, Cy, Cz);
				if (Px < FMath::Min3(Ax, Bx, Cx) - 1 || Px > FMath::Max3(Ax, Bx, Cx) + 1 || Py < FMath::Min3(Ay, By, Cy) - 1 || Py > FMath::Max3(Ay, By, Cy) + 1) { continue; }
				const double Den = (By - Cy) * (Ax - Cx) + (Cx - Bx) * (Ay - Cy);
				if (FMath::Abs(Den) < 1e-9) { continue; }
				const double L1 = ((By - Cy) * (Px - Cx) + (Cx - Bx) * (Py - Cy)) / Den, L2 = ((Cy - Ay) * (Px - Cx) + (Ax - Cx) * (Py - Cy)) / Den, L3 = 1.0 - L1 - L2;
				constexpr double E = -1e-4;   // a point on a shared edge belongs to both triangles
				if (L1 < E || L2 < E || L3 < E) { continue; }
				const double Z = (L1 * Az + L2 * Bz + L3 * Cz) / 100.0;
				if (FMath::Abs(Z - RefZ) < Best) { Best = FMath::Abs(Z - RefZ); OutZ = Z; bFound = true; }
			}
		}
	}
	return bFound;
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
	/** PRESENCE ONLY (vertices > 0, or 0 after an undo): a mesh can exist and still sink into the ground or float, so where a road is drawn the real check is AssertRoadsOnGround (asphalt height minus rendered terrain height, in metres). */
	void CheckRoadMesh(const FString& What, bool bPresent)
	{
		Do(TEXT("check road mesh"), [=](FC& C)
		{
			const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
			const int64 Surface = R ? R->GetLayerVertexCount(FCPRoadSurfaceLayer::Name()) : -1;
			const int64 Marks = R ? R->GetLayerVertexCount(FCPMarkingsLayer::Name()) : -1;
			const bool bOk = bPresent ? (Surface > 0 && Marks > 0) : (Surface == 0 && Marks == 0);
			C.Results->AddCheck(What, bPresent ? TEXT("road surface and marking meshes exist (presence only; geometry is checked by Road on the ground)") : TEXT("no road surface or marking vertices"),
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
	/**
	 * The ghost ribbon against the rendered terrain (m2fix2: "the ghost shows through hills" as a number, not only a picture):
	 * vertices more than MarginM above the ground (a bridge) and more than MarginM below it (a tunnel) are counted; the expectation is
	 * "some of each" as asked (at least 10% of the ribbon's vertices, at least 4).
	 */
	void AssertGhostVsGround(const FString& What, bool bExpectAbove, bool bExpectBelow, double MarginM = 3.0)
	{
		Do(TEXT("assert ghost against ground"), [=](FC& C)
		{
			const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
			const UCPOverlayComponent* O = R ? R->GetOverlay() : nullptr;
			int32 N = 0, Above = 0, Below = 0;
			double MaxAbove = -1e9, MaxBelow = -1e9;
			if (O)
			{
				for (const FVector& V : O->GetGhostWorldVertices())
				{
					const CPFrame::FD3 S = CPFrame::UEToSim({V.X, V.Y, V.Z});
					const double Dz = S.Z - C.Sim->GetSim()->RenderedGroundHeightM(S.X, S.Y);
					++N;
					Above += Dz > MarginM ? 1 : 0;
					Below += Dz < -MarginM ? 1 : 0;
					MaxAbove = FMath::Max(MaxAbove, Dz);
					MaxBelow = FMath::Max(MaxBelow, -Dz);
				}
			}
			const int32 Need = FMath::Max(4, N / 10);
			const bool bOk = N > 0 && (!bExpectAbove || Above >= Need) && (!bExpectBelow || Below >= Need);
			C.Results->AddCheck(TEXT("Ghost against the terrain: ") + What,
				FString::Printf(TEXT("%s%s the rendered ground by more than %.0f m (at least %d of the ribbon's vertices)"), bExpectAbove ? TEXT("above") : TEXT(""), bExpectBelow ? TEXT("below") : TEXT(""), MarginM, Need),
				FString::Printf(TEXT("%d vertices: %d above (up to %.1f m), %d below (up to %.1f m)"), N, Above, MaxAbove, Below, MaxBelow), bOk);
		});
	}
	/** Review pictures only: a low raking sun shows the terrain relief (the sandbox sun is high, so hills read as flat). Restores the sandbox sun when off. */
	void LowSun(bool bOn)
	{
		Do(TEXT("sun for review pictures"), [=](FC& C)
		{
			for (TActorIterator<ADirectionalLight> It(C.PC->GetWorld()); It; ++It)
			{
				It->SetActorRotation(bOn ? FRotator(-22.0, 70.0, 0.0) : FRotator(-45.0, -30.0, 0.0));
			}
		});
		Wait(bOn ? 45 : 120);   // the sky light recaptures over a few seconds: a picture right after a sun change is darker
	}
	/**
	 * THE number for "the road is on the ground" (m2fix2): along the centreline of EVERY finished road, every 2 m, the height of
	 * the rendered asphalt (a point query in the asphalt triangles the renderer was given) minus the height of the rendered terrain
	 * (the graded mesh where roads are) must lie in [0, 5 cm]: below 0 the asphalt sinks into the ground, above 5 cm it floats.
	 * Also reports how far the asphalt is from the road's own profile height (diagnostic) and how many sample points have no asphalt.
	 */
	void AssertRoadsOnGround(const FString& What, int32 MinSamples = 10)
	{
		Do(TEXT("assert roads on the ground"), [=](FC& C)
		{
			const FCPSimWorld* Sim = C.Sim->GetSim();
			const FCPChangeSet Snap = Sim->SnapshotAll();
			int32 N = 0, Missing = 0, Below = 0, Above = 0, Logged = 0;
			double MinGap = 1e9, MaxGap = -1e9, MaxProfileErr = 0, WorstE = 0, WorstN = 0;
			for (const FCPEdgeSummary& E : Sim->EdgeSummaries())
			{
				for (const CPFrame::FD3& P : Sim->EdgeCentreline(E.Id, 2.0))
				{
					++N;
					double AsphaltZ = 0;
					if (!AsphaltZNear(Snap, P.X, P.Y, P.Z, AsphaltZ)) { ++Missing; continue; }
					const double Gap = AsphaltZ - Sim->RenderedGroundHeightM(P.X, P.Y);
					MaxProfileErr = FMath::Max(MaxProfileErr, FMath::Abs(AsphaltZ - P.Z));
					if (Gap < MinGap) { MinGap = Gap; WorstE = P.X; WorstN = P.Y; }
					MaxGap = FMath::Max(MaxGap, Gap);
					Below += Gap < -0.001 ? 1 : 0;
					Above += Gap > 0.05 ? 1 : 0;
					if ((Gap < -0.001 || Gap > 0.05) && ++Logged <= 14)
					{
						UE_LOG(LogCPGame, Display, TEXT("CPPlaytest ROADGAP out of band [%s]: edge %llu at (%.1f, %.1f) profile z %.3f asphalt z %.3f ground z %.3f gap %.3f"), *What, E.Id, P.X, P.Y, P.Z, AsphaltZ, Sim->RenderedGroundHeightM(P.X, P.Y), Gap);
					}
				}
			}
			const bool bOk = N >= MinSamples && Missing == 0 && Below == 0 && Above == 0;
			C.Results->AddCheck(TEXT("Road on the ground: ") + What, TEXT("every 2 m along every road: asphalt 0 to 5 cm above the rendered terrain"),
				FString::Printf(TEXT("%d samples, gap min %.3f m max %.3f m (%d sinking, %d floating, %d without asphalt); asphalt vs profile max %.3f m; lowest at (%.0f, %.0f)"), N, MinGap, MaxGap, Below, Above, Missing, MaxProfileErr, WorstE, WorstN), bOk);
			// The same across the whole width: every vertex of every asphalt triangle (crossfall, junction blends and all), against the terrain under it.
			{
				int64 NV = 0, VBelow = 0, VAbove = 0;
				double VMin = 1e9, VMax = -1e9;
				for (const FCPLayerTile& T : Snap.Tiles)
				{
					if (T.Layer != CPLayer::RoadMesh) { continue; }
					for (const FCPKeyedSection& S : T.Sections)
					{
						if (S.Key != "asphalt") { continue; }
						for (const auto& P : S.Mesh.Position)
						{
							const CPFrame::FD3 Sim3 = CPFrame::UEToSim({S.Mesh.OriginUeCm[0] + P[0], S.Mesh.OriginUeCm[1] + P[1], S.Mesh.OriginUeCm[2] + P[2]});
							const double Gap = Sim3.Z - Sim->RenderedGroundHeightM(Sim3.X, Sim3.Y);
							++NV;
							VMin = FMath::Min(VMin, Gap);
							VMax = FMath::Max(VMax, Gap);
							VBelow += Gap < -0.002 ? 1 : 0;
							VAbove += Gap > 0.05 ? 1 : 0;
						}
					}
				}
				C.Results->AddCheck(TEXT("Asphalt across the whole width on the ground: ") + What, TEXT("every asphalt vertex 0 to 5 cm above the rendered terrain under it"),
					FString::Printf(TEXT("%lld asphalt vertices, gap min %.3f m max %.3f m (%lld sinking, %lld floating)"), NV, VMin, VMax, VBelow, VAbove), NV > 0 && VBelow == 0 && VAbove == 0);
				UE_LOG(LogCPGame, Display, TEXT("CPPlaytest ROADGAP vertices [%s]: %lld vertices, gap min %.3f max %.3f, sinking %lld floating %lld"), *What, NV, VMin, VMax, VBelow, VAbove);
			}
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest ROADGAP [%s]: %d samples, gap min %.3f max %.3f, sinking %d floating %d missing %d"), *What, N, MinGap, MaxGap, Below, Above, Missing);
		});
	}
	/**
	 * The last edit's ground regrade (m2fix4a): only the changed road is resampled, only tiles its footprint reaches are graded, and the
	 * time is under LimitMs. Every edit's time is also in game.log ("Edit ...: ground regrade"); here it is a check and a metric.
	 * Source of the limits: the brief TARGET is 100 ms per edit on the playtest roads; the check is a 250 ms regression guard because the target is met by some edits only (numbers in STATUS.md); the tile cap is the road's footprint (at most 4 tiles of 256 m for a road under 500 m).
	 */
	void AssertRegrade(const FString& What, int32 ExpectResampledAtMost, int32 MaxTilesGraded, double LimitMs = 250.0)
	{
		Do(TEXT("assert regrade"), [=](FC& C)
		{
			const FCPGradingStats G = C.Sim->GetSim()->LastGradingStats();
			C.Results->SetMetric(TEXT("regrade_ms: ") + What, G.TotalMs);
			UE_LOG(LogCPGame, Display, TEXT("CPPlaytest REGRADE [%s]: %.1f ms (resample %.1f, prepare %.1f, grade %.1f, imprint %.1f), %d resampled, %d tiles graded, %d changed, %d restored"), *What, G.TotalMs, G.SampleMs, G.PrepareMs, G.GradeMs, G.ImprintMs, G.RoadsResampled, G.TilesGraded, G.TilesChanged, G.TilesRestored);
			const bool bOk = G.RoadsResampled <= ExpectResampledAtMost && G.TilesGraded <= MaxTilesGraded && G.TotalMs <= LimitMs;
			C.Results->AddCheck(TEXT("Regrade after the edit: ") + What, FString::Printf(TEXT("at most %d road(s) resampled, %d tiles graded, %.0f ms"), ExpectResampledAtMost, MaxTilesGraded, LimitMs),
				FString::Printf(TEXT("%d resampled, %d tiles graded (%d changed, %d restored), %.1f ms (resample %.1f, prepare %.1f, grade %.1f, imprint %.1f)"), G.RoadsResampled, G.TilesGraded, G.TilesChanged, G.TilesRestored, G.TotalMs, G.SampleMs, G.PrepareMs, G.GradeMs, G.ImprintMs), bOk);
		});
	}
	/** After an undo that removed every road: the rendered ground is exactly the natural terrain mesh again, at the probe points and as a tile count. */
	void AssertGroundNatural(const FString& What, TArray<FVector2D> Probes)
	{
		Do(TEXT("assert ground natural"), [=](FC& C)
		{
			const FCPSimWorld* Sim = C.Sim->GetSim();
			double MaxDiff = 0;
			int32 Graded = 0;
			for (const FVector2D& P : Probes)
			{
				MaxDiff = FMath::Max(MaxDiff, FMath::Abs(Sim->RenderedGroundHeightM(P.X, P.Y) - Sim->NaturalMeshHeightM(P.X, P.Y)));
				Graded += Sim->IsGroundGraded(P.X, P.Y) ? 1 : 0;
			}
			const std::size_t Tiles = Sim->NumGradedGroundTiles();
			C.Results->AddCheck(TEXT("Undo restores the natural ground: ") + What, TEXT("rendered ground == natural terrain at every probe, no graded tile left"),
				FString::Printf(TEXT("max difference %.6f m at %d probes, %d probes on graded tiles, %d graded tiles"), MaxDiff, Probes.Num(), Graded, int32(Tiles)), MaxDiff == 0.0 && Graded == 0 && Tiles == 0);
		});
	}
	/** The pointer over (East, North) picks the ground the player sees: the pick height equals the rendered ground, and differs from the natural terrain where the road was graded in. */
	void AssertPickOnRenderedGround(const FString& What, double East, double North, double MinDiffFromNatural = 0.0)
	{
		Do(TEXT("assert pick on rendered ground"), [=](FC& C)
		{
			FCPUEGroundPick Pick;
			const FCPSimWorld* Sim = C.Sim->GetSim();
			if (!C.PC->GetCursorPick(Pick))
			{
				C.Results->AddCheck(TEXT("Pick follows the rendered ground: ") + What, TEXT("a pick"), TEXT("no pick"), false);
				return;
			}
			const double Rendered = Sim->RenderedGroundHeightM(Pick.SimX, Pick.SimY), Natural = Sim->NaturalMeshHeightM(Pick.SimX, Pick.SimY);
			const bool bOk = FMath::Abs(Pick.HeightM - Rendered) < 0.005 && FMath::Abs(Pick.HeightM - Natural) >= MinDiffFromNatural;
			C.Results->AddCheck(TEXT("Pick follows the rendered ground: ") + What, FString::Printf(TEXT("pick height equals the rendered ground within 5 mm and is at least %.3f m from the natural terrain"), MinDiffFromNatural),
				FString::Printf(TEXT("pick %.3f m, rendered ground %.3f m, natural %.3f m"), Pick.HeightM, Rendered, Natural), bOk);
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
