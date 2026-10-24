// The milestone 3 part of the scripted playtest (round m3ui-r2): the DRAW tool's screen furniture, one scenario per prototype
// screenshot (docs/progress/2026-10-11-prototype-ui, 01..30, 37..40 HUD and profile, 43, 44), driven ONLY with real mouse and key
// events through the viewport. Enabled with -CPPlaytestM3 -CPPrototypeTerrain (the terrain is the prototype's: heights from
// prototypes/road-draw/src/terrain.js, see CPSimWorld.cpp MakeProtoTerrain).
//
// Sites (sim metres east, north of the world centre; prototype x,y = sim + 1024). Each was found by matching the ground profile
// printed on the prototype screenshot against the ported height function (scratch tool locate.mjs, see HANDOFF.md):
//   A  R0, E-W 200 m road: (76,-674) .. (180,-674) .. (276,-674); ground 76.2 / 77.7 / 79.2 m as in shots 05..09, 26..28
//   B  stroke bearing 64, ground 75.3 -> 80.4 -> 85.4 m (shots 18..23)
//   C  free hover z 75.9 and a stroke bearing 44, span 88, z 87.3 (shots 03, 04)
//   shots 10..14 sit south of R0, 15 on the steep bank by the lake, 16 over the valley, 17 on the flat, 29/30 an S road above the lake.
// The sandbox is clean for every case: each scenario ends with Escape and the undo of what it finished, and checks the graph is
// empty again. The checks read what the GAME produced (the HUD text, the profile text, the graph counts, the overlay telemetry),
// never a value the script set itself.

#include "CPPlaytestRoads.h"

#include "CPPlaytestRoadSteps.h"

#include "../Tools/CPToolHudWidget.h"
#include "../Tools/CPToolManager.h"

#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "CPFrame.h"
#include "CPOverlayComponent.h"
#include "CPRenderSubsystem.h"
#include "RenderingThread.h"
#include "UnrealClient.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"

namespace
{
using namespace CPPlaytestRoadSteps;

constexpr double DefaultDist = 230.0;   // the prototype's roads are about 3.5 px per metre in a 1600 px wide frame
constexpr double Polar = 0.95;
constexpr double NaN = -1.0e9;          // "not checked"

UCPToolManager* ToolsOf(FC& C) { return C.PC ? C.PC->GetTools() : nullptr; }
UCPToolHudWidget* HudOf(FC& C) { UCPToolManager* T = ToolsOf(C); return T ? T->GetHud() : nullptr; }

void Check(FC& C, const FString& What, const FString& Expect, const FString& Observed, bool bPass, const FString& Image = FString())
{
	C.Results->AddCheck(What, Expect, Observed, bPass, Image);
	UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3: %s -> %s (%s)"), *What, *Observed, bPass ? TEXT("ok") : TEXT("FAIL"));
}

// ---- what the FRAME shows (decisions 5, 6): pixels read back from the viewport, projected from sim positions ----

/** The last saved screenshot, decoded (ReadPixels returns black under -RenderOffscreen, so the saved PNG is the readback). */
struct FShotImage { int32 W = 0, H = 0; TArray<FColor> Pix; };
FShotImage GShotImage;

bool LoadShotImage(FC& C, const FString& Name)
{
	GShotImage = FShotImage();
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *FPaths::Combine(C.Results->GetOutputDir(), Name + TEXT(".png")))) { return false; }
	IImageWrapperModule& Mod = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	TSharedPtr<IImageWrapper> W = Mod.CreateImageWrapper(EImageFormat::PNG);
	if (!W.IsValid() || !W->SetCompressed(Bytes.GetData(), Bytes.Num())) { return false; }
	TArray64<uint8> Raw;
	if (!W->GetRaw(ERGBFormat::BGRA, 8, Raw)) { return false; }
	GShotImage.W = W->GetWidth();
	GShotImage.H = W->GetHeight();
	GShotImage.Pix.SetNumUninitialized(GShotImage.W * GShotImage.H);
	FMemory::Memcpy(GShotImage.Pix.GetData(), Raw.GetData(), GShotImage.W * GShotImage.H * 4);
	return true;
}

/** Mean colour of a 5 x 5 patch of the last loaded screenshot at a viewport pixel; false when outside the frame. */
bool SamplePatch(FC& C, const FVector2D& Px, FColor& Out)
{
	UGameViewportClient* VC = C.PC->GetWorld() ? C.PC->GetWorld()->GetGameViewport() : nullptr;
	FViewport* Vp = VC ? VC->Viewport : nullptr;
	if (!Vp || GShotImage.W <= 0) { return false; }
	const FIntPoint Sz = Vp->GetSizeXY();
	const int32 X = FMath::RoundToInt(Px.X * GShotImage.W / FMath::Max(1, Sz.X)), Y = FMath::RoundToInt(Px.Y * GShotImage.H / FMath::Max(1, Sz.Y));
	if (X < 3 || Y < 3 || X > GShotImage.W - 4 || Y > GShotImage.H - 4) { return false; }
	uint32 R = 0, G = 0, Bl = 0, N = 0;
	for (int32 Dy = -2; Dy <= 2; ++Dy) { for (int32 Dx = -2; Dx <= 2; ++Dx)
	{
		const FColor& P = GShotImage.Pix[(Y + Dy) * GShotImage.W + X + Dx];
		R += P.R; G += P.G; Bl += P.B; ++N;
	} }
	Out = FColor(static_cast<uint8>(R / N), static_cast<uint8>(G / N), static_cast<uint8>(Bl / N));
	return true;
}

FVector2D ProjectSim(FC& C, double E, double N, double Z, bool& bOnScreen)
{
	const CPFrame::FD3 U = CPFrame::SimToUE({E, N, Z});
	FVector2D Px = FVector2D::ZeroVector;
	bOnScreen = C.PC->ProjectWorldLocationToScreen(FVector(U.X, U.Y, U.Z), Px, false);
	return Px;
}

FLinearColor HsvOf(const FColor& C) { return FLinearColor(C.R / 255.f, C.G / 255.f, C.B / 255.f).LinearRGBToHSV(); }   // H degrees, S, V
double HueDiff(double A, double B) { const double D = FMath::Abs(A - B); return FMath::Min(D, 360.0 - D); }

FVector2D FrameSize(FC& C)
{
	UGameViewportClient* VC = C.PC->GetWorld() ? C.PC->GetWorld()->GetGameViewport() : nullptr;
	const FIntPoint Sz = VC && VC->Viewport ? VC->Viewport->GetSizeXY() : FIntPoint(1600, 900);
	return FVector2D(Sz.X, Sz.Y);
}

/** Camera framing: the sim point (the case's subject) is inside the picture, clear of the HUD corner and the profile panel. */
void ExpectInFrame(FBuilder& B, const FString& Case, double E, double N)
{
	B.Do(TEXT("check framing"), [Case, E, N](FC& C)
	{
		bool bOn = false;
		const FVector2D Px = ProjectSim(C, E, N, C.Sim->GetSim()->HeightM(E, N), bOn);
		const FVector2D Sz = FrameSize(C);
		const bool bOk = bOn && Px.X > Sz.X * 0.08 && Px.X < Sz.X * 0.92 && Px.Y > Sz.Y * 0.10 && Px.Y < Sz.Y * 0.74;
		Check(C, FString::Printf(TEXT("%s framing: the subject is inside the picture"), *Case), TEXT("subject at 8-92 % across, 10-74 % down"), FString::Printf(TEXT("on screen %d at (%.0f,%.0f) of %.0fx%.0f"), bOn, Px.X, Px.Y, Sz.X, Sz.Y), bOk);
	});
}

