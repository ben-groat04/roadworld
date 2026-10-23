// Converts sim_core's HUD, profile, theme, tuning, help and inspect text into the plain structs of CPToolUi.h. No rule and no
// word lives here: every string and number comes from cp/tool_hud.h and cp/tool_tuning.h.
#include "CPToolUi.h"

#include "CPToolUiImpl.h"

namespace
{
ECPHudTone ToTone(cp::HudTone T)
{
	switch (T)
	{
	case cp::HudTone::Error: return ECPHudTone::Error;
	case cp::HudTone::Warning: return ECPHudTone::Warning;
	case cp::HudTone::Muted: return ECPHudTone::Muted;
	default: return ECPHudTone::Normal;
	}
}

FCPHudLine ToLine(const cp::HudLine& L)
{
	FCPHudLine Out;
	Out.Tone = ToTone(L.tone);
	for (const cp::HudRun& R : L.runs)
	{
		Out.Runs.push_back({R.text, R.bold, ToTone(R.tone)});
	}
	return Out;
}

FCPRingStyle ToRing(const cp::RingStyle& R)
{
	return {R.colour, R.radius_px};
}

FCPUiTheme BuildTheme()
{
	const cp::UiTheme& T = cp::ui_theme();
	FCPUiTheme O;
	O.RingEnd = ToRing(T.ring_end);
	O.RingNode = ToRing(T.ring_node);
	O.RingRoad = ToRing(T.ring_road);
	O.RingGuide = ToRing(T.ring_guide);
	O.RingAngle = ToRing(T.ring_angle);
	O.RingFree = ToRing(T.ring_free);
	O.Ghost = T.ghost;
	O.GhostError = T.ghost_error;
	O.GhostOpacity = T.ghost_opacity;
	O.GuideLine = T.guide_line;
	O.GuideFaint = T.guide_faint;
	O.GuideFaintOpacity = T.guide_faint_opacity;
	O.GuideDashM = T.guide_dash;
	O.GuideGapM = T.guide_gap;
	O.PointDot = T.point_dot;
	O.PointDotPx = T.point_dot_px;
	O.EditHoverLine = T.edit_hover_line;
	O.EditSelectedLine = T.edit_selected_line;
	O.Handle = T.handle;
	O.HandleHover = T.handle_hover;
	O.HandlePx = T.handle_px;
	O.HandleHoverPx = T.handle_hover_px;
	O.TurnLeft = T.turn_left;
	O.TurnRight = T.turn_right;
	O.TurnStraight = T.turn_straight;
	O.TurnUturn = T.turn_uturn;
	O.TurnMerge = T.turn_merge;
	O.TurnDiverge = T.turn_diverge;
	O.TurnOther = T.turn_other;
	O.TurnDisabled = T.turn_disabled;
	O.Text = T.text;
	O.Muted = T.muted;
	O.Accent = T.accent;
	O.Error = T.error;
	O.Warning = T.warning;
	return O;
}
}  // namespace

std::string FCPHudLine::Text() const
{
	std::string S;
	for (const FCPHudRun& R : Runs)
	{
		S += R.Text;
	}
	return S;
}

