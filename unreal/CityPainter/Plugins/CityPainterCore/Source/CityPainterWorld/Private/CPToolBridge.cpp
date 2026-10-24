#include "CPToolBridge.h"

#include "CPFrame.h"

namespace
{
FVector ToUE(const CPFrame::FD3& Sim)
{
	const CPFrame::FD3 U = CPFrame::SimToUE(Sim);
	return FVector(U.X, U.Y, U.Z);
}

TArray<FVector> ToUE(const std::vector<CPFrame::FD3>& Sim)
{
	TArray<FVector> Out;
	Out.Reserve(static_cast<int32>(Sim.size()));
	for (const CPFrame::FD3& P : Sim)
	{
		Out.Add(ToUE(P));
	}
	return Out;
}
}  // namespace

namespace CPToolBridge
{
FString ToFString(const std::string& S)
{
	return FString(UTF8_TO_TCHAR(S.c_str()));
}

std::string ToStd(const FString& S)
{
	const FTCHARToUTF8 Utf8(*S);
	return std::string(Utf8.Get(), Utf8.Length());
}

FCPPointerInput PointerFromUE(const FVector& OriginCm, const FVector& DirectionUE, double MetresPerPixelPerMetre)
{
	FCPPointerInput P;
	P.OriginSim = CPFrame::UEToSim({OriginCm.X, OriginCm.Y, OriginCm.Z});
	P.DirSim = CPFrame::UEDirToSim({DirectionUE.X, DirectionUE.Y, DirectionUE.Z});
	P.MetresPerPixelPerMetre = MetresPerPixelPerMetre;
	return P;
}

FCPPointerInput PointerFromUE(const FVector& OriginCm, const FVector& DirectionUE, double MetresPerPixelPerMetre, double MetresPerPixel, const FVector* SurfaceHitCm)
{
	FCPPointerInput P = PointerFromUE(OriginCm, DirectionUE, MetresPerPixelPerMetre);
	P.MetresPerPixel = MetresPerPixel;
	if (SurfaceHitCm)
	{
		P.bHasSurfaceHit = true;
		P.SurfaceHitSim = CPFrame::UEToSim({SurfaceHitCm->X, SurfaceHitCm->Y, SurfaceHitCm->Z});
	}
	return P;
}

TArray<FCPUEHeatStrip> HeatToUE(const std::vector<FCPHeatStrip>& Strips)
{
	TArray<FCPUEHeatStrip> Out;
	Out.Reserve(static_cast<int32>(Strips.size()));
	for (const FCPHeatStrip& S : Strips)
	{
		FCPUEHeatStrip& U = Out.AddDefaulted_GetRef();
		U.WidthM = S.WidthM;
		U.CentrelineCm = ToUE(S.Centreline);
		for (const std::array<float, 3>& C : S.Rgb)
		{
			U.Colours.Add(FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(FMath::Clamp(C[0], 0.f, 1.f) * 255.f + 0.5f), static_cast<uint8>(FMath::Clamp(C[1], 0.f, 1.f) * 255.f + 0.5f), static_cast<uint8>(FMath::Clamp(C[2], 0.f, 1.f) * 255.f + 0.5f))));
		}
	}
	return Out;
}

TArray<FCPUEIssue> IssuesToUE(const std::vector<FCPPreviewIssue>& Issues)
{
	TArray<FCPUEIssue> Out;
	for (const FCPPreviewIssue& I : Issues)
	{
		Out.Add({I.Code, ToFString(I.Text)});
	}
	return Out;
}

FCPUEToolPreview PreviewToUE(const FCPToolPreview& In)
{
	FCPUEToolPreview Out;
	Out.bHasPick = In.bHasPick;
	Out.bStrokeActive = In.bStrokeActive;
	Out.bOneWay = In.bOneWay;
	Out.HeightOffsetM = In.HeightOffsetM;
	Out.RoadTypeName = ToFString(In.RoadTypeName);
	Out.bRoadTypeDual = In.bRoadTypeDual;
	Out.bRefusalActive = In.bRefusalActive;
	Out.HudLines = In.HudLines;
	Out.bEditMode = In.bEditMode;
	Out.bDragging = In.bDragging;
	for (const FCPPreviewLine& L : In.EditLines)
	{
		FCPUEPreviewLine& Line = Out.EditLines.AddDefaulted_GetRef();
		Line.PolylineCm = ToUE(L.Polyline);
		Line.Rgb = L.Rgb;
		Line.bSelected = L.bSelected;
	}
	for (const FCPPreviewHandle& H : In.Handles)
	{
		FCPUEPreviewHandle& Handle = Out.Handles.AddDefaulted_GetRef();
		Handle.PosCm = ToUE(H.Pos);
		Handle.bHover = H.bHover;
		Handle.bNode = H.bNode;
	}
	if (In.bEditMode)
	{
		Out.Profile = In.Profile;   // the edit tool shows the selected / hovered road's profile even without a pick
	}
	if (!In.bHasPick)
	{
		return Out;
	}
	Out.CursorCm = ToUE(In.Cursor);
	Out.Snap = In.Snap;
	Out.Guide.Kind = In.Guide.Kind;
	Out.Guide.PolylineCm = ToUE(In.Guide.Polyline);
	Out.Guide.bFaint = In.Guide.bFaint;
	Out.ClickedCm = ToUE(In.Clicked);
	for (const FCPPreviewRibbon& R : In.Ribbons)
	{
		FCPUEPreviewRibbon& Rib = Out.Ribbons.AddDefaulted_GetRef();
		Rib.CommittedCm = ToUE(R.Committed);
		Rib.HoverCm = ToUE(R.Hover);
		Rib.WidthM = R.WidthM;
	}
	Out.Errors = IssuesToUE(In.Errors);
	Out.Advisories = IssuesToUE(In.Advisories);
	Out.Readouts = In.Readouts;
	Out.Profile = In.Profile;
	return Out;
}
}  // namespace CPToolBridge
