#pragma once

// FCPGradedGround: the ground the game draws where roads are. The natural terrain (4 m heightfield) is replaced, tile by
// tile, by sim_core's graded ground: the road's formation, cuts and fills and the verge blend (cp/grading.h, public API only:
// sample_graph_for_grading, classify_road, prepare_grading_roads, grade_tile_smooth_into). Tiles that no road reaches stay the
// natural mesh. A graded tile is a 1 m mesh of the same extent as the natural tile (same corners, same border heights, so
// tiles join), built from the graded ground sampled at 0.5 m texels.
//
// Only files of the Sim module include this (it includes sim_core). It must not know about Unreal types, the world cache or
// the renderer: its output is FCPGroundTile (plain mesh data).

#include "CPSimCore.h"
#include "CPTileData.h"

#include "cp/grading.h"

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

class FCPGradedGround
{
public:
	/** TileCells: heightfield cells per terrain tile side (the render layer's tile grid). */
	FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& Graph, int TileCells);

	/** False when the tile grid cannot be graded at 1 m (cell size not a whole number of metres): the ground stays natural. */
	bool Enabled() const { return bEnabled; }

	/** Re-grades after the graph changed (Cache is already updated: its road meshes are imprinted into the ground so the terrain meets the
	 *  rendered surface exactly, also inside junctions): appends the tiles whose mesh changed (graded again, newly graded, or back to natural). */
	void Update(const cp::WorldCache& Cache, std::vector<FCPGroundTile>& Changed);

	/** Every currently graded tile (a render layer that starts after edits exist). */
	void AppendAll(std::vector<FCPGroundTile>& Out) const;

	/** The ground height the renderer shows at (X, Y): the graded mesh where a tile is graded, else the natural mesh (same triangulation). */
	double RenderedHeight(double X, double Y) const;
	bool IsGraded(double X, double Y) const;
	std::size_t NumGradedTiles() const { return Tiles.size(); }
	/** Milliseconds the last Update spent grading, and tiles it rebuilt (for logs and the playtest). */
	double LastUpdateMs() const { return LastMs; }
	int LastRebuiltTiles() const { return LastRebuilt; }

	int TileCells() const { return Cells; }

private:
	struct FTile
	{
		std::uint64_t Signature = 0;
		std::vector<float> H;   // (Nx + 3) x (Ny + 3) heights at MeshRes spacing with a one-vertex halo; vertex (a, b) at origin + (a - 1, b - 1) * MeshRes
		int Nx = 0, Ny = 0;     // mesh cells per side
		double X0 = 0, Y0 = 0;  // south-west corner, sim metres
	};

	bool TileExtent(int I, int J, double& X0, double& Y0, int& Nx, int& Ny) const;
	double NaturalTri(double X, double Y) const;
	void BuildTile(int I, int J, const std::vector<cp::GradingRoad>& Roads, const cp::GradingParams& P, const cp::GroundFn& Natural, cp::GradeWorkspace& Ws, FTile& Out) const;
	void ImprintRoadSurfaces(const cp::WorldCache& Cache, FTile& T) const;
	std::uint64_t RoadMeshSignature(const cp::WorldCache& Cache, double X0, double Y0, double X1, double Y1) const;
	static double TriHeight(double H00, double H10, double H11, double H01, double Fx, double Fy);
	void MakeMesh(int I, int J, const FTile& T, FCPMeshSection& Out) const;

	const cp::Heightfield& Hf;
	const cp::RoadGraph& Graph;
	int Cells = 64;
	bool bEnabled = true;
	double MeshRes = 1.0;
	std::map<std::pair<int, int>, FTile> Tiles;
	double LastMs = 0;
	int LastRebuilt = 0;
};
