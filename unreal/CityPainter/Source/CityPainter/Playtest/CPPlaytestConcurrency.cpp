// Playtest scenarios for the ground regrade worker (m2fix5c, decision 3):
//  * ScenarioConcurrency (default run): edits made WHILE the worker still regrades the previous one (edit-while-pending,
//    undo-while-pending, rapid edit-edit-undo) and what the ENGINE mesh holds afterwards (last edit wins). Edits are submitted
//    straight through the tool session and the world subsystem (not with mouse clicks: a click takes several frames and the
//    worker would be idle again before the second edit). Each scenario checks that the previous regrade really was pending at the
//    moment of the second edit; a run where it was not fails (the scenario did not test concurrency).
//  * ScenarioScale (-CPPlaytestScale[=K], default K = 11 -> 228 roads; K = 22 -> 932): a connected lattice of roads with a ring of
//    long roads, built through the tool session, then 5 real-mouse edits (draw a road, wait for the ground, undo) with the median
//    and maximum of the edit call, worker time and ready time, and the machine load before and after.
#include "CPPlaytestConcurrency.h"

#include "CPPlaytestRoadSteps.h"

#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
using namespace CPPlaytestRoadSteps;

FCPPointerInput DownRay(FCPSimWorld& Sim, double X, double Y)
{
	FCPPointerInput P;
	P.OriginSim = {X, Y, Sim.HeightM(X, Y) + 300.0};
	P.DirSim = {0, 0, -1};
	P.MetresPerPixelPerMetre = 2.0 * FMath::Tan(FMath::DegreesToRadians(25.0)) / 900.0;
	return P;
}

/** One straight road through the tool session (snapping ON, so a start or end on a road end / node / road joins it) and the world subsystem: the same command path as the mouse. False when refused. */
bool SubmitStraight(FC& C, double X0, double Y0, double X1, double Y1, const char* RoadType = "residential")
{
	FCPSimWorld* Sim = C.Sim->GetSim();
	FCPToolSession* Tool = Sim ? Sim->ToolSession() : nullptr;
	if (!Tool) { return false; }
	Tool->SetRoadType(RoadType);
	const FCPToolModifiers Snap;
	FCPToolClickResult C0 = Tool->Click(DownRay(*Sim, X0, Y0), Snap);
	FCPToolFinishResult Fin;
	if (C0.bFinished) { Fin = std::move(C0.Finish); }
	else
	{
		FCPToolClickResult C1 = Tool->Click(DownRay(*Sim, X1, Y1), Snap);
		if (C1.bFinished && C1.Finish.bOk) { Fin = std::move(C1.Finish); }
		else if (C1.bAdded) { Fin = Tool->Finish(); }
	}
	if (!Fin.bOk) { Tool->Cancel(); return false; }
	return C.Sim->Submit(MoveTemp(Fin.Command)).bOk;
}

/** The sim's rendered ground and the engine's drawn ground mesh agree at every probe (last edit wins: what the player sees is the final state). */
void AssertEngineMatchesSim(FBuilder& B, const FString& What, TArray<FVector2D> Probes, double TolCm = 0.3)
{
	B.WaitGroundIdle(What);
	B.Do(TEXT("assert engine mesh equals the sim ground"), [=](FC& C)
	{
		const FCPSimWorld* Sim = C.Sim->GetSim();
		const UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
		double MaxCm = 0;
		int32 Read = 0;
		for (const FVector2D& P : Probes)
		{
			const CPFrame::FD3 Ue = CPFrame::SimToUE({P.X, P.Y, Sim->RenderedGroundHeightM(P.X, P.Y)});
			double Z = 0;
			if (R && R->SampleDrawnGroundZCm(Ue.X, Ue.Y, Z)) { ++Read; MaxCm = FMath::Max(MaxCm, FMath::Abs(Z - Ue.Z)); }
		}
		C.Results->AddCheck(TEXT("Last edit wins on the engine mesh: ") + What, FString::Printf(TEXT("the drawn ground mesh equals the sim's rendered ground within %.1f cm at every probe"), TolCm),
			FString::Printf(TEXT("max difference %.3f cm at %d of %d probes read from the engine mesh"), MaxCm, Read, Probes.Num()), Read == Probes.Num() && MaxCm <= TolCm);
	});
}

