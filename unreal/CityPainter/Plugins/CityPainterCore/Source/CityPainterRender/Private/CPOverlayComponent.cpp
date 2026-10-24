#include "CPOverlayComponent.h"

#include "CPRenderSettings.h"
#include "CityPainterRender.h"

#include "Components/LineBatchComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
// Colours and pixel sizes come from the theme sim_core publishes (cp::ui_theme through CPToolUi::Theme); hex values are sRGB.
FLinearColor Srgb(uint32 Rgb, float Alpha = 1.f)
{
	FLinearColor C = FLinearColor::FromSRGBColor(FColor((Rgb >> 16) & 0xff, (Rgb >> 8) & 0xff, Rgb & 0xff));
	C.A = Alpha;
	return C;
}

constexpr float GhostBrightness = 9000.f;  // M_Ghost default 20000 (rings); the area film is dimmer so the ground shows through at 55 % opacity
constexpr float HeatBrightness = 16000.f;  // M_Heat default 6000
constexpr float GhostLiftCm = 35.f;     // ribbon 0.35 m above the centreline samples (DrawParams::ghost_lift)
constexpr float RingLiftCm = 50.f;      // ring 0.5 m above the ground
constexpr float DotLiftCm = 40.f;
constexpr int32 RingSides = 40;         // the prototype's RingGeometry(0.72, 1, 40)
constexpr double RingInner = 0.72;
const uint8 Foreground = static_cast<uint8>(SDPG_Foreground);

const FCPRingStyle& RingStyle(ECPSnapKind Snap)
{
	const FCPUiTheme& T = CPToolUi::Theme();
	switch (Snap)
	{
	case ECPSnapKind::End: return T.RingEnd;
	case ECPSnapKind::Node: return T.RingNode;
	case ECPSnapKind::Road: return T.RingRoad;
	case ECPSnapKind::Guide: return T.RingGuide;
	case ECPSnapKind::Angle: return T.RingAngle;
	default: return T.RingFree;
	}
}

float SignedAreaUp(const std::array<float, 3>& A, const std::array<float, 3>& B, const std::array<float, 3>& C)
{
	// Picture seen from above: UE X is north (up), UE Y is east (right); counter-clockwise = positive (as the terrain test).
	return (B[1] - A[1]) * (C[0] - A[0]) - (B[0] - A[0]) * (C[1] - A[1]);
}

/** Appends a flat strip of the given full width along a polyline (UE cm), vertices relative to Origin, faces up. */
void AppendStrip(FCPMeshSection& M, const TArray<FVector>& Raw, double HalfWidthCm, const FVector& Origin)
{
	TArray<FVector> Pts;
	for (const FVector& P : Raw)
	{
		if (Pts.Num() == 0 || FVector::DistSquared2D(P, Pts.Last()) > 1.0)
		{
			Pts.Add(P);
		}
	}
	if (Pts.Num() < 2)
	{
		return;
	}
	const std::int32_t Base = static_cast<std::int32_t>(M.Position.size());
	for (int32 I = 0; I < Pts.Num(); ++I)
	{
		const FVector Prev = Pts[FMath::Max(I - 1, 0)], Next = Pts[FMath::Min(I + 1, Pts.Num() - 1)];
		FVector2D Dir(Next.X - Prev.X, Next.Y - Prev.Y);
		Dir = Dir.GetSafeNormal();
		const FVector Left(-Dir.Y * HalfWidthCm, Dir.X * HalfWidthCm, 0.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector V = Pts[I] + (Side == 0 ? Left : -Left) + FVector(0, 0, GhostLiftCm) - Origin;
			M.Position.push_back({static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z)});
			M.Normal.push_back({0.f, 0.f, 1.f});
			M.TangentX.push_back({0.f, 1.f, 0.f});
			M.UV0.push_back({0.f, 0.f});
		}
	}
	auto Tri = [&M](std::int32_t A, std::int32_t B, std::int32_t C)
	{
		const bool bUp = SignedAreaUp(M.Position[A], M.Position[B], M.Position[C]) > 0.f;
		M.Indices.insert(M.Indices.end(), bUp ? std::initializer_list<std::int32_t>{A, B, C} : std::initializer_list<std::int32_t>{A, C, B});
	};
	for (int32 I = 0; I + 1 < Pts.Num(); ++I)
	{
		const std::int32_t L0 = Base + 2 * I, R0 = L0 + 1, L1 = L0 + 2, R1 = L0 + 3;
		Tri(L0, R0, L1);
		Tri(R0, R1, L1);
	}
}
}  // namespace

