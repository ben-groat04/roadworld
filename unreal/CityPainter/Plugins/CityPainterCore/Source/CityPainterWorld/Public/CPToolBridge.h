#pragma once

// The tool data in Unreal's frame. The Sim module speaks sim metres; everything above the World module (render overlay,
// game tools, HUD) speaks Unreal centimetres. This is the one place where the tool's pointer and preview cross that
// border (through CPFrame.h), the same job UCPWorldSubsystem::PickGroundUE does for ground picks. It must not know how
// the data is drawn or what the player pressed.

#include "CoreMinimal.h"

#include "CPToolTypes.h"

struct FCPUEPreviewRibbon
{
	TArray<FVector> CommittedCm, HoverCm;   // centreline up to the last clicked point / on to the cursor
	double WidthM = 0;
};

struct FCPUEPreviewGuide
{
	ECPGuideKind Kind = ECPGuideKind::None;
	TArray<FVector> PolylineCm;
	bool bFaint = false;
};

struct FCPUEIssue
{
	ECPIssueCode Code = ECPIssueCode::CannotFit;
	FString Text;
};

struct FCPUEPreviewLine
{
	TArray<FVector> PolylineCm;
	uint32 Rgb = 0xffffff;
	bool bSelected = false;
};

struct FCPUEPreviewHandle
{
	FVector PosCm = FVector::ZeroVector;
	bool bHover = false;
	bool bNode = false;
};

struct FCPUEToolPreview
{
	bool bEditMode = false;
	bool bDragging = false;
	TArray<FCPUEPreviewLine> EditLines;
	TArray<FCPUEPreviewHandle> Handles;
	bool bHasPick = false;
	FVector CursorCm = FVector::ZeroVector;
	ECPSnapKind Snap = ECPSnapKind::Free;
	FCPUEPreviewGuide Guide;
	TArray<FVector> ClickedCm;
	TArray<FCPUEPreviewRibbon> Ribbons;
	TArray<FCPUEIssue> Errors, Advisories;
	FCPPreviewReadouts Readouts;            // metres / percent / degrees: frame independent
	bool bStrokeActive = false;
	bool bOneWay = false;
	double HeightOffsetM = 0;
	FString RoadTypeName;
	bool bRoadTypeDual = false;
	double MetresPerPixel = 0;              // ground metres per screen pixel at the cursor (for constant-size overlay marks)
	bool bRefusalActive = false;            // the sim holds a refused finish (also in Errors)
	std::vector<FCPHudLine> HudLines;          // cp::draw_hud, unchanged
	FCPProfileData Profile;                 // the profile panel's series (std containers: it stays plain data)

	bool HasErrors() const { return Errors.Num() > 0; }   // red ghost = the preview reports an error (the sim keeps a refused finish in Errors while it is in force)
};

/** A road coloured per centreline vertex (colour modes), in Unreal's frame. */
struct FCPUEHeatStrip
{
	TArray<FVector> CentrelineCm;
	TArray<FLinearColor> Colours;           // linear, converted from the sRGB values of the region data
	double WidthM = 0;
	double LiftCm = 6.0;                    // above the road surface (connector lines sit higher than road strips)
};

/** A filled polygon (junction carriageway, pavement, island, gore) as triangles, in Unreal's frame; one colour. */
struct FCPUEHeatPoly
{
	TArray<FVector> VertsCm;
	TArray<int32> Tris;                     // triples of indices into VertsCm
	FLinearColor Colour = FLinearColor::White;
	double LiftCm = 4.0;
};

namespace CPToolBridge
{
CITYPAINTERWORLD_API FString ToFString(const std::string& S);
CITYPAINTERWORLD_API std::string ToStd(const FString& S);
/** A pointer ray in Unreal's frame (centimetres) to the sim frame. */
CITYPAINTERWORLD_API FCPPointerInput PointerFromUE(const FVector& OriginCm, const FVector& DirectionUE, double MetresPerPixelPerMetre);
/** The same with the pixel scale at the ground hit (metres per pixel; 0 = unknown) and an optional hit on a road surface (a bridge deck). */
CITYPAINTERWORLD_API FCPPointerInput PointerFromUE(const FVector& OriginCm, const FVector& DirectionUE, double MetresPerPixelPerMetre, double MetresPerPixel, const FVector* SurfaceHitCm);
CITYPAINTERWORLD_API TArray<FCPUEHeatStrip> HeatToUE(const std::vector<FCPHeatStrip>& Strips);
CITYPAINTERWORLD_API FCPUEToolPreview PreviewToUE(const FCPToolPreview& Preview);
CITYPAINTERWORLD_API TArray<FCPUEIssue> IssuesToUE(const std::vector<FCPPreviewIssue>& Issues);
}  // namespace CPToolBridge
