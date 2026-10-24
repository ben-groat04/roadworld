#pragma once

// The displayed ground's colour (linear RGB) at a point from base height, slope, how far the graded ground left the base ground
// (cut and fill) and the water level: the road-draw prototype's terrain shader (prototypes/road-draw/src/terrain.js, fragment
// colour block) with its constants read from the region pack (cp::GroundLookRules). Pure function, no Unreal.

#include "cp/region_pack.h"

namespace CPGroundColour
{
struct FRgb
{
	float R, G, B;
};

/** Linear colour. HBase: base ground height m; Slope: rise over run of the shown surface; Delta: shown height minus base height (m, negative = cut). */
FRgb At(const cp::GroundLookRules& Look, double X, double Y, double HBase, double Slope, double Delta, double WaterLevel);
/** The display colour of a 0xRRGGBB value squared to linear, as the prototype does. */
FRgb FromHex(std::uint32_t Rgb);
}  // namespace CPGroundColour