UCPOverlayComponent::UCPOverlayComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCPOverlayComponent::EnsureObjects()
{
	if (bObjectsReady)
	{
		return;
	}
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	bObjectsReady = true;
	Lines = NewObject<ULineBatchComponent>(Owner, TEXT("OverlayLines"));
	Lines->SetupAttachment(this);
	Lines->RegisterComponent();

	const UCPRenderSettings* Settings = GetDefault<UCPRenderSettings>();
	UMaterialInterface* Base = Settings->GhostMaterial.LoadSynchronous();
	if (!Base)
	{
		UE_LOG(LogCPRender, Error, TEXT("Ghost material %s not found; the tool ghost will use the default material (opaque, no colour)"), *Settings->GhostMaterial.ToString());
		return;
	}
	RingBase = Base;
	const FCPUiTheme& Theme = CPToolUi::Theme();
	GhostNormal = UMaterialInstanceDynamic::Create(Base, this);
	GhostNormal->SetVectorParameterValue(TEXT("Color"), Srgb(Theme.Ghost, static_cast<float>(Theme.GhostOpacity)));
	GhostError = UMaterialInstanceDynamic::Create(Base, this);
	GhostError->SetVectorParameterValue(TEXT("Color"), Srgb(Theme.GhostError, static_cast<float>(Theme.GhostOpacity)));
	// The area ghost is a see-through film (prototype: 0xdde6f0 at 55 %): at the material's sunlit-white brightness it saturated and read as an opaque slab, so the film is dimmer than the rings.
	GhostNormal->SetScalarParameterValue(TEXT("Brightness"), GhostBrightness);
	GhostError->SetScalarParameterValue(TEXT("Brightness"), GhostBrightness);
}

UMaterialInstanceDynamic* UCPOverlayComponent::RingMaterial(uint32 Rgb)
{
	if (TObjectPtr<UMaterialInstanceDynamic>* Found = RingMaterials.Find(Rgb))
	{
		return *Found;
	}
	if (!RingBase)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(RingBase, this);
	M->SetVectorParameterValue(TEXT("Color"), Srgb(Rgb));
	RingMaterials.Add(Rgb, M);
	return M;
}

void UCPOverlayComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	if (Ribbon)
	{
		Ribbon->Clear();
		Ribbon.Reset();
	}
	if (Dots)
	{
		Dots->Clear();
		Dots.Reset();
	}
	if (Marks)
	{
		Marks->Clear();
		Marks.Reset();
	}
	if (Heat)
	{
		Heat->Clear();
		Heat.Reset();
	}
	if (Lines)
	{
		Lines->DestroyComponent();
		Lines = nullptr;
	}
	bObjectsReady = false;
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

bool UCPOverlayComponent::GhostDepthTestOff() const
{
	for (const UMaterialInstanceDynamic* Mid : {GhostNormal.Get(), GhostError.Get()})
	{
		const UMaterial* Base = Mid ? Mid->GetMaterial() : nullptr;
		if (!Base || !Base->bDisableDepthTest)
		{
			return false;
		}
	}
	return true;
}

void UCPOverlayComponent::Clear()
{
	GhostVertices = 0;
	GhostWorld.Reset();
	bGhostRed = false;
	if (Lines)
	{
		Lines->Flush();
	}
	if (Ribbon)
	{
		Ribbon->ClearSection(0);
	}
	if (Marks)
	{
		Marks->ClearSection(0);
	}
	if (Dots)
	{
		Dots->ClearSection(0);
		Dots->ClearSection(1);
	}
}