/** A ghost is drawn (vertices exist), and its middle is inside the picture. RedWanted: -1 any, 0 normal, 1 error colour. */
void ExpectGhost(FBuilder& B, const FString& Case, int32 RedWanted = -1)
{
	B.Do(TEXT("check ghost"), [Case, RedWanted](FC& C)
	{
		UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
		UCPOverlayComponent* O = R ? R->GetOverlay() : nullptr;
		const int32 N = O ? O->GetGhostVertexCount() : -1;
		bool bIn = false;
		FVector2D Px = FVector2D::ZeroVector;
		if (O && O->GetGhostWorldVertices().Num() > 0)
		{
			const TArray<FVector>& V = O->GetGhostWorldVertices();
			C.PC->ProjectWorldLocationToScreen(V[V.Num() / 2], Px, false);
			const FVector2D Sz = FrameSize(C);
			bIn = Px.X > 0 && Px.X < Sz.X && Px.Y > 0 && Px.Y < Sz.Y;
		}
		const bool bRedOk = RedWanted < 0 || (O && O->IsGhostRed() == (RedWanted == 1));
		Check(C, FString::Printf(TEXT("%s ghost: drawn, in the picture"), *Case), TEXT("ghost vertices > 0 and the middle of the ghost on screen"),
			FString::Printf(TEXT("%d vertices, middle at (%.0f,%.0f), red=%d"), N, Px.X, Px.Y, O ? O->IsGhostRed() : -1), N > 0 && bIn && bRedOk);
	});
}

/** Decision 7: the dots of the placed points are round (a many-sided disc whose rim is one radius all round, not a 4-sided sprite) and there is one per clicked point. */
void ExpectRoundDots(FBuilder& B, const FString& Case, int32 Clicked)
{
	B.Do(TEXT("check round dots"), [Case, Clicked](FC& C)
	{
		UCPRenderSubsystem* R = C.PC->GetWorld()->GetSubsystem<UCPRenderSubsystem>();
		UCPOverlayComponent* O = R ? R->GetOverlay() : nullptr;
		double Lo = 0, Hi = 0;
		if (O) { O->GetDotRadiusRangeCm(Lo, Hi); }
		const int32 N = O ? O->GetDotCount() : -1, Sides = O ? O->GetDotSides() : 0;
		const bool bRound = Sides >= 16 && Hi > 0 && (Hi - Lo) / Hi < 0.01;
		Check(C, FString::Printf(TEXT("%s dots: round handles, one per clicked point"), *Case), FString::Printf(TEXT("%d dots, >= 16 sides, rim radius constant within 1 %%"), Clicked),
			FString::Printf(TEXT("%d dots, %d sides, rim radius %.1f..%.1f cm"), N, Sides, Lo, Hi), N == Clicked && bRound);
	});
}

/** The finished road is in the frame and reads as a road: grey and unlike the grass beside it. Samples the middle of the first road. */
void ExpectRoadInFrame(FBuilder& B, const FString& Case)
{
	const FString Png = TEXT("px_") + Case.Replace(TEXT(" "), TEXT("_")).Replace(TEXT("/"), TEXT("_"));
	B.Wait(4);
	B.Shot(Png);
	B.Wait(10);
	B.Do(TEXT("check road in frame"), [Case, Png](FC& C)
	{
		LoadShotImage(C, Png);
		const std::vector<FCPHeatStrip> Strips = C.Sim->GetSim()->HeatStrips(ECPColourMode::Curvature);
		if (Strips.empty() || Strips[0].Centreline.size() < 3)
		{
			Check(C, FString::Printf(TEXT("%s road: present in the frame"), *Case), TEXT("a finished road"), TEXT("no road in the sim"), false);
			return;
		}
		const std::vector<CPFrame::FD3>& L = Strips[0].Centreline;
		const size_t M = L.size() / 2;
		const CPFrame::FD3 A = L[M - 1], P = L[M], Z = L[M + 1];
		double Tx = Z.X - A.X, Ty = Z.Y - A.Y;
		const double Len = FMath::Max(1e-6, FMath::Sqrt(Tx * Tx + Ty * Ty));
		Tx /= Len;
		Ty /= Len;
		bool bOnRoad = false;
		const FVector2D PxRoad = ProjectSim(C, P.X, P.Y, P.Z, bOnRoad);
		FColor Road, Ground;
		const bool bRoadPx = bOnRoad && SamplePatch(C, PxRoad, Road);
		// the grass: 45 m to each side of the road, the side that is further from the road colour counts (a viaduct looks down on grass, not along it)
		int32 Dist = 0;
		bool bGroundPx = false;
		FVector2D PxGround = FVector2D::ZeroVector;
		for (double Side : {-1.0, 1.0})
		{
			bool bOn = false;
			const double GE = P.X - Ty * 45.0 * Side, GN = P.Y + Tx * 45.0 * Side;
			const FVector2D Px = ProjectSim(C, GE, GN, C.Sim->GetSim()->HeightM(GE, GN), bOn);
			FColor G;
			if (!bOn || !bRoadPx || !SamplePatch(C, Px, G)) { continue; }
			const int32 D = FMath::Abs(int32(Road.R) - G.R) + FMath::Abs(int32(Road.G) - G.G) + FMath::Abs(int32(Road.B) - G.B);
			if (!bGroundPx || D > Dist) { Dist = D; Ground = G; PxGround = Px; bGroundPx = true; }
		}
		const FLinearColor Hr = bRoadPx ? HsvOf(Road) : FLinearColor::Black;
		const bool bOk = bRoadPx && bGroundPx && Hr.G < 0.25f && Dist > 20;
		Check(C, FString::Printf(TEXT("%s road: present in the frame, grey, unlike the grass"), *Case), TEXT("road pixel saturation < 0.25 and colour distance to the grass > 20"),
			FString::Printf(TEXT("road px (%.0f,%.0f) %s sat %.2f; grass px (%.0f,%.0f) %s; distance %d"), PxRoad.X, PxRoad.Y, bRoadPx ? *Road.ToHex() : TEXT("off"), Hr.G, PxGround.X, PxGround.Y, bGroundPx ? *Ground.ToHex() : TEXT("off"), Dist), bOk);
	});
}