/** Waits for the ground worker by WALL clock (frames are not time in a fixed-step run). A timeout is a failed check. */
void WaitIdleWall(FBuilder& B, const FString& What, double Seconds)
{
	TSharedRef<double> Start = MakeShared<double>(0.0);
	B.Do(TEXT("start wall wait"), [Start](FC&) { *Start = FPlatformTime::Seconds(); });
	FCPPlaytestStep S;
	S.Label = TEXT("wait for the ground regrade (wall clock)");
	S.Frames = 1000000;
	S.Until = [Start, Seconds](FC& C) { return C.Sim->IsGroundIdle() || FPlatformTime::Seconds() - *Start > Seconds; };
	S.OnEnd = [What, Seconds](FC& C)
	{
		if (!C.Sim->IsGroundIdle()) { C.Results->AddCheck(TEXT("Ground regrade finished: ") + What, FString::Printf(TEXT("idle within %.0f s"), Seconds), TEXT("still running"), false); }
	};
	B.Steps.Add(MoveTemp(S));
	B.Wait(2);
}

/** Machine CPU load in percent (all processes), -1 when it cannot be read: one short PowerShell call, only at the start and end of a measurement. */
double MachineLoadPct()
{
	int32 Code = -1;
	FString Out, Err;
	FPlatformProcess::ExecProcess(TEXT("powershell.exe"), TEXT("-NoProfile -Command \"(Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average\""), &Code, &Out, &Err);
	return Code == 0 ? FCString::Atod(*Out.TrimStartAndEnd()) : -1.0;
}

double Median(TArray<double> V) { V.Sort(); return V.Num() ? V[V.Num() / 2] : 0.0; }