void UCPOverlayComponent::SetHeat(const TArray<FCPUEHeatStrip>& Strips, const TArray<FCPUEHeatPoly>* Polys)
{
	EnsureObjects();
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	if (Heat)
	{
		for (int32 I = 0; I < HeatSections; ++I)
		{
			Heat->ClearSection(I);
		}
	}
	HeatSections = 0;
	if (Strips.Num() == 0 && (!Polys || Polys->Num() == 0))
	{
		return;
	}
	if (!HeatMaterial)
	{
		HeatMaterial = GetDefault<UCPRenderSettings>()->HeatMaterial.LoadSynchronous();
		if (!HeatMaterial)
		{
			UE_LOG(LogCPRender, Error, TEXT("Heat material %s not found (run unreal/tools/py/make_heat_material.py): the colour modes cannot draw"), *GetDefault<UCPRenderSettings>()->HeatMaterial.ToString());
			return;
		}
		// The level's fixed EV100 14 exposure plus the tone map halve an emissive of 6000 (the heat colours read dull maroon, m3ui-r3 audit); the prototype's are bright.
		if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(HeatMaterial, this))
		{
			Mid->SetScalarParameterValue(TEXT("Brightness"), HeatBrightness);
			HeatMaterial = Mid;
		}
	}
	if (!Heat)
	{
		Heat = ICPTileMesh::Create(*Owner, FName(TEXT("OverlayHeat")));
	}
	for (const FCPUEHeatStrip& S : Strips)
	{
		if (S.CentrelineCm.Num() < 2 || S.Colours.Num() != S.CentrelineCm.Num())
		{
			continue;
		}
		FCPMeshSection M;
		const FVector Origin = S.CentrelineCm[0];
		M.OriginUeCm[0] = Origin.X;
		M.OriginUeCm[1] = Origin.Y;
		M.OriginUeCm[2] = Origin.Z;
		const double Half = S.WidthM * 50.0;   // half of the total width, in cm
		const int32 N = S.CentrelineCm.Num();
		for (int32 I = 0; I < N; ++I)
		{
			const FVector Prev = S.CentrelineCm[FMath::Max(I - 1, 0)], Next = S.CentrelineCm[FMath::Min(I + 1, N - 1)];
			const FVector2D Dir = FVector2D(Next.X - Prev.X, Next.Y - Prev.Y).GetSafeNormal();
			const FVector Left(-Dir.Y * Half, Dir.X * Half, 0.0);
			const FColor C = S.Colours[I].ToFColor(false);   // linear -> bytes without gamma: the material reads vertex colour as linear
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FVector V = S.CentrelineCm[I] + (Side == 0 ? Left : -Left) + FVector(0, 0, S.LiftCm) - Origin;
				M.Position.push_back({static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z)});
				M.Normal.push_back({0.f, 0.f, 1.f});
				M.TangentX.push_back({0.f, 1.f, 0.f});
				M.UV0.push_back({0.f, 0.f});
				M.Colour.push_back({C.R, C.G, C.B, 255});
			}
		}
		for (int32 I = 0; I + 1 < N; ++I)
		{
			const std::int32_t L0 = 2 * I, R0 = L0 + 1, L1 = L0 + 2, R1 = L0 + 3;
			for (const std::array<std::int32_t, 3>& T : {std::array<std::int32_t, 3>{L0, R0, L1}, std::array<std::int32_t, 3>{R0, R1, L1}})
			{
				const bool bUp = SignedAreaUp(M.Position[T[0]], M.Position[T[1]], M.Position[T[2]]) > 0.f;
				M.Indices.insert(M.Indices.end(), bUp ? std::initializer_list<std::int32_t>{T[0], T[1], T[2]} : std::initializer_list<std::int32_t>{T[0], T[2], T[1]});
			}
		}
		Heat->SetSection(HeatSections++, M, HeatMaterial);
	}
	if (!Polys)
	{
		return;
	}
	for (const FCPUEHeatPoly& P : *Polys)
	{
		if (P.VertsCm.Num() < 3 || P.Tris.Num() < 3)
		{
			continue;
		}
		FCPMeshSection M;
		const FVector Origin = P.VertsCm[0];
		M.OriginUeCm[0] = Origin.X;
		M.OriginUeCm[1] = Origin.Y;
		M.OriginUeCm[2] = Origin.Z;
		const FColor C = P.Colour.ToFColor(false);
		for (const FVector& V : P.VertsCm)
		{
			const FVector L = V + FVector(0, 0, P.LiftCm) - Origin;
			M.Position.push_back({static_cast<float>(L.X), static_cast<float>(L.Y), static_cast<float>(L.Z)});
			M.Normal.push_back({0.f, 0.f, 1.f});
			M.TangentX.push_back({0.f, 1.f, 0.f});
			M.UV0.push_back({0.f, 0.f});
			M.Colour.push_back({C.R, C.G, C.B, 255});
		}
		for (int32 I = 0; I + 2 < P.Tris.Num(); I += 3)
		{
			const std::int32_t A = P.Tris[I], B = P.Tris[I + 1], Cc = P.Tris[I + 2];
			const bool bUp = SignedAreaUp(M.Position[A], M.Position[B], M.Position[Cc]) > 0.f;
			M.Indices.insert(M.Indices.end(), bUp ? std::initializer_list<std::int32_t>{A, B, Cc} : std::initializer_list<std::int32_t>{A, Cc, B});
		}
		Heat->SetSection(HeatSections++, M, HeatMaterial);
	}
}