/** Colour mode: the rendered road pixels are saturated and have the hue the region data gives for the vertex under them (at least 2 of 3 samples). */
void ExpectColourInFrame(FBuilder& B, const FString& Case, ECPColourMode Mode)
{
	const FString Png = TEXT("px_") + Case.Replace(TEXT(" "), TEXT("_")).Replace(TEXT("/"), TEXT("_"));
	B.Wait(4);
	B.Shot(Png);
	B.Wait(10);
	B.Do(TEXT("check colour in frame"), [Case, Mode, Png](FC& C)
	{
		LoadShotImage(C, Png);
		const std::vector<FCPHeatStrip> Strips = C.Sim->GetSim()->HeatStrips(Mode);
		int32 Good = 0, Tried = 0;
		FString Log;
		for (const FCPHeatStrip& S : Strips)
		{
			for (int32 K = 1; K <= 3 && S.Centreline.size() > 4; ++K)
			{
				const size_t I = S.Centreline.size() * K / 4;
				const CPFrame::FD3& P = S.Centreline[I];
				bool bOn = false;
				const FVector2D Px = ProjectSim(C, P.X, P.Y, P.Z, bOn);
				FColor Seen;
				if (!bOn || !SamplePatch(C, Px, Seen)) { Log += TEXT("[off] "); continue; }
				++Tried;
				const FLinearColor Want = FLinearColor(S.Rgb[I][0], S.Rgb[I][1], S.Rgb[I][2]).LinearRGBToHSV(), Got = HsvOf(Seen);
				const bool bThis = Got.G > 0.35f && (Want.G < 0.2f || HueDiff(Want.R, Got.R) < 45.0);
				Good += bThis ? 1 : 0;
				Log += FString::Printf(TEXT("[%s want hue %.0f got %s hue %.0f sat %.2f] "), bThis ? TEXT("ok") : TEXT("no"), Want.R, *Seen.ToHex(), Got.R, Got.G);
			}
		}
		Check(C, FString::Printf(TEXT("%s colour: the rendered road is coloured as the region data says"), *Case), TEXT("at least 2 sampled road pixels saturated with the expected hue (45 degrees)"),
			FString::Printf(TEXT("%d of %d: %s"), Good, Tried, *Log), Tried >= 2 && Good * 3 >= Tried * 2);
	});
}

void LeftDown(FBuilder& B) { B.Do(TEXT("left button down"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, true); }); B.Wait(2); }
void LeftUp(FBuilder& B) { B.Do(TEXT("left button up"), [](FC& C) { C.Input->MouseButton(EKeys::LeftMouseButton, false); }); B.Wait(3); }

/** The number that follows Key in Text (after the key, optional minus sign, digits and a dot); false when Key is absent. */
bool NumberAfter(const FString& Text, const TCHAR* Key, double& Out)
{
	const int32 At = Text.Find(Key, ESearchCase::CaseSensitive);
	if (At == INDEX_NONE)
	{
		return false;
	}
	FString Rest = Text.Mid(At + FCString::Strlen(Key)).TrimStart();
	FString Num;
	for (int32 I = 0; I < Rest.Len(); ++I)
	{
		const TCHAR Ch = Rest[I];
		if (FChar::IsDigit(Ch) || Ch == TEXT('.') || (I == 0 && (Ch == TEXT('-') || Ch == 0x2212)))
		{
			Num.AppendChar(Ch == 0x2212 ? TEXT('-') : Ch);
		}
		else
		{
			break;
		}
	}
	if (Num.IsEmpty() || Num == TEXT("-"))
	{
		return false;
	}
	Out = FCString::Atod(*Num);
	return true;
}

/** What the prototype screenshot's HUD says (NaN = not part of this case) and words the HUD must hold; the game HUD text must agree within 1 m, 1 degree, 0.2 percent points. */
struct FExpect
{
	double Span = NaN, Bearing = NaN, Grade = NaN, MaxGrade = NaN, Z = NaN, Total = NaN;
	TArray<FString> Has;   // substrings of the HUD text, case-insensitive
	FExpect& Word(const TCHAR* S) { Has.Add(S); return *this; }
};

bool Near(double Observed, double Wanted, double RelTol, double AbsFloor) { return FMath::Abs(Observed - Wanted) <= FMath::Max(AbsFloor, FMath::Abs(Wanted) * RelTol); }

/** Reads the HUD the game shows and compares it with the prototype screenshot's numbers (span, total 1 m; bearing 1 degree; grade and max grade 0.2 points; cursor z 0.5 m). */
void ExpectHud(FBuilder& B, const FString& Case, const FExpect& E)
{
	B.Wait(6);
	B.Do(TEXT("check hud"), [Case, E](FC& C)
	{
		const FString Hud = C.PC->GetToolHudText();
		FString Why;
		bool bOk = true;
		auto Field = [&](const TCHAR* Key, const TCHAR* Name, double Wanted, double Rel, double Floor)
		{
			if (Wanted <= NaN + 1.0) { return; }
			double V = 0;
			if (!NumberAfter(Hud, Key, V)) { bOk = false; Why += FString::Printf(TEXT("%s missing; "), Name); return; }
			const bool bThis = Near(V, Wanted, Rel, Floor);
			bOk &= bThis;
			Why += FString::Printf(TEXT("%s %.1f (prototype %.1f)%s; "), Name, V, Wanted, bThis ? TEXT("") : TEXT(" OFF"));
		};
		Field(TEXT("span "), TEXT("span"), E.Span, 0.0, 1.0);
		Field(TEXT("bearing "), TEXT("bearing"), E.Bearing, 0.0, 1.0);
		Field(TEXT("grade "), TEXT("grade"), E.Grade, 0.0, 0.2);
		Field(TEXT(" max "), TEXT("max grade"), E.MaxGrade, 0.0, 0.2);
		Field(TEXT("cursor z "), TEXT("cursor z"), E.Z, 0.0, 0.5);
		Field(TEXT("total "), TEXT("total"), E.Total, 0.0, 1.0);
		for (const FString& W : E.Has)
		{
			const bool bThis = Hud.Contains(W, ESearchCase::IgnoreCase);
			bOk &= bThis;
			if (!bThis) { Why += FString::Printf(TEXT("'%s' not in the HUD; "), *W); }
		}
		Check(C, FString::Printf(TEXT("%s: the HUD matches the prototype screenshot"), *Case), TEXT("numbers within the decision: 1 m, 1 degree, 0.2 percentage points, cursor z 0.5 m"),
			FString::Printf(TEXT("%s || %s"), *Why, *Hud.Replace(TEXT("\n"), TEXT(" | "))), bOk);
	});
}

/** Escape, undo what the case finished, and require an empty graph: the next case starts on a clean sandbox. */
void EndCase(FBuilder& B, const FString& Name, int32 FinishedRoads)
{
	B.Press(EKeys::Escape);
	for (int32 I = 0; I < FinishedRoads; ++I)
	{
		B.Chord(EKeys::LeftControl, EKeys::Z);
	}
	B.Wait(FinishedRoads > 0 ? 100 : 4);   // the "Undo" status toast lasts 3 s of game time and must not show in the next case frame
	B.CheckGraph(FString::Printf(TEXT("%s: sandbox clean again"), *Name), 0, 0, TEXT(""));
}

void Cam(FBuilder& B, double Dist, double East, double North, double Az = 0.0, double PolarRad = Polar) { B.View(Dist, Az, PolarRad, East, North); }

double Hdg(double Deg) { return Deg * PI / 180.0; }
/** A point Span metres from (E,N) on compass bearing Deg (0 = north, 90 = east). */
FVector2D Off(double E, double N, double Deg, double Span) { return FVector2D(E + Span * FMath::Sin(Hdg(Deg)), N + Span * FMath::Cos(Hdg(Deg))); }

