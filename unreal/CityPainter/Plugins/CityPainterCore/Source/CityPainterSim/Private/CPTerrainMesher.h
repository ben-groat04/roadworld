#pragma once

// Turns a rectangle of a cp::Heightfield into a FCPMeshSection in the UE frame (positions, smooth normals from the
// whole field, UVs in sim metres, tangents). Pure function; it must not know about tile lifetime, materials or Unreal.

#include "CPMeshData.h"

namespace cp
{
class Heightfield;
struct GroundLookRules;
}

namespace CPTerrain
{
/** What colours the ground: the region's look, the BASE (natural) heightfield (the shown field may be graded) and the water level. */
struct FGroundStyle
{
	const cp::GroundLookRules* Look = nullptr;
	const cp::Heightfield* Base = nullptr;
	double WaterLevel = 14.0;
};
/** Style null: no vertex colours (white). With a style every vertex carries its linear ground colour (the ground material reads it). */
void BuildTile(const cp::Heightfield& Field, int CellI0, int CellJ0, int Cells, FCPMeshSection& Out, const FGroundStyle* Style = nullptr);
}