void ScenarioConcurrency(FBuilder& B)
{
	TSharedRef<bool> Pending = MakeShared<bool>(false);
	B.Do(TEXT("concurrency: start from an empty world"), [](FC& C)
	{
		const FStats S = Stats(C);
		C.Results->AddCheck(TEXT("Concurrency scenarios start from an empty world"), TEXT("0 nodes, 0 edges"), FString::Printf(TEXT("%d nodes, %d edges"), S.Nodes, S.Edges), S.Nodes == 0 && S.Edges == 0);
	});

	// Each pair of edits runs inside ONE frame callback, so the first regrade is certainly still queued or running at the second edit.
	// 1. Edit while pending: road A, then road B that T-joins A.
	B.Do(TEXT("edit A, then B while A regrades"), [Pending](FC& C)
	{
		const bool bA = SubmitStraight(C, -120, 0, 120, 0);
		*Pending = !C.Sim->IsGroundIdle();
		const bool bB = SubmitStraight(C, 0, -120, 0, 0);
		C.Results->AddCheck(TEXT("Edit-while-pending: A and B submitted"), TEXT("both accepted"), FString::Printf(TEXT("A %s, B %s"), bA ? TEXT("accepted") : TEXT("refused"), bB ? TEXT("accepted") : TEXT("refused")), bA && bB);
		C.Results->AddCheck(TEXT("Edit-while-pending: A's regrade really was pending when B was made"), TEXT("ground not idle at B's edit"), *Pending ? TEXT("pending") : TEXT("idle (nothing tested)"), *Pending);
	});
	AssertEngineMatchesSim(B, TEXT("A and B drawn without waiting"), {FVector2D(-100, 0), FVector2D(0, 0), FVector2D(100, 0), FVector2D(0, -100), FVector2D(0, -50), FVector2D(60, 40), FVector2D(-70, -40)});
	B.AssertRoadsOnGround(TEXT("edit-while-pending: both roads on the final ground"));
	B.CheckUndoDepth(TEXT("edit-while-pending: 2 commands"), 2);

	// 2. Undo while pending: road C (T onto A's end), then the undo in the same frame.
	B.Do(TEXT("edit C, undo while its regrade runs"), [Pending](FC& C)
	{
		const bool bC = SubmitStraight(C, -120, 0, -120, 100);
		*Pending = !C.Sim->IsGroundIdle();
		C.Sim->Undo();
		C.Results->AddCheck(TEXT("Undo-while-pending: C submitted, regrade pending at the undo"), TEXT("accepted, ground not idle at the undo"), FString::Printf(TEXT("C %s, %s"), bC ? TEXT("accepted") : TEXT("refused"), *Pending ? TEXT("pending") : TEXT("idle (nothing tested)")), bC && *Pending);
	});
	AssertEngineMatchesSim(B, TEXT("C drawn and undone without waiting"), {FVector2D(-120, 20), FVector2D(-120, 50), FVector2D(-120, 90), FVector2D(-110, 60)});
	B.AssertGroundNatural(TEXT("undo-while-pending: under C"), {FVector2D(-120, 90), FVector2D(-112, 80)});
	B.CheckUndoDepth(TEXT("undo-while-pending: back to 2 commands"), 2);

	// 3. Rapid edit, edit, undo: D, E (T onto D), undo E. The last edit wins: D stays, E's ground is natural again.
	B.Do(TEXT("edit D, edit E, undo E, no waiting"), [Pending](FC& C)
	{
		const bool bD = SubmitStraight(C, -200, -200, 200, -200);
		const bool P1 = !C.Sim->IsGroundIdle();
		const bool bE = SubmitStraight(C, 160, -240, 160, -200);
		const bool P2 = !C.Sim->IsGroundIdle();
		C.Sim->Undo();
		*Pending = P1 && P2 && !C.Sim->IsGroundIdle();
		C.Results->AddCheck(TEXT("Rapid edit-edit-undo: D, E submitted, regrades pending at E and at the undo"), TEXT("both accepted, ground not idle at E, the undo and after it"),
			FString::Printf(TEXT("D %s, E %s, pending %s"), bD ? TEXT("accepted") : TEXT("refused"), bE ? TEXT("accepted") : TEXT("refused"), *Pending ? TEXT("yes") : TEXT("no (nothing tested)")), bD && bE && *Pending);
	});
	AssertEngineMatchesSim(B, TEXT("D, E, undo E without waiting"), {FVector2D(-150, -200), FVector2D(0, -200), FVector2D(150, -200), FVector2D(160, -240), FVector2D(160, -220), FVector2D(165, -230)});
	B.AssertGroundNatural(TEXT("rapid edit-edit-undo: under E only"), {FVector2D(160, -240), FVector2D(166, -238)});
	B.AssertRoadsOnGround(TEXT("rapid edit-edit-undo: A, B and D on the final ground"));
	B.CheckUndoDepth(TEXT("rapid edit-edit-undo: 3 commands (A, B, D)"), 3);

	// Back to an empty world, exact undo count, nothing left in the engine.
	B.Do(TEXT("undo all"), [](FC& C) { for (int32 I = 0; I < 3; ++I) { C.Sim->Undo(); } });
	B.WaitGroundIdle(TEXT("all undone"));
	B.CheckUndoDepth(TEXT("concurrency scenarios: all undone"), 0);
	B.AssertGroundNatural(TEXT("concurrency scenarios: world empty again"), {FVector2D(-100, 0), FVector2D(0, -50), FVector2D(0, -200), FVector2D(150, -200)});
}