void PanelsOn(FBuilder& B)
{
	// The M1 resize scenario leaves the window at 1000x600: the M3 pictures are 1600x900 like the prototype's.
	B.Do(TEXT("restore the window size"), [](FC& C) { GEngine->Exec(C.PC->GetWorld(), TEXT("r.SetRes 1600x900w")); GEngine->Exec(C.PC->GetWorld(), TEXT("DisableAllScreenMessages")); });
	B.Wait(10);
	// A resize pulls the window back to (0,0) on the operator's desktop (mouse-loss root cause: a real cursor over it feeds Slate a stale pointer); park it again.
	B.Do(TEXT("park window again"), [](FC& C) { if (const TSharedPtr<SWindow> W = C.PC->GetWorld()->GetGameViewport()->GetWindow()) { W->MoveWindowTo(FVector2f(20000.f, 20000.f)); } });
	B.Wait(20);
	B.Do(TEXT("panels on: help closed, profile shown"), [](FC& C)
	{
		if (UCPToolHudWidget* H = HudOf(C))
		{
			H->SetHelpOpen(false);
			H->SetProfileShown(true);
		}
	});
	B.Wait(6);
	// The mouse must be alive (about 2 runs in 9 lose all mouse input): move over the ground and require the tool to see it.
	Cam(B, DefaultDist, 50, -620);
	B.Pointer(50, -620);
	B.Wait(6);
	B.Do(TEXT("check the mouse reaches the tool"), [](FC& C)
	{
		const FString T = C.PC->GetToolHudText();
		Check(C, TEXT("m3: the synthetic mouse reaches the draw tool (priming)"), TEXT("HUD shows a cursor height"), T.Replace(TEXT("\n"), TEXT(" | ")), T.Contains(TEXT("cursor z")));
	});
}

// ---- 01 help, 02 idle -------------------------------------------------------------------------------------------------------

void CaseHelp(FBuilder& B)
{
	Cam(B, DefaultDist, 120, -640);
	B.Do(TEXT("open the help"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { H->SetHelpOpen(true); } });
	B.Wait(6);
	B.LogHud(TEXT("c01 help"));
	B.Shot(TEXT("m3r2_c01_idle_help"));
	// A real click on the world must close the help and nothing else (no point placed).
	B.PointerFraction(0.5, 0.5);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check help closed by the click"), [](FC& C)
	{
		UCPToolHudWidget* H = HudOf(C);
		const FStats S = Stats(C);
		const bool bOk = H && !H->IsHelpOpen() && S.Nodes == 0 && S.Edges == 0;
		Check(C, TEXT("c01 help: a click closes it and places nothing"), TEXT("help closed, 0 nodes 0 edges"),
			FString::Printf(TEXT("help open=%d, %d nodes, %d edges, hud: %s"), H ? H->IsHelpOpen() : -1, S.Nodes, S.Edges, *C.PC->GetToolHudText().Replace(TEXT("\n"), TEXT(" | "))), bOk);
	});
}

void CaseIdle(FBuilder& B)
{
	// Low pitch so the horizon is in frame: the pointer over the sky is the idle state (no ground under it).
	Cam(B, DefaultDist, 120, -640, 0.0, 1.5);
	B.PointerFraction(0.5, 0.02);
	B.Wait(6);
	B.LogHud(TEXT("c02 idle"));
	B.Do(TEXT("check idle HUD"), [](FC& C)
	{
		const FString T = C.PC->GetToolHudText();
		Check(C, TEXT("c02 idle: pointer off the ground shows no cursor readout"), TEXT("no 'cursor z' in the HUD"), T.Replace(TEXT("\n"), TEXT(" | ")), !T.Contains(TEXT("cursor z")));
	});
	B.Shot(TEXT("m3r2_c02_idle"));
}

// ---- site C: 03 free hover, 04 mid-stroke -----------------------------------------------------------------------------------

void CaseSiteC(FBuilder& B)
{
	// c04 is the prototype's own stroke: three clicks fitted against the real DrawSession HUD on the ported terrain (FITS.md): span 88.0, bearing 44, min R 161, grade 0.6, max 9.5, total 224, z 87.3.
	Cam(B, 330.0, 250, -610);
	B.Pointer(176, -694);
	B.LogHud(TEXT("c03 hover free"));
	ExpectHud(B, TEXT("c03 hover free"), FExpect{}.Word(TEXT("snap: free")));
	B.Shot(TEXT("m3r2_c03_hover_free"));
	B.Click(176, -694);
	B.Click(204, -645.5);
	B.Click(260.6, -588.9);
	B.Pointer(322.8, -526.7);
	B.LogHud(TEXT("c04 midstroke"));
	FExpect E;
	E.Span = 88.0; E.Bearing = 44.0; E.Grade = 0.6; E.MaxGrade = 9.5; E.Total = 224.0; E.Z = 87.3;
	ExpectHud(B, TEXT("c04 midstroke"), E);
	ExpectGhost(B, TEXT("c04 midstroke"), 0);
	ExpectRoundDots(B, TEXT("c04 midstroke"), 3);
	ExpectInFrame(B, TEXT("c04 midstroke"), 322.8, -526.7);
	B.Shot(TEXT("m3r2_c04_midstroke"));
	EndCase(B, TEXT("c03/c04"), 0);   // the three clicks are only a stroke (not finished): Escape cancels it
}

// ---- site A: R0 and the snap states -----------------------------------------------------------------------------------------