void UCPOverlayComponent::SetPreview(const FCPUEToolPreview& Preview)
{
	EnsureObjects();
	Clear();
	if (!Lines)
	{
		return;
	}
	if (Preview.bEditMode)
	{
		if (Preview.bHasPick)
		{
			DrawRibbon(Preview);   // a drag's ghost: the changed road
		}
		DrawEditMarks(Preview);
		return;
	}
	if (!Preview.bHasPick)
	{
		return;
	}
	DrawRibbon(Preview);
	DrawMarks(Preview);
}

void UCPOverlayComponent::DrawRibbon(const FCPUEToolPreview& Preview)
{
	FCPMeshSection M;
	bool bOrigin = false;
	FVector Origin = FVector::ZeroVector;
	for (const FCPUEPreviewRibbon& R : Preview.Ribbons)
	{
		TArray<FVector> Pts = R.CommittedCm;
		for (int32 I = 0; I < R.HoverCm.Num(); ++I)
		{
			Pts.Add(R.HoverCm[I]);
		}
		if (Pts.Num() < 2)
		{
			continue;
		}
		if (!bOrigin)
		{
			Origin = Pts[0];
			bOrigin = true;
			M.OriginUeCm[0] = Origin.X;
			M.OriginUeCm[1] = Origin.Y;
			M.OriginUeCm[2] = Origin.Z;
		}
		AppendStrip(M, Pts, R.WidthM * 50.0, Origin);   // half of the full width, in cm
	}
	if (M.IsEmpty())
	{
		return;
	}
	AActor* Owner = GetOwner();
	if (!Ribbon && Owner)
	{
		Ribbon = ICPTileMesh::Create(*Owner, FName(TEXT("OverlayRibbon")));
	}
	if (Ribbon)
	{
		// Red only for errors; advisories (amber) leave the ghost white (docs/unreal-ui-parity.md C.1, C.4).
		bGhostRed = Preview.HasErrors();
		GhostVertices = static_cast<int32>(M.Position.size());
		GhostWorld.Reset();
		for (const std::array<float, 3>& P : M.Position)
		{
			GhostWorld.Add(Origin + FVector(P[0], P[1], P[2]));
		}
		UMaterialInterface* Material = bGhostRed ? GhostError.Get() : GhostNormal.Get();
		Ribbon->SetSection(0, M, Material);
	}
}

