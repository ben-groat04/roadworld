#pragma once

// Conversions between sim_core's screen furniture (cp/tool_hud.h, cp/tool_tuning.h) and the plain structs of CPToolUi.h.
// Private to the Sim module (it includes cp/ headers).

#include "CPSimCore.h"
#include "CPToolUi.h"

namespace CPToolUiImpl
{
std::vector<FCPHudLine> ToHud(const std::vector<cp::HudLine>& Lines);
FCPProfileData ToProfile(const cp::ProfileSeries& Series);
cp::ColourMode ToCp(ECPColourMode Mode);
ECPColourMode FromCp(cp::ColourMode Mode);
FCPTuningField ToField(const cp::TuningField& Field, const cp::ToolTuning& Values);
}  // namespace CPToolUiImpl