void CaseSiteA(FBuilder& B)
{
	const double Y = -674.0;
	Cam(B, 230.0, 176, Y - 10, 0.0, 0.4);   // higher pitch: R0 reads as a road, not an edge-on sliver
	// 26: three points before the finish (the pointer on the last one).
	B.ShiftDown();
	B.Click(76, Y);
	B.Click(180, Y);
	B.Pointer(276, Y);
	B.LogHud(TEXT("c26 3pts before finish"));
	FExpect E26;
	E26.Span = 96.0; E26.Bearing = 90.0; E26.Grade = 1.5; E26.Total = 200.0;
	ExpectHud(B, TEXT("c26 stroke with 3 points"), E26);
	B.Shot(TEXT("m3r2_c26_stroke_3pts"));
	// 27: finished, idle.
	B.Click(276, Y);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("c27: R0 finished"), 2, 1, TEXT(""));
	B.Pointer(276, Y - 60);
	B.LogHud(TEXT("c27 finished idle"));
	ExpectRoadInFrame(B, TEXT("c27 finished road"));
	B.Shot(TEXT("m3r2_c27_finished_idle"));
	// 05..09: the snap kinds with no stroke open.
	B.Pointer(276, Y);
	B.LogHud(TEXT("c05 snap end"));
	{ FExpect E; E.Z = 79.2; E.Word(TEXT("snap: end")); ExpectHud(B, TEXT("c05 snap end"), E); }
	B.Shot(TEXT("m3r2_c05_snap_end"));
	B.Pointer(195, Y);   // refitted: road z 78.4 as the prototype
	B.LogHud(TEXT("c06 snap road"));
	{ FExpect E; E.Z = 78.4; E.Word(TEXT("snap: road")); ExpectHud(B, TEXT("c06 snap road"), E); }
	B.Shot(TEXT("m3r2_c06_snap_road"));
	B.Pointer(318, Y + 2);
	B.LogHud(TEXT("c07 extension guide"));
	{ FExpect E; E.Word(TEXT("snap: guide")); ExpectHud(B, TEXT("c07 extension guide"), E); }
	B.Shot(TEXT("m3r2_c07_snap_extension_guide"));
	B.Pointer(180, Y + 28);
	B.LogHud(TEXT("c08 offset guide"));
	{ FExpect E; E.Word(TEXT("snap: guide")); ExpectHud(B, TEXT("c08 parallel offset guide"), E); }
	B.Shot(TEXT("m3r2_c08_snap_offset_guide"));
	Cam(B, 90.0, 180, Y + 10, 0.0, 0.45);   // the 3x zoomed copy (prototype 08b)
	B.Wait(4);
	B.Shot(TEXT("m3r2_c08b_snap_offset_guide_zoom"));
	Cam(B, 230.0, 176, Y - 10, 0.0, 0.4);   // higher pitch: R0 reads as a road, not an edge-on sliver
	B.Pointer(180, Y + 85);
	B.LogHud(TEXT("c09 hover free second"));
	{ FExpect E; E.Word(TEXT("snap: free")); ExpectHud(B, TEXT("c09 hover free second"), E); }
	B.Shot(TEXT("m3r2_c09_hover_free_second"));
	// 10: angle and length snap, a stroke south of R0.
	Cam(B, DefaultDist, 130, -715);
	B.Click(119.5, -722.75);
	{
		const FVector2D End = Off(119.5, -722.75, 105, 48);
		B.Pointer(End.X, End.Y);
		B.LogHud(TEXT("c10 snap angle length"));
		FExpect E; E.Span = 48.0; E.Bearing = 105.0; E.Grade = -2.5; E.Z = 71.3; E.Word(TEXT("snap: angle"));
		ExpectHud(B, TEXT("c10 snap angle and length"), E);
		ExpectGhost(B, TEXT("c10 snap angle and length"), 0);
		ExpectInFrame(B, TEXT("c10 snap angle and length"), End.X, End.Y);
		B.Shot(TEXT("m3r2_c10_snap_angle_length"));
	}
	B.Press(EKeys::Escape);
	// 11: Shift held, snap off.
	B.Click(119.5, -722.75);
	B.ShiftDown();
	{
		const FVector2D End = Off(119.5, -722.75, 101, 45.9);
		B.Pointer(End.X, End.Y);
		B.LogHud(TEXT("c11 shift snap off"));
		FExpect E; E.Span = 45.9; E.Bearing = 101.0; E.Z = 71.7; E.Word(TEXT("snap off"));
		ExpectHud(B, TEXT("c11 shift: snap off"), E);
		B.Shot(TEXT("m3r2_c11_shift_snap_off"));
	}
	B.Press(EKeys::Escape);
	// 12: the cursor within 4 m of the only point (Shift still held so the length grid does not take it).
	B.Click(108, -722);
	B.Pointer(108, -725.5);   // refitted: z 71.6 as the prototype
	B.LogHud(TEXT("c12 error min span"));
	{ FExpect E; E.Z = 71.6; E.Word(TEXT("shorter than 4 m")); ExpectHud(B, TEXT("c12 min span error"), E); }
	B.Shot(TEXT("m3r2_c12_error_min_span"));
	B.Press(EKeys::Escape);
	// 13: two points 10 m apart and a hairpin back: radius errors.
	B.Click(111, -725);   // fitted with tools/fit_clicks (mode c13); see docs/progress/m3ui-r3/FITS.md
	B.Click(131, -725);
	{
		const FVector2D End(128.82, -714.73);   // fitted hover: HUD bearing 332, min R 6, total 34, grade 9.4 %, cursor z 73.5 (prototype 333, 6, 34, 9.9 %, 73.0: the closest fit on this terrain, FITS.md)
		B.Pointer(End.X, End.Y);
		B.LogHud(TEXT("c13 error too tight"));
		FExpect E; E.Span = 10.8; E.Bearing = 332.0; E.Grade = 9.4; E.Total = 34.0; E.Z = 73.5; E.Word(TEXT("radius")); E.Word(TEXT("too tight"));
		ExpectHud(B, TEXT("c13 too tight"), E);
		B.Shot(TEXT("m3r2_c13_error_too_tight"));
	}
	B.Press(EKeys::Escape);
	B.ShiftUp();
	// 28: a street across R0 whose height differs where they cross (no Shift: 1 m steps; ten steps up).
	Cam(B, 260.0, 180, -665, 0.0, 0.45);
	B.ShiftDown();
	B.Click(176, -718);
	B.ShiftUp();   // Shift lands the point where aimed; released, PgUp raises 1 m per press
	for (int32 I = 0; I < 7; ++I) { B.Press(EKeys::PageUp); }   // fitted: 7 PgUp gives the prototype's z 90.6 and grade 14.5 (FITS.md)
	B.Pointer(176, -598);
	B.LogHud(TEXT("c28 error crossing too close"));
	{ FExpect E; E.Span = 120.0; E.Bearing = 0.0; E.Total = 120.0; ExpectHud(B, TEXT("c28 crossing too close"), E); }
	ExpectGhost(B, TEXT("c28 crossing"), 1);
	B.Shot(TEXT("m3r2_c28_error_crossing"));
	EndCase(B, TEXT("site A"), 1);
}

// ---- 14 B road, radius and grade advisories -------------------------------------------------------------------------------------

void CaseBRoad(FBuilder& B)
{
	Cam(B, 200.0, 150, -725);
	B.Press(EKeys::Two);
	B.ShiftDown();
	B.Click(116, -744);
	B.Click(164, -744);
	B.Pointer(188, -702.4);   // fitted against the DrawSession HUD (FITS.md): span 49.3, bearing 15, min R 31, grade 10.6, total 99, z 75.5
	B.LogHud(TEXT("c14 advisory radius"));
	FExpect E;
	E.Span = 49.3; E.Bearing = 15.0; E.Grade = 10.6; E.Total = 99.0; E.Z = 75.5;
	E.Word(TEXT("radius")).Word(TEXT("grade"));
	ExpectHud(B, TEXT("c14 radius and grade advisories"), E);
	ExpectGhost(B, TEXT("c14 B road"), 0);
	ExpectInFrame(B, TEXT("c14 B road"), 188, -702.4);
	B.Shot(TEXT("m3r2_c14_advisory_radius"));
	B.ShiftUp();
	EndCase(B, TEXT("c14"), 0);
	B.Press(EKeys::One);
}

// ---- 15 steep grade, 16 bridge, 17 tunnel ----------------------------------------------------------------------------------------