void UCPOverlayComponent::DrawMarks(const FCPUEToolPreview& Preview)
{
	const FCPUiTheme& Theme = CPToolUi::Theme();
	const double CmPerPx = FMath::Max(Preview.MetresPerPixel, 0.01) * 100.0;
	const double DashCm = Theme.GuideDashM * 100.0, GapCm = Theme.GuideGapM * 100.0;

	// Guides: dashed, measured along the line (4 m dash, 3 m gap): the extension and offset guides are opaque cyan, the angle / length grid line is faint white.
	const TArray<FVector>& G = Preview.Guide.PolylineCm;
	if (Preview.Guide.Kind != ECPGuideKind::None && G.Num() >= 2)
	{
		const FLinearColor Colour = Preview.Guide.bFaint ? Srgb(Theme.GuideFaint, static_cast<float>(Theme.GuideFaintOpacity)) * static_cast<float>(Theme.GuideFaintOpacity) : Srgb(Theme.GuideLine);
		double Phase = 0.0;   // distance into the current dash+gap period
		for (int32 I = 0; I + 1 < G.Num(); ++I)
		{
			const FVector A = G[I], B = G[I + 1];
			const double Len = FVector::Dist(A, B);
			if (Len < 1e-6)
			{
				continue;
			}
			const FVector Dir = (B - A) / Len;
			double S = 0.0;
			while (S < Len)
			{
				const double PeriodPos = FMath::Fmod(Phase + S, DashCm + GapCm);
				const bool bDash = PeriodPos < DashCm;
				const double Step = FMath::Min(Len - S, (bDash ? DashCm : DashCm + GapCm) - PeriodPos);
				if (bDash)
				{
					Lines->DrawLine(A + Dir * S, A + Dir * (S + Step), Colour, Foreground, 0.f);
				}
				S += FMath::Max(Step, 1e-3);
			}
			Phase = FMath::Fmod(Phase + Len, DashCm + GapCm);
		}
	}

	// Placed points: round dots of PointDotPx radius, flat discs facing up (constant size on screen), through hills like the ring. (The line batch's
	// points are square sprites: m3ui-r2 audit item 4.)
	if (UMaterialInstanceDynamic* DotMat = RingMaterial(Theme.PointDot))
	{
		if (AActor* DotOwner = GetOwner())
		{
			const double DotR = Theme.PointDotPx * CmPerPx;
			constexpr int32 DotSides = 20;
			DotCount = 0;
			DotSidesDrawn = 0;
			FCPMeshSection D;
			if (Preview.ClickedCm.Num() > 0)
			{
				const FVector O = Preview.ClickedCm[0] + FVector(0, 0, DotLiftCm);
				D.OriginUeCm[0] = O.X;
				D.OriginUeCm[1] = O.Y;
				D.OriginUeCm[2] = O.Z;
				for (const FVector& P : Preview.ClickedCm)
				{
					const FVector C0 = P + FVector(0, 0, DotLiftCm) - O;
					const std::int32_t Base = static_cast<std::int32_t>(D.Position.size());
					D.Position.push_back({static_cast<float>(C0.X), static_cast<float>(C0.Y), static_cast<float>(C0.Z)});
					D.Normal.push_back({0.f, 0.f, 1.f});
					D.TangentX.push_back({0.f, 1.f, 0.f});
					D.UV0.push_back({0.f, 0.f});
					for (int32 I = 0; I < DotSides; ++I)
					{
						const double A = 2.0 * PI * I / DotSides;
						D.Position.push_back({static_cast<float>(C0.X + FMath::Cos(A) * DotR), static_cast<float>(C0.Y + FMath::Sin(A) * DotR), static_cast<float>(C0.Z)});
						D.Normal.push_back({0.f, 0.f, 1.f});
						D.TangentX.push_back({0.f, 1.f, 0.f});
						D.UV0.push_back({0.f, 0.f});
					}
					for (int32 I = 0; I < DotSides; ++I)
					{
						const std::int32_t A0 = Base + 1 + I, A1 = Base + 1 + (I + 1) % DotSides;
						const bool bUp = SignedAreaUp(D.Position[Base], D.Position[A0], D.Position[A1]) > 0.f;
						D.Indices.insert(D.Indices.end(), bUp ? std::initializer_list<std::int32_t>{Base, A0, A1} : std::initializer_list<std::int32_t>{Base, A1, A0});
					}
				}
				if (!Dots)
				{
					Dots = ICPTileMesh::Create(*DotOwner, FName(TEXT("OverlayDots")));
				}
				Dots->SetSection(0, D, DotMat);
				// Telemetry for the playtest: the first dot's rim radii (centre = vertex 0), so a test can tell a disc from a square.
				DotCount = Preview.ClickedCm.Num();
				DotSidesDrawn = DotSides;
				DotMinRadiusCm = 1e30;
				DotMaxRadiusCm = 0;
				for (int32 I = 1; I <= DotSides; ++I)
				{
					const double Dx = D.Position[I][0] - D.Position[0][0], Dy = D.Position[I][1] - D.Position[0][1];
					const double R = FMath::Sqrt(Dx * Dx + Dy * Dy);
					DotMinRadiusCm = FMath::Min(DotMinRadiusCm, R);
					DotMaxRadiusCm = FMath::Max(DotMaxRadiusCm, R);
				}
			}
		}
	}

	// Snap ring: an annulus (inner radius 0.72 of the outer) flat above the ground, constant size on screen, drawn through hills like the prototype.
	const FCPRingStyle& Style = RingStyle(Preview.Snap);
	UMaterialInstanceDynamic* Material = RingMaterial(Style.Colour);
	AActor* Owner = GetOwner();
	if (!Material || !Owner)
	{
		return;
	}
	const double R = Style.RadiusPx * CmPerPx;
	FCPMeshSection M;
	M.OriginUeCm[0] = Preview.CursorCm.X;
	M.OriginUeCm[1] = Preview.CursorCm.Y;
	M.OriginUeCm[2] = Preview.CursorCm.Z + RingLiftCm;
	for (int32 I = 0; I < RingSides; ++I)
	{
		const double A = 2.0 * PI * I / RingSides;
		const float C = static_cast<float>(FMath::Cos(A)), S = static_cast<float>(FMath::Sin(A));
		for (const double K : {1.0, RingInner})
		{
			M.Position.push_back({static_cast<float>(C * R * K), static_cast<float>(S * R * K), 0.f});
			M.Normal.push_back({0.f, 0.f, 1.f});
			M.TangentX.push_back({0.f, 1.f, 0.f});
			M.UV0.push_back({0.f, 0.f});
		}
	}
	for (int32 I = 0; I < RingSides; ++I)
	{
		const int32 J = (I + 1) % RingSides;
		const std::int32_t O0 = 2 * I, I0 = 2 * I + 1, O1 = 2 * J, I1 = 2 * J + 1;
		for (const std::array<std::int32_t, 3>& T : {std::array<std::int32_t, 3>{O0, I0, O1}, std::array<std::int32_t, 3>{I0, I1, O1}})
		{
			const bool bUp = SignedAreaUp(M.Position[T[0]], M.Position[T[1]], M.Position[T[2]]) > 0.f;
			M.Indices.insert(M.Indices.end(), bUp ? std::initializer_list<std::int32_t>{T[0], T[1], T[2]} : std::initializer_list<std::int32_t>{T[0], T[2], T[1]});
		}
	}
	if (!Marks)
	{
		Marks = ICPTileMesh::Create(*Owner, FName(TEXT("OverlayRing")));
	}
	Marks->SetSection(0, M, Material);
}