namespace CPToolUiImpl
{
std::vector<FCPHudLine> ToHud(const std::vector<cp::HudLine>& Lines)
{
	std::vector<FCPHudLine> Out;
	Out.reserve(Lines.size());
	for (const cp::HudLine& L : Lines)
	{
		Out.push_back(ToLine(L));
	}
	return Out;
}

FCPProfileData ToProfile(const cp::ProfileSeries& P)
{
	FCPProfileData D;
	D.EmptyText = cp::profile_empty_text();
	D.bValid = P.valid && P.stations.size() >= 2 && P.length > 0;
	if (!D.bValid)
	{
		return D;
	}
	D.Length = P.length;
	D.WallCap = P.wall_cap;
	D.MaxGradePct = P.max_grade_pct;
	D.ZMin = P.z_min;
	D.ZMax = P.z_max;
	D.bHasWater = P.water_level.has_value();
	D.WaterLevel = P.water_level.value_or(0.0);
	for (const cp::ProfileStation& S : P.stations)
	{
		D.Stations.push_back({S.s, S.road_z, S.ground_z, S.depth, S.grade_pct, S.water_depth});
	}
	for (std::size_t I = 0; I + 1 < P.stations.size(); ++I)
	{
		const double Mean = (P.stations[I].depth + P.stations[I + 1].depth) * 0.5;
		switch (cp::profile_band(Mean, P.wall_cap))
		{
		case cp::ProfileBand::Cut: D.Bands.push_back(ECPProfileBand::Cut); break;
		case cp::ProfileBand::Fill: D.Bands.push_back(ECPProfileBand::Fill); break;
		case cp::ProfileBand::OverCap: D.Bands.push_back(ECPProfileBand::OverCap); break;
		}
	}
	for (const cp::ProfileGrade& G : P.grades)
	{
		D.Grades.push_back({G.s0, G.s1, G.z0, G.z1, G.s_mid, G.grade_pct, G.label, G.over_limit});
	}
	for (const cp::ProfileCurve& C : P.curves)
	{
		D.Curves.push_back({C.s, C.z, C.length, C.s0, C.s1});
	}
	for (const cp::ProfileStructure& S : P.structures)
	{
		D.Structures.push_back({S.s0, S.s1, S.kind == cp::StructureKind::Bridge});
	}
	const cp::ProfileAxes A = cp::profile_axes(P);
	D.Axes.ZLo = A.z_lo;
	D.Axes.ZHi = A.z_hi;
	for (const double X : A.x_ticks)
	{
		D.Axes.XTicks.push_back(X);
		D.Axes.XLabels.push_back(cp::profile_x_label(X));
	}
	for (const double Z : A.z_ticks)
	{
		D.Axes.ZTicks.push_back(Z);
		D.Axes.ZLabels.push_back(cp::profile_z_label(Z));
	}
	D.Title = cp::profile_title(P);
	return D;
}

cp::ColourMode ToCp(ECPColourMode M)
{
	switch (M)
	{
	case ECPColourMode::Curvature: return cp::ColourMode::Curvature;
	case ECPColourMode::Gradient: return cp::ColourMode::Gradient;
	default: return cp::ColourMode::Plain;
	}
}

ECPColourMode FromCp(cp::ColourMode M)
{
	switch (M)
	{
	case cp::ColourMode::Curvature: return ECPColourMode::Curvature;
	case cp::ColourMode::Gradient: return ECPColourMode::Gradient;
	default: return ECPColourMode::Plain;
	}
}

FCPTuningField ToField(const cp::TuningField& F, const cp::ToolTuning& Values)
{
	FCPTuningField O;
	O.Key = F.key;
	O.Label = F.label;
	O.Value = Values.*(F.member);
	O.Min = F.min;
	O.Max = F.max;
	O.Step = F.step;
	O.Scope = F.scope == cp::TuningScope::Tool ? ECPTuningScope::Tool : (F.scope == cp::TuningScope::Region ? ECPTuningScope::Region : ECPTuningScope::World);
	O.bRegrades = F.regrades;
	O.ValueText = cp::tuning_value_text(F, O.Value);
	return O;
}
}  // namespace CPToolUiImpl

namespace CPToolUi
{
const FCPUiTheme& Theme()
{
	static const FCPUiTheme T = BuildTheme();
	return T;
}

FCPHelpData Help(const std::vector<std::string>& RoadTypeNames)
{
	FCPHelpData D;
	D.Title = cp::help_title();
	for (const cp::HelpRow& R : cp::help_rows(RoadTypeNames))
	{
		D.Rows.push_back({R.keys, R.meaning});
	}
	D.Paragraph = cp::help_paragraph();
	return D;
}

const char* ColourModeName(ECPColourMode M)
{
	return cp::colour_mode_name(CPToolUiImpl::ToCp(M));
}

ECPColourMode NextColourMode(ECPColourMode M)
{
	return CPToolUiImpl::FromCp(cp::next_colour_mode(CPToolUiImpl::ToCp(M)));
}

std::string InspectIdleText()
{
	return cp::inspect_idle_text();
}

std::string InspectStatusText(const std::string& File, int Roads, int Junctions, int BridgeSamples, int TunnelSamples, int Connectors, int Disabled, bool bConnectorsOn)
{
	return cp::inspect_status_text(File, Roads, Junctions, BridgeSamples, TunnelSamples, Connectors, Disabled, bConnectorsOn);
}

FCPHudLine ErrorLine(const std::string& Text)
{
	return ToLine(cp::error_hud_line(Text));
}
}  // namespace CPToolUi