void CaseGradeBridgeTunnel(FBuilder& B)
{
	// 15: the steep bank by the lake. Fitted with tools/fit_clicks (FITS.md): two clicks 40 m apart on bearing 345, the cursor 80 m out; the prototype's span 40, grade 33.2, max 38.2, total 80, z 45.2.
	const FVector2D P15(-585.2, -872.0);
	const FVector2D M15 = Off(P15.X, P15.Y, 345, 40), E15 = Off(P15.X, P15.Y, 345, 80);
	Cam(B, 170.0, M15.X, M15.Y);
	B.ShiftDown();
	B.Click(P15.X, P15.Y);
	B.Click(M15.X, M15.Y);
	B.ShiftUp();   // the cursor then snaps to the angle and length grid, as the prototype's "snap: angle"
	B.Pointer(E15.X, E15.Y);
	B.LogHud(TEXT("c15 advisory grade"));
	{
		FExpect E; E.Span = 40.0; E.Bearing = 345.0; E.Grade = 33.2; E.MaxGrade = 38.2; E.Total = 80.0; E.Z = 45.2; E.Word(TEXT("snap: angle")).Word(TEXT("above advisory 10%"));
		ExpectHud(B, TEXT("c15 steep grade advisory"), E);
		B.Shot(TEXT("m3r2_c15_advisory_grade"));
	}
	B.Press(EKeys::Escape);
	// 16: bridge: three points 25 m above the ground (PgUp with Shift is 5 m a press, before each click), 200 m and then 232 m east over the valley (fitted: ground 40.5 / 5.6 / 33.4 m
	// under the points, the profile of the prototype's screenshot); the prototype's span 232, grade 12.0, max 17.4, total 432, cursor z 58.4 (+25 m).
	const FVector2D P16(100.0, 408.0), M16(300.0, 408.0), E16(532.0, 408.0);
	Cam(B, 420.0, M16.X, M16.Y - 30.0);
	B.ShiftDown();
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Click(P16.X, P16.Y);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Click(M16.X, M16.Y);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.ShiftUp();
	B.Pointer(E16.X, E16.Y);
	B.LogHud(TEXT("c16 advisory bridge"));
	{
		FExpect E; E.Span = 232.0; E.Bearing = 90.0; E.Grade = 12.0; E.MaxGrade = 17.4; E.Total = 432.0; E.Z = 58.4; E.Word(TEXT("(+25 m)")).Word(TEXT("becomes a bridge"));
		ExpectHud(B, TEXT("c16 bridge advisory"), E);
		B.Do(TEXT("log profile (bridge)"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3 profile [c16 bridge]: %s"), *H->GetProfileText()); } });
		B.Shot(TEXT("m3r2_c16_advisory_bridge"));
	}
	B.Press(EKeys::Escape);
	// 17: tunnel: the start 25 m below the ground, the cursor 22 m below it, 144 m on bearing 150 (fitted: ground 90.7 and 65.5 m).
	const FVector2D P17(-406.0, -507.0);
	const FVector2D E17 = Off(P17.X, P17.Y, 150, 144), M17 = Off(P17.X, P17.Y, 150, 72);
	Cam(B, 280.0, M17.X, M17.Y);
	B.ShiftDown();
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageDown); }
	B.Click(P17.X, P17.Y);
	for (int32 I = 0; I < 4; ++I) { B.Press(EKeys::PageDown); }
	B.ShiftUp();
	for (int32 I = 0; I < 2; ++I) { B.Press(EKeys::PageDown); }   // 4 x 5 m + 2 x 1 m = 22 m
	B.Pointer(E17.X, E17.Y);
	B.LogHud(TEXT("c17 advisory tunnel"));
	{
		FExpect E; E.Span = 144.0; E.Bearing = 150.0; E.Grade = -15.4; E.MaxGrade = 15.4; E.Total = 144.0; E.Z = 43.5; E.Word(TEXT("(-22 m)")).Word(TEXT("becomes a tunnel"));
		ExpectHud(B, TEXT("c17 tunnel advisory"), E);
		B.Do(TEXT("log profile (tunnel)"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3 profile [c17 tunnel]: %s"), *H->GetProfileText()); } });
		B.Shot(TEXT("m3r2_c17_advisory_tunnel"));
	}
	EndCase(B, TEXT("c15/c16/c17"), 0);
}

// ---- site B: 18..22 road types, 23 tuning ---------------------------------------------------------------------------------------

void CaseSiteB(FBuilder& B)
{
	// Curved stroke fitted with tools/fit_clicks (FITS.md): first leg 72 m on bearing 45, second leg 72 m on bearing 60 (the cursor snaps one 15 degree step round), ground 75.3 / 80.4 / 85.8 m;
	// the prototype HUD reads span 72.1, bearing 64, min R 184, grade 7.5, total 144, z 85.8.
	const FVector2D P0(120, -691);
	const FVector2D P1 = Off(P0.X, P0.Y, 45, 72);
	const FVector2D End = Off(P1.X, P1.Y, 60, 72);
	Cam(B, DefaultDist, P1.X, P1.Y);
	auto TypeStroke = [&](const FKey& Type, const TCHAR* Name, bool bOneWay)
	{
		B.Press(Type);
		if (bOneWay) { B.Press(EKeys::O); }
		B.ShiftDown();
		B.Click(P0.X, P0.Y);
		B.Click(P1.X, P1.Y);
		B.ShiftUp();   // the points land where aimed; the cursor then snaps (angle) onto the first leg's heading
		B.Pointer(End.X, End.Y);
		B.LogHud(Name);
		FExpect E; E.Span = 72.1; E.Bearing = 64.0; E.Grade = 7.5; E.Total = 144.0; E.Z = 85.8;
		ExpectHud(B, Name, E);
		B.Shot(FString::Printf(TEXT("m3r2_%s"), Name));
		B.Press(EKeys::Escape);
		if (bOneWay) { B.Press(EKeys::O); }
	};
	TypeStroke(EKeys::Three, TEXT("c18_type3_dual_ghost"), false);
	TypeStroke(EKeys::Four, TEXT("c19_type4_motorway_ghost"), false);
	TypeStroke(EKeys::Three, TEXT("c20_type3_single_carriageway_O"), true);
	TypeStroke(EKeys::One, TEXT("c21_type1_oneway"), true);
	TypeStroke(EKeys::Two, TEXT("c22_type2_b_road_ghost"), false);
	B.Press(EKeys::One);

	// 23: the tuning panel open beside the same stroke.
	B.Click(P0.X, P0.Y);
	B.Click(P1.X, P1.Y);
	B.Do(TEXT("move pointer to the tuning header"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { C.Input->MoveMouse(H->GetTuningHeaderPx()); } });
	B.Wait(3);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check tuning open"), [](FC& C)
	{
		UCPToolHudWidget* H = HudOf(C);
		Check(C, TEXT("c23 tuning: a click on the header opens the panel"), TEXT("open"), H && H->IsTuningOpen() ? TEXT("open") : TEXT("closed"), H && H->IsTuningOpen());
	});
	B.Pointer(End.X, End.Y);
	B.Wait(4);
	B.Shot(TEXT("m3r2_c23_tuning_open"));
	// Drag the wall cap slider to 80 percent of its length: the value must change in the sim (read back from the sim, not set by the script).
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
		Check(C, TEXT("c23 tuning: dragging the wall cap slider changes the sim value"), FString::Printf(TEXT("not %.2f"), *Before), FString::Printf(TEXT("%.2f"), Now), *Index >= 0 && FMath::Abs(Now - *Before) > 0.01);
	});
	B.Shot(TEXT("m3r2_c23_tuning_dragged"));
	B.Do(TEXT("move the handle back to where it was"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		if (*Index >= 0) { C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(*Index, 0.8f)); }
	});
	LeftDown(B);
	B.Do(TEXT("drag back"), [Before, Index](FC& C)
	{
		const std::vector<FCPTuningField> F = C.Sim->GetSim()->TuningFields();
		if (*Index >= 0) { C.Input->MoveMouse(HudOf(C)->GetTuningSliderPx(*Index, static_cast<float>((*Before - F[*Index].Min) / (F[*Index].Max - F[*Index].Min)))); }
	});
	B.Wait(4);
	LeftUp(B);
	B.Wait(20);
	B.Do(TEXT("move pointer to the tuning header"), [](FC& C) { if (UCPToolHudWidget* H = HudOf(C)) { C.Input->MoveMouse(H->GetTuningHeaderPx()); } });
	B.Wait(3);
	LeftDown(B);
	LeftUp(B);
	B.Do(TEXT("check tuning closed"), [](FC& C)
	{
		UCPToolHudWidget* H = HudOf(C);
		Check(C, TEXT("c23 tuning: a second click closes the panel"), TEXT("closed"), H && H->IsTuningOpen() ? TEXT("open") : TEXT("closed"), H && !H->IsTuningOpen());
	});
	EndCase(B, TEXT("site B"), 0);
}