void ScenarioScale(FBuilder& B, int32 K)
{
	const double Spacing = 90.0, Half = (K - 1) * Spacing / 2.0, Ring = Half + 90.0;
	TArray<FVector4> Roads;   // x0, y0, x1, y1
	auto Lat = [&](int32 I, int32 J) { return FVector2D(-Half + I * Spacing, -Half + J * Spacing); };
	for (int32 J = 0; J < K; ++J) { for (int32 I = 0; I < K; ++I)
	{
		if (I > 0) { Roads.Add(FVector4(Lat(I - 1, J).X, Lat(I - 1, J).Y, Lat(I, J).X, Lat(I, J).Y)); }
		if (J > 0) { Roads.Add(FVector4(Lat(I, J - 1).X, Lat(I, J - 1).Y, Lat(I, J).X, Lat(I, J).Y)); }
	} }
	const int32 LatticeRoads = Roads.Num();
	Roads.Add(FVector4(-Ring, -Ring, Ring, -Ring)); Roads.Add(FVector4(Ring, -Ring, Ring, Ring)); Roads.Add(FVector4(Ring, Ring, -Ring, Ring)); Roads.Add(FVector4(-Ring, Ring, -Ring, -Ring));
	Roads.Add(FVector4(-Ring, -Ring, Lat(0, K / 2).X, Lat(0, K / 2).Y)); Roads.Add(FVector4(Ring, -Ring, Lat(K / 2, 0).X, Lat(K / 2, 0).Y));
	Roads.Add(FVector4(Ring, Ring, Lat(K - 1, K / 2).X, Lat(K - 1, K / 2).Y)); Roads.Add(FVector4(-Ring, Ring, Lat(K / 2, K - 1).X, Lat(K / 2, K - 1).Y));
	const int32 Total = Roads.Num();
	TSharedRef<double> LoadBefore = MakeShared<double>(-1.0), LoadAfter = MakeShared<double>(-1.0);
	TSharedRef<int32> Failed = MakeShared<int32>(0);

	B.Do(TEXT("scale: machine load before"), [LoadBefore](FC&) { *LoadBefore = MachineLoadPct(); });
	// Build the network: 8 roads per frame through the tool session; the worker queue is waited out by wall clock afterwards.
	// A road that crosses another is joined by the tool's snapping off: they are plain crossings (no junction), enough for the ground and the cache.
	B.Add(TEXT("scale: build the road network"), (Total + 7) / 8, [Roads, Failed](FC& C, int32 Frame)
	{
		for (int32 I = Frame * 8; I < FMath::Min((Frame + 1) * 8, Roads.Num()); ++I)
		{
			const FVector4& R = Roads[I];
			if (!SubmitStraight(C, R.X, R.Y, R.Z, R.W, I >= Roads.Num() - 8 ? "b_road" : "residential")) { ++*Failed; }
		}
	});
	B.Do(TEXT("scale: network built"), [Failed, Total](FC& C)
	{
		const FStats S = Stats(C);
		C.Results->SetMetric(TEXT("scale: roads built"), S.Edges);
		C.Results->AddCheck(TEXT("Scale: a network of at least 225 roads is in the engine"), FString::Printf(TEXT(">= 225 edges, all %d submissions accepted"), Total), FString::Printf(TEXT("%d edges, %d submissions refused"), S.Edges, *Failed), S.Edges >= 225 && *Failed == 0);
	});
	WaitIdleWall(B, TEXT("scale: network"), 900.0);
	B.Shot(TEXT("40_scale_network"));
	B.View(450.0, 0.0, 0.6);

	// Five measured edits with the real mouse: draw a short road beside a lattice junction, wait for the ground, undo, wait.
	TSharedRef<int32> First = MakeShared<int32>(0);
	B.Do(TEXT("scale: note the first measured edit"), [First](FC& C) { *First = C.Sim->GroundTimings().Num(); });
	B.ShiftDown();
	for (int32 Rep = 0; Rep < 5; ++Rep)
	{
		const double X = Lat(K / 2, K / 2).X + 20.0 + Rep * 3.0, Y = Lat(K / 2, K / 2).Y + 20.0;
		B.Click(X, Y);
		B.Click(X + 30.0, Y + 25.0);
		B.Press(EKeys::Enter);
		WaitIdleWall(B, FString::Printf(TEXT("scale edit %d"), Rep + 1), 120.0);
		B.Chord(EKeys::LeftControl, EKeys::Z);
		WaitIdleWall(B, FString::Printf(TEXT("scale undo %d"), Rep + 1), 120.0);
	}
	B.ShiftUp();
	B.Do(TEXT("scale: machine load after"), [LoadAfter](FC&) { *LoadAfter = MachineLoadPct(); });
	B.Do(TEXT("scale: median and max of the 5 edits (and their 5 undos)"), [First, LoadBefore, LoadAfter, K](FC& C)
	{
		const TArray<FCPGroundTimingRecord>& H = C.Sim->GroundTimings();
		const TArray<double>& E = C.Sim->EditUpdateMs();
		TArray<double> Worker, Ready, Call, Slice;
		for (int32 I = *First; I < H.Num(); ++I)
		{
			Worker.Add(H[I].ExecuteMs); Ready.Add(H[I].ReadyMs); Slice.Add(H[I].MaxApplySliceMs);
			if (I < E.Num()) { Call.Add(E[I]); }
		}
		auto Max = [](const TArray<double>& V) { double M = 0; for (double X : V) { M = FMath::Max(M, X); } return M; };
		const FStats S = Stats(C);
		const double WMed = Median(Worker), WMax = Max(Worker), RMed = Median(Ready), RMax = Max(Ready), CMed = Median(Call), CMax = Max(Call), SMax = Max(Slice);
		C.Results->SetMetric(TEXT("scale: worker_ms median"), WMed); C.Results->SetMetric(TEXT("scale: worker_ms max"), WMax);
		C.Results->SetMetric(TEXT("scale: ready_ms median"), RMed); C.Results->SetMetric(TEXT("scale: ready_ms max"), RMax);
		C.Results->SetMetric(TEXT("scale: edit_call_ms median"), CMed); C.Results->SetMetric(TEXT("scale: edit_call_ms max"), CMax);
		C.Results->SetMetric(TEXT("scale: apply_worst_frame_ms"), SMax);
		C.Results->SetMetric(TEXT("scale: machine load % before"), *LoadBefore); C.Results->SetMetric(TEXT("scale: machine load % after"), *LoadAfter);
		UE_LOG(LogCPGame, Display, TEXT("CPPlaytest SCALE: K %d, %d edges, %d measured regrades (5 edits + 5 undos): worker median %.0f max %.0f ms; ready median %.0f max %.0f ms; edit call median %.1f max %.1f ms; worst apply frame %.1f ms; machine load %.0f%% before, %.0f%% after"),
			K, S.Edges, Worker.Num(), WMed, WMax, RMed, RMax, CMed, CMax, SMax, *LoadBefore, *LoadAfter);
		// The owner's limits (decision 1 of m2fix5c): worker regrade <= 300 ms median and <= 500 ms max; edit call <= 100 ms; no apply frame over 33 ms.
		C.Results->AddCheck(TEXT("Scale: worker regrade per edit"), TEXT("median <= 300 ms, max <= 500 ms over 5 edits and 5 undos at >= 225 roads"),
			FString::Printf(TEXT("%d roads: median %.0f ms, max %.0f ms (machine load %.0f%% before, %.0f%% after)"), S.Edges, WMed, WMax, *LoadBefore, *LoadAfter), Worker.Num() >= 10 && WMed <= 300.0 && WMax <= 500.0);
		C.Results->AddCheck(TEXT("Scale: edit call and apply frame"), TEXT("edit call max <= 100 ms, worst apply frame <= 33 ms"), FString::Printf(TEXT("edit call median %.1f max %.1f ms, worst apply frame %.1f ms"), CMed, CMax, SMax), CMax <= 100.0 && SMax <= 33.0);
	});
	// The undone edits leave the network as it was: the world is emptied for the scenarios that follow.
	B.Do(TEXT("scale: undo the network"), [](FC& C) { while (C.Sim->GetSim()->GraphStats().UndoDepth > 0) { C.Sim->Undo(); } });
	WaitIdleWall(B, TEXT("scale: network undone"), 900.0);
	B.CheckGraph(TEXT("scale: network undone, world empty"), 0, 0, TEXT(""));
}
}  // namespace

void AppendCPPlaytestConcurrency(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	ScenarioConcurrency(B);
}

void AppendCPPlaytestScale(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	int32 K = 11;
	FParse::Value(FCommandLine::Get(), TEXT("CPPlaytestScale="), K);
	B.View(1500.0, 0.0, 0.9);
	ScenarioScale(B, FMath::Clamp(K, 3, 24));
}
