#pragma once

// FCPGradedGround: the ground the game draws where roads are, as render meshes. All of the work (sim_core's grading, the road
// surface imprint, the incremental regrade of only the tiles a changed road reaches, picking heights) is cp::GradedGround
// (cp/graded_ground.h, doctests in tests/test_graded_ground.cpp and test_ground_imprint.cpp). This class only converts its tiles
// to FCPMeshSection (the UE frame, normals from the 1 m heights) and back to the natural terrain mesh for tiles a road left.
//
// Only files of the Sim module include this (it includes sim_core). It must not know about Unreal types beyond CPFrame/CPMeshData,
// the world cache or the renderer: its output is FCPGroundTile (plain mesh data).

#include "CPSimCore.h"
#include "CPTileData.h"

#include "cp/graded_ground.h"

#include <cstdint>
#include <vector>

class FCPGradedGround
{
public:
	/** TileCells: heightfield cells per terrain tile side (the render layer's tile grid). */
	FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& Graph, int TileCells);

	/** False when the tile grid cannot be graded at 1 m (cell size not a whole number of metres): the ground stays natural. */
	bool Enabled() const { return Core.enabled(); }

	/** Re-grades after the graph changed (Cache is already updated and Changes is its change list): appends the tiles whose mesh changed
	 *  (graded again, newly graded, or back to natural). Only tiles the changed roads' footprints reach are regraded. */
	void Update(const cp::WorldCache& Cache, const cp::ChangeList& Changes, std::vector<FCPGroundTile>& Changed);

	/** Every currently graded tile (a render layer that starts after edits exist). */
	void AppendAll(std::vector<FCPGroundTile>& Out) const;

	/** The ground height the renderer shows at (X, Y): the graded mesh where a tile is graded, else the natural mesh (same triangulation). */
	double RenderedHeight(double X, double Y) const { return Core.height(X, Y); }
	/** The natural terrain MESH height (the triangulated heightfield the renderer draws where no road reaches). */
	double NaturalMeshHeight(double X, double Y) const { return Core.natural_height(X, Y); }
	bool IsGraded(double X, double Y) const { return Core.graded(X, Y); }
	std::size_t NumGradedTiles() const { return Core.num_tiles(); }
	/** Milliseconds the last Update spent (grading, imprint, meshing) and tiles it rebuilt / graded (for logs and the playtest). */
	double LastUpdateMs() const { return LastMs; }
	int LastRebuiltTiles() const { return LastRebuilt; }
	const cp::GradedGroundUpdate& LastStats() const { return Last; }

	int TileCells() const { return Core.tile_cells(); }

private:
	void MakeMesh(const cp::GroundTile& T, FCPMeshSection& Out) const;

	const cp::Heightfield& Hf;
	cp::GradedGround Core;
	double LastMs = 0;
	int LastRebuilt = 0;
	cp::GradedGroundUpdate Last;
};