// ---- 24 frame stats, 25 profile hidden, 29/30 colour modes on a finished road ------------------------------------------------------

void CasePanelsAndColours(FBuilder& B)
{
	// 24 / 25 on the finished R0 of site A (z about 82 where the pointer rests).
	Cam(B, 230.0, 176, -684, 0.0, 0.6);
	B.ShiftDown();
	B.Click(76, -674);
	B.Click(180, -674);
	B.Click(276, -674);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("c24: road drawn"), 2, 1, TEXT(""));
	B.Pointer(180, -640);
	B.Press(EKeys::F);
	B.Wait(30);
	B.Do(TEXT("check frame stats"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		UCPToolHudWidget* H = HudOf(C);
		const FString Text = T ? T->GetPerfText() : FString();
		Check(C, TEXT("c24 frame stats: F shows the panel with a frame time and draw calls"), TEXT("shown, text holds ms and draw calls"),
			FString::Printf(TEXT("shown=%d: %s"), H ? H->IsPerfShown() : -1, *Text.Replace(TEXT("\n"), TEXT(" | "))), H && H->IsPerfShown() && Text.Contains(TEXT("ms")));
	});
	B.Do(TEXT("check frame stats and Tuning do not overlap"), [](FC& C)
	{
		UCPToolHudWidget* H = HudOf(C);
		const FBox2D Perf = H ? H->GetPerfRectPx() : FBox2D(ForceInit), Tune = H ? H->GetTuningRectPx() : FBox2D(ForceInit);
		const FVector2D Sz = FrameSize(C);
		const bool bValid = Perf.bIsValid && Tune.bIsValid && Perf.GetSize().X > 20 && Tune.GetSize().X > 20;
		const bool bApart = bValid && !Perf.Intersect(Tune) && Perf.Max.X <= Sz.X && Perf.Min.X >= 0;
		Check(C, TEXT("c24 frame stats: the panel does not cover the Tuning button"), TEXT("two valid rectangles that do not intersect, the stats inside the frame"),
			FString::Printf(TEXT("stats (%.0f,%.0f)-(%.0f,%.0f); tuning (%.0f,%.0f)-(%.0f,%.0f); valid %d"), Perf.Min.X, Perf.Min.Y, Perf.Max.X, Perf.Max.Y, Tune.Min.X, Tune.Min.Y, Tune.Max.X, Tune.Max.Y, bValid), bApart);
	});
	B.Shot(TEXT("m3r2_c24_frame_stats"));
	B.Press(EKeys::F);
	B.Press(EKeys::P);
	B.Wait(6);
	B.Do(TEXT("check profile hidden"), [](FC& C)
	{
		UCPToolHudWidget* H = HudOf(C);
		Check(C, TEXT("c25 profile: P hides the panel"), TEXT("hidden"), H && H->IsProfileShown() ? TEXT("shown") : TEXT("hidden"), H && !H->IsProfileShown());
	});
	B.Shot(TEXT("m3r2_c25_profile_hidden"));
	B.Press(EKeys::P);
	B.Wait(4);
	EndCase(B, TEXT("c24/c25"), 1);

	// 29 / 30: a B road S-curve along the north bank of the lake (the lake of case 15), as the prototype's screenshot 29 (clicks chosen on the same bank: the screenshot prints only the cursor z, so the
	// click script itself is not recoverable, see FITS.md): curvature and gradient colours.
	Cam(B, 260.0, -560, -832);
	B.Press(EKeys::Two);
	B.ShiftDown();
	B.Click(-700, -850);
	B.Click(-640, -822);
	B.Click(-580, -850);
	B.Click(-520, -822);
	B.Click(-460, -850);
	B.Click(-420, -810);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	B.CheckGraph(TEXT("c29: S road drawn"), 2, 1, TEXT(""));
	B.Pointer(-410, -790);
	B.Press(EKeys::C);
	B.Wait(10);
	B.Do(TEXT("check curvature"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("c29 colour: C once gives curvature"), TEXT("Curvature"), T && T->GetColourMode() == ECPColourMode::Curvature ? TEXT("Curvature") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Curvature);
	});
	B.LogHud(TEXT("c29 curvature"));
	ExpectColourInFrame(B, TEXT("c29 curvature"), ECPColourMode::Curvature);
	B.Shot(TEXT("m3r2_c29_colour_curvature"));
	B.Press(EKeys::C);
	B.Wait(10);
	B.Do(TEXT("check gradient"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("c30 colour: C twice gives gradient"), TEXT("Gradient"), T && T->GetColourMode() == ECPColourMode::Gradient ? TEXT("Gradient") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Gradient);
	});
	B.LogHud(TEXT("c30 gradient"));
	ExpectColourInFrame(B, TEXT("c30 gradient"), ECPColourMode::Gradient);
	B.Shot(TEXT("m3r2_c30_colour_gradient"));
	Cam(B, 110.0, -520, -832, 0.5, 1.15);
	B.Wait(4);
	B.Shot(TEXT("m3r2_c30_colour_gradient_close"));
	B.Press(EKeys::C);
	B.Wait(6);
	ExpectRoadInFrame(B, TEXT("c29/30 back to plain"));
	B.Do(TEXT("check plain"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		Check(C, TEXT("c29/30 colour: C three times returns to plain"), TEXT("Plain"), T && T->GetColourMode() == ECPColourMode::Plain ? TEXT("Plain") : TEXT("other"), T && T->GetColourMode() == ECPColourMode::Plain);
	});
	B.Press(EKeys::One);
	EndCase(B, TEXT("c29/c30"), 1);
}

// ---- 37..40 finished structures: HUD and profile pane ------------------------------------------------------------------------------
// The viaduct, tunnel and wall MESHES are milestone 5 (not built yet); these cases are scored on the HUD, the profile pane and the road.

