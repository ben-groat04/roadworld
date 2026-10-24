#pragma once

// Plain data of the road-drawing tool: what a pointer looks like going in, and what the preview, a click and a finish
// look like coming out. Everything is in the SIM frame (metres, x east, y north, z up, doubles); the World module turns
// it into Unreal's frame. No Unreal types, no sim_core types. It must not know how the data is drawn or shown.

#include "CPCommand.h"
#include "CPFrame.h"
#include "CPSimApi.h"
#include "CPToolUi.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct FCPPointerInput
{
	CPFrame::FD3 OriginSim;                 // pointer ray origin
	CPFrame::FD3 DirSim;                    // pointer ray direction (need not be unit length)
	double MetresPerPixelPerMetre = 0;      // 2 tan(fov/2) / viewport height: ground metres per screen pixel per metre of distance
	double MetresPerPixel = 0;              // ground metres per screen pixel at the cursor, when the host knows it (it wins over the per-metre value)
	bool bHasSurfaceHit = false;            // the host hit a road surface (a bridge deck) nearer than the ground
	CPFrame::FD3 SurfaceHitSim;             // ... here
};

struct FCPToolModifiers
{
	bool bSnapOff = false;                  // Shift held
};

enum class ECPSnapKind : std::uint8_t { Free, Angle, Guide, End, Node, Road };
enum class ECPGuideKind : std::uint8_t { None, Line, Offset };
enum class ECPIssueCode : std::uint8_t
{
	MinSpan, Fold, CannotFit, Crossing, NoRegion,                                        // errors
	RadiusBelowMinimum, GradeAboveAdvisory, BridgeNeeded, TunnelNeeded, G1Fallback,      // advisories
};

struct FCPPreviewIssue
{
	ECPIssueCode Code = ECPIssueCode::CannotFit;
	std::string Text;
};

struct FCPPreviewGuide
{
	ECPGuideKind Kind = ECPGuideKind::None;
	std::vector<CPFrame::FD3> Polyline;     // draped on the ground
	bool bFaint = false;                    // the angle / length grid line
};

struct FCPPreviewRibbon
{
	std::vector<CPFrame::FD3> Committed;    // fitted centreline up to the last clicked point
	std::vector<CPFrame::FD3> Hover;        // last clicked point to the cursor
	double WidthM = 0;                      // TOTAL width one edge of the type represents: lanes, kerbs, footways, verges (sim_core Ribbon::width)
};

struct FCPPreviewReadouts
{
	double LengthM = 0, SpanLengthM = 0;
	double MinRadiusM = 0, EndRadiusM = 0;  // infinity on a straight
	double MaxGradePct = 0, GradePct = 0;
	double HeightM = 0;                     // cursor height
	double HeadingDeg = 0;                  // compass degrees (0 north, clockwise) at the cursor
	bool bG2 = true;                        // the curvature-continuous solve succeeded (false: G1 fallback)
};

/** Edit mode: a road line to draw (the hovered road, the selected road), one colour (0xRRGGBB, from the theme). */
struct FCPPreviewLine
{
	std::vector<CPFrame::FD3> Polyline;
	std::uint32_t Rgb = 0xffffff;
	bool bSelected = false;
};

/** Edit mode: one control point of the selected road (a white handle; gold and larger when hovered). */
struct FCPPreviewHandle
{
	CPFrame::FD3 Pos;
	bool bHover = false;
	bool bNode = false;                     // a junction / road end: moving it moves every road at the node
};

struct FCPToolPreview
{
	bool bEditMode = false;                 // the edit tool made this preview (EditLines and Handles are used, the ring and dots are not)
	bool bDragging = false;                 // edit mode: a handle is being dragged (Ribbons is the changed road, Errors say a release is refused)
	bool bHasSelection = false;
	std::vector<FCPPreviewLine> EditLines;
	std::vector<FCPPreviewHandle> Handles;
	bool bHasPick = false;                  // the ray hit something; the rest is meaningless otherwise
	CPFrame::FD3 Cursor;                    // resolved (snapped) cursor point
	ECPSnapKind Snap = ECPSnapKind::Free;
	FCPPreviewGuide Guide;
	std::vector<CPFrame::FD3> Clicked;      // points placed so far
	std::vector<FCPPreviewRibbon> Ribbons;  // one per carriageway; empty before the first click
	std::vector<FCPPreviewIssue> Errors;    // hard: a click is refused
	std::vector<FCPPreviewIssue> Advisories;
	FCPPreviewReadouts Readouts;
	bool bStrokeActive = false;
	double HeightOffsetM = 0;               // PgUp / PgDn offset of the next point
	bool bOneWay = false;
	std::string RoadTypeId, RoadTypeName;
	bool bRoadTypeDual = false;             // a dual type draws two carriageways unless one-way is on
	bool bRefusalActive = false;            // a refused finish / click is still in force (also listed in Errors)
	std::vector<FCPHudLine> HudLines;       // the HUD, from cp::draw_hud (set even without a pick)
	FCPProfileData Profile;                 // the profile panel's series for the stroke including the hover segment

	bool Ok() const { return bHasPick && Errors.empty(); }
};

struct FCPToolFinishResult
{
	bool bOk = false;
	std::string Error;                      // why not (kept visible by the host)
	FCPCommandHandle Command;               // set when bOk: the host submits it to the sim world
	bool bMadeJunction = false;             // an edit that made junctions: the edited road's id is gone after the command, reselect at Anchor
	CPFrame::FD3 Anchor;
};

struct FCPToolClickResult
{
	bool bAdded = false;                    // a point was placed
	bool bFinished = false;                 // the stroke ended: Finish is set
	bool bAutoFinished = false;             // ... because the click snapped onto a road end / node / road
	std::vector<FCPPreviewIssue> Errors;    // why nothing was added
	FCPToolFinishResult Finish;             // when bFinished, or when an attempted finish was refused (Error)
};

struct FCPRoadTypeInfo
{
	std::string Id, Name;
	bool bDual = false;
	bool bTwoWay = false;
	bool bRoundaboutRing = false;           // not a type the player draws
};

/** A road coloured per centreline vertex for the colour modes (C key): one strip along one edge. Sim frame. */
struct FCPHeatStrip
{
	std::vector<CPFrame::FD3> Centreline;   // one vertex per centreline sample (both ends included)
	std::vector<std::array<float, 3>> Rgb;  // sRGB 0..1 per vertex, as written in the region data
	double WidthM = 0;                      // total width of what one edge of the road type represents
};