void UCPOverlayComponent::DrawEditMarks(const FCPUEToolPreview& Preview)
{
	const FCPUiTheme& Theme = CPToolUi::Theme();
	const double CmPerPx = FMath::Max(Preview.MetresPerPixel, 0.01) * 100.0;
	constexpr float EditLineLiftCm = 30.f;
	// The hovered road and the selected road: lines along the centreline (the prototype's yellow-white lines).
	for (const FCPUEPreviewLine& L : Preview.EditLines)
	{
		const FLinearColor Colour = Srgb(L.Rgb);
		for (int32 I = 0; I + 1 < L.PolylineCm.Num(); ++I)
		{
			Lines->DrawLine(L.PolylineCm[I] + FVector(0, 0, EditLineLiftCm), L.PolylineCm[I + 1] + FVector(0, 0, EditLineLiftCm), Colour, Foreground, L.bSelected ? 24.f : 16.f);
		}
	}
	// Handles: discs 7 px in radius, 10 px and gold when hovered (the prototype's HandlePx / HandleHoverPx).
	AActor* Owner = GetOwner();
	if (!Owner || Preview.Handles.Num() == 0)
	{
		return;
	}
	if (!Dots)
	{
		Dots = ICPTileMesh::Create(*Owner, FName(TEXT("OverlayDots")));
	}
	for (int32 Section = 0; Section < 2; ++Section)
	{
		const bool bHoverSection = Section == 1;
		UMaterialInstanceDynamic* Mat = RingMaterial(bHoverSection ? Theme.HandleHover : Theme.Handle);
		if (!Mat)
		{
			continue;
		}
		const double Radius = (bHoverSection ? Theme.HandleHoverPx : Theme.HandlePx) * CmPerPx;
		FCPMeshSection D;
		bool bAny = false;
		constexpr int32 Sides = 20;
		for (const FCPUEPreviewHandle& H : Preview.Handles)
		{
			if (H.bHover != bHoverSection)
			{
				continue;
			}
			const FVector P = H.PosCm + FVector(0, 0, 50.0);   // handles sit 0.5 m above the point
			if (!bAny)
			{
				D.OriginUeCm[0] = P.X;
				D.OriginUeCm[1] = P.Y;
				D.OriginUeCm[2] = P.Z;
				bAny = true;
			}
			const FVector C0(P.X - D.OriginUeCm[0], P.Y - D.OriginUeCm[1], P.Z - D.OriginUeCm[2]);
			const std::int32_t Base = static_cast<std::int32_t>(D.Position.size());
			D.Position.push_back({static_cast<float>(C0.X), static_cast<float>(C0.Y), static_cast<float>(C0.Z)});
			D.Normal.push_back({0.f, 0.f, 1.f});
			D.TangentX.push_back({0.f, 1.f, 0.f});
			D.UV0.push_back({0.f, 0.f});
			for (int32 I = 0; I < Sides; ++I)
			{
				const double A = 2.0 * PI * I / Sides;
				D.Position.push_back({static_cast<float>(C0.X + FMath::Cos(A) * Radius), static_cast<float>(C0.Y + FMath::Sin(A) * Radius), static_cast<float>(C0.Z)});
				D.Normal.push_back({0.f, 0.f, 1.f});
				D.TangentX.push_back({0.f, 1.f, 0.f});
				D.UV0.push_back({0.f, 0.f});
			}
			for (int32 I = 0; I < Sides; ++I)
			{
				const std::int32_t A0 = Base + 1 + I, A1 = Base + 1 + (I + 1) % Sides;
				const bool bUp = SignedAreaUp(D.Position[Base], D.Position[A0], D.Position[A1]) > 0.f;
				D.Indices.insert(D.Indices.end(), bUp ? std::initializer_list<std::int32_t>{Base, A0, A1} : std::initializer_list<std::int32_t>{Base, A1, A0});
			}
		}
		if (bAny)
		{
			Dots->SetSection(Section, D, Mat);
		}
	}
}