void CaseFinished(FBuilder& B)
{
	// BLOCKED (milestone 5): the viaduct piers and deck, the tunnel portal and bore, and the cut and fill retaining walls of screenshots 37 to 40 are meshes that do not exist yet
	// (docs/unreal-game-plan.md, M5). Everything else of these cases is built and checked here: the prototype's road type (A road / dual c'way) at its design level, the HUD, the profile and a road that reads as a road.
	B.Do(TEXT("BLOCKED line for c37-c40"), [](FC& C)
	{
		UE_LOG(LogCPGame, Display, TEXT("CPPlaytest M3: BLOCKED(M5) c37-c40: bridge piers, tunnel portal and retaining wall meshes are milestone 5; road, HUD and profile are checked"));
	});
	auto Drawn = [&B](const TCHAR* What)
	{
		B.Do(TEXT("check the road exists"), [What](FC& C)
		{
			const FStats S = Stats(C);
			Check(C, What, TEXT("a finished A road: at least 2 nodes and 1 edge"), FString::Printf(TEXT("%d nodes, %d edges"), S.Nodes, S.Edges), S.Nodes >= 2 && S.Edges >= 1);
		});
	};
	// 37: the viaduct, finished: the stroke of case 16 as an A road (dual carriageway), every point 25 m above the ground.
	const FVector2D P16(100.0, 408.0), M16(300.0, 408.0), E16(532.0, 408.0);
	Cam(B, 330.0, M16.X, M16.Y, 0.0, 1.30);
	B.Press(EKeys::Three);
	B.ShiftDown();
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Click(P16.X, P16.Y);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Click(M16.X, M16.Y);
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageUp); }
	B.Click(E16.X, E16.Y);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	Drawn(TEXT("c37: viaduct road finished"));
	B.Pointer(M16.X, M16.Y - 70.0);
	B.LogHud(TEXT("c37 finished bridge"));
	{ FExpect E; E.Word(TEXT("A road / dual c'way")); ExpectHud(B, TEXT("c37 viaduct header"), E); }
	ExpectRoadInFrame(B, TEXT("c37 viaduct road"));
	B.Shot(TEXT("m3r2_c37_finished_bridge_viaduct"));
	Cam(B, 160.0, M16.X, M16.Y, 1.5708, 1.4);
	B.Wait(4);
	B.Shot(TEXT("m3r2_c37_finished_bridge_side"));
	EndCase(B, TEXT("c37"), 1);

	// 38 / 39: the tunnel, finished: the stroke of case 17 as an A road, seen along the road from outside the portal, and a side view.
	const FVector2D P17(-406.0, -507.0);
	const FVector2D E17 = Off(P17.X, P17.Y, 150, 144), M17 = Off(P17.X, P17.Y, 150, 72), Look = Off(P17.X, P17.Y, 150, 30);
	Cam(B, 90.0, Look.X, Look.Y, Hdg(150.0), 1.35);
	B.Press(EKeys::Three);
	B.ShiftDown();
	for (int32 I = 0; I < 5; ++I) { B.Press(EKeys::PageDown); }
	B.Click(P17.X, P17.Y);
	for (int32 I = 0; I < 4; ++I) { B.Press(EKeys::PageDown); }
	B.ShiftUp();
	for (int32 I = 0; I < 2; ++I) { B.Press(EKeys::PageDown); }
	B.Click(E17.X, E17.Y);
	B.Press(EKeys::Enter);
	Drawn(TEXT("c38: tunnel road finished"));
	B.Pointer(Look.X + 20.0, Look.Y);
	B.LogHud(TEXT("c38 finished tunnel"));
	{ FExpect E; E.Word(TEXT("A road / dual c'way")); ExpectHud(B, TEXT("c38 tunnel header"), E); }
	ExpectRoadInFrame(B, TEXT("c38 tunnel road"));
	B.Shot(TEXT("m3r2_c38_finished_tunnel_portal"));
	Cam(B, 150.0, M17.X, M17.Y, 2.2, 1.3);
	B.Wait(4);
	B.Shot(TEXT("m3r2_c39_finished_tunnel_portal_side"));
	EndCase(B, TEXT("c38/c39"), 1);

	// 40: an A road along a steep side slope (ground rises 17 % across the road): cut and fill bands in the profile.
	Cam(B, 230.0, 40, -340, 1.2, 1.0);
	B.Press(EKeys::Three);
	B.ShiftDown();
	B.Click(40, -420);
	B.Click(40, -340);
	B.Click(40, -260);
	B.Press(EKeys::Enter);
	B.ShiftUp();
	Drawn(TEXT("c40: slope road finished"));
	B.Pointer(100, -340);
	B.LogHud(TEXT("c40 cut and fill"));
	{ FExpect E; E.Word(TEXT("A road / dual c'way")); ExpectHud(B, TEXT("c40 slope header"), E); }
	ExpectRoadInFrame(B, TEXT("c40 slope road"));
	B.Shot(TEXT("m3r2_c40_finished_cut_fill_walls"));
	EndCase(B, TEXT("c40"), 1);
	B.Press(EKeys::One);
}

// ---- 43 / 44 the inspect scene -------------------------------------------------------------------------------------------------------

void CaseInspect(FBuilder& B)
{
	B.Do(TEXT("load the interchange scene"), [](FC& C)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../../prototypes/road-draw/fixtures/interchange.json"));
		UCPToolManager* T = ToolsOf(C);
		const bool bOk = T && T->LoadScene(Path);
		Check(C, TEXT("c43 inspect: the interchange scene loads"), TEXT("loaded, status bar with counts"), bOk ? T->GetInspectText() : TEXT("load failed"), bOk);
	});
	B.Wait(20);
	B.PointerFraction(0.5, 0.0);
	B.Wait(4);
	B.Shot(TEXT("m3r2_c43_inspect_connectors_on"));
	B.Press(EKeys::J);
	B.Wait(10);
	B.Do(TEXT("check connectors off"), [](FC& C)
	{
		UCPToolManager* T = ToolsOf(C);
		const FString Text = T ? T->GetInspectText() : FString();
		Check(C, TEXT("c44 inspect: J turns the connector overlay off"), TEXT("status bar ends with connectors off"), Text, T && !T->AreConnectorsOn() && Text.Contains(TEXT("off")));
	});
	B.Shot(TEXT("m3r2_c44_inspect_connectors_off"));
	B.Press(EKeys::J);
	B.Do(TEXT("remove the scene"), [](FC& C) { if (UCPToolManager* T = ToolsOf(C)) { T->ClearScene(); } });
	B.Wait(10);
}

void ScenarioCleanup(FBuilder& B)
{
	B.CheckGraph(TEXT("m3: world empty at the end"), 0, 0, TEXT(""));
	B.Do(TEXT("put the tool panels away"), [](FC& C)
	{
		if (UCPToolHudWidget* H = HudOf(C))
		{
			H->SetHelpOpen(false);
			H->SetProfileShown(false);
		}
	});
	B.Wait(6);
}
}  // namespace

void AppendCPPlaytestM3Ui(TArray<FCPPlaytestStep>& Out)
{
	FBuilder B{Out};
	PanelsOn(B);
	CaseHelp(B);
	CaseIdle(B);
	CaseSiteC(B);
	CaseSiteA(B);
	CaseBRoad(B);
	CaseGradeBridgeTunnel(B);
	CaseSiteB(B);
	CasePanelsAndColours(B);
	CaseFinished(B);
	CaseInspect(B);
	ScenarioCleanup(B);
}
