#pragma once

// The screen furniture of the road tool as plain data, produced by sim_core (cp/tool_hud.h, cp/tool_tuning.h) and handed
// on unchanged: the HUD's runs of text with their tones, the profile panel's series, the interface theme (colours and
// pixel sizes), the tuning fields, the help rows and the inspect bar text. No Unreal types, no sim_core types. The
// widgets that draw these live in the game module; they add no words and no numbers of their own.

#include "CPSimApi.h"

#include <cstdint>
#include <string>
#include <vector>

// ---- HUD (cp::draw_hud) ----
enum class ECPHudTone : std::uint8_t { Normal, Error, Warning, Muted };

struct FCPHudRun
{
	std::string Text;                       // UTF-8
	bool bBold = false;
	ECPHudTone Tone = ECPHudTone::Normal;
};

struct FCPHudLine
{
	std::vector<FCPHudRun> Runs;
	ECPHudTone Tone = ECPHudTone::Normal;   // the whole line's tone
	CITYPAINTERSIM_API std::string Text() const;   // the runs joined
};

// ---- colour modes (C key, cp/road_heat.h) ----
enum class ECPColourMode : std::uint8_t { Plain, Curvature, Gradient };

// ---- profile panel (cp::ProfileSeries and cp/tool_hud.h profile_*) ----
enum class ECPProfileBand : std::uint8_t { Cut, Fill, OverCap };

struct FCPProfileStation { double S = 0, RoadZ = 0, GroundZ = 0, Depth = 0, GradePct = 0, WaterDepth = 0; };
struct FCPProfileGrade { double S0 = 0, S1 = 0, Z0 = 0, Z1 = 0, SMid = 0, GradePct = 0; std::string Label; bool bOverLimit = false; };
struct FCPProfileCurve { double S = 0, Z = 0, Length = 0, S0 = 0, S1 = 0; };
struct FCPProfileStructure { double S0 = 0, S1 = 0; bool bBridge = true; };

struct FCPProfileAxes
{
	std::vector<double> XTicks;             // metres along the road
	std::vector<std::string> XLabels;
	double ZLo = 0, ZHi = 0;                // padded extent
	std::vector<double> ZTicks;
	std::vector<std::string> ZLabels;       // "60 m"
};

struct FCPProfileData
{
	bool bValid = false;
	double Length = 0, WallCap = 0, MaxGradePct = 0, ZMin = 0, ZMax = 0;
	bool bHasWater = false;
	double WaterLevel = 0;
	std::vector<FCPProfileStation> Stations;
	std::vector<ECPProfileBand> Bands;      // one per interval between consecutive stations
	std::vector<FCPProfileGrade> Grades;
	std::vector<FCPProfileCurve> Curves;
	std::vector<FCPProfileStructure> Structures;
	FCPProfileAxes Axes;
	std::string Title;                      // "Profile . 224 m . vs original ground . ..."
	std::string EmptyText;                  // shown when !bValid
};

// ---- theme (cp::UiTheme): 0xRRGGBB, sizes in screen pixels ----
struct FCPRingStyle { std::uint32_t Colour = 0xffffff; double RadiusPx = 11; };

struct FCPUiTheme
{
	FCPRingStyle RingEnd, RingNode, RingRoad, RingGuide, RingAngle, RingFree;
	std::uint32_t Ghost = 0, GhostError = 0;
	double GhostOpacity = 0.55;
	std::uint32_t GuideLine = 0, GuideFaint = 0;
	double GuideFaintOpacity = 0.5;
	double GuideDashM = 4, GuideGapM = 3;
	std::uint32_t PointDot = 0;
	double PointDotPx = 4;
	std::uint32_t EditHoverLine = 0, EditSelectedLine = 0, Handle = 0, HandleHover = 0;
	double HandlePx = 7, HandleHoverPx = 10;
	std::uint32_t TurnLeft = 0, TurnRight = 0, TurnStraight = 0, TurnUturn = 0, TurnMerge = 0, TurnDiverge = 0, TurnOther = 0, TurnDisabled = 0;
	std::uint32_t Text = 0, Muted = 0, Accent = 0, Error = 0, Warning = 0;
};

// ---- tuning panel (cp::tool_tuning) ----
enum class ECPTuningScope : std::uint8_t { Tool, Region, World };

struct FCPTuningField
{
	std::string Key, Label;
	double Value = 0, Min = 0, Max = 0, Step = 0;
	ECPTuningScope Scope = ECPTuningScope::Tool;
	bool bRegrades = false;                 // changing it re-runs grading of the whole network
	std::string ValueText;                  // "15", "0.25": what the panel prints next to the label
};

// ---- help overlay, inspect bar ----
struct FCPHelpRow { std::string Keys, Meaning; };

struct FCPHelpData
{
	std::string Title;
	std::vector<FCPHelpRow> Rows;
	std::string Paragraph;
};

namespace CPToolUi
{
CITYPAINTERSIM_API const FCPUiTheme& Theme();
/** The 14 rows of the prototype's help table; `RoadTypeNames` are the types keys 1 2 3 4 select. */
CITYPAINTERSIM_API FCPHelpData Help(const std::vector<std::string>& RoadTypeNames);
CITYPAINTERSIM_API const char* ColourModeName(ECPColourMode Mode);
CITYPAINTERSIM_API ECPColourMode NextColourMode(ECPColourMode Mode);
CITYPAINTERSIM_API std::string InspectIdleText();
CITYPAINTERSIM_API std::string InspectStatusText(const std::string& File, int Roads, int Junctions, int BridgeSamples, int TunnelSamples, int Connectors, int Disabled, bool bConnectorsOn);
/** A red / amber line for a refusal the host holds outside a preview ("X text"). */
CITYPAINTERSIM_API FCPHudLine ErrorLine(const std::string& Text);
}  // namespace CPToolUi
