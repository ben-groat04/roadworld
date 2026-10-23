#pragma once

// FCPSimWorld: the engine-facing facade over sim_core and the ONLY place (with the Private/ files of this module)
// that includes cp/ headers. Plain C++: no UObjects, no Unreal types. Queries are in the SIM frame (metres,
// doubles); mesh output is in the UE frame (see CPFrame.h).
//
// Content: the seeded test world (terrain, ground picking, terrain tile meshes) and, when the region pack loads, the
// road graph with its command stack and world cache. Edits (Submit / Undo / Redo) run the cache update and return the
// tiles that changed as plain snapshots (CPTileData.h); the road-drawing tool session is reached through ToolSession().
// The update runs synchronously on the calling thread (milestone M2); it is a single private function
// (RunCacheUpdate) so a worker can take it over without touching callers (milestone M4).
// It must not know about actors, components, materials, input or the viewport.

#include "CPFrame.h"
#include "CPMeshData.h"
#include "CPSimApi.h"
#include "CPTileData.h"
#include "CPToolSession.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct FCPSimWorldConfig
{
	std::string DataDir;           // absolute <repo>/data; empty = no region pack, so no roads
	std::string RegionId = "uk";
	std::uint64_t Seed = 1;
	double SizeM = 2048.0;         // square test world centred on the sim origin
	double CellM = 4.0;            // terrain heightfield cell size
	int GroundTileCells = 64;      // heightfield cells per terrain mesh tile side (the render layer draws the terrain in tiles of this size)
	bool bAsyncGround = true;      // the ground regrade runs on a worker thread and the tiles arrive through PollGround (a few per frame); false (-CPSyncGround) = inline in the edit, for the before/after timing
	bool bGradeGround = true;      // false = the old behaviour (terrain stays natural under roads); command line -CPNoGrade, for before/after pictures and the failing-first check
	bool bVegetationLayers = true; // register the world_cover / vegetation sim layers (not rendered yet)
};

struct FCPTerrainGrid
{
	double MinX = 0, MinY = 0, MaxX = 0, MaxY = 0;  // sim metres
	double CellM = 1;
	int Nx = 0, Ny = 0;                              // heightfield samples
};

struct FCPGroundPick
{
	CPFrame::FD3 PointSim;     // sim metres
	double Distance = 0;       // metres along the ray
	double HeightM = 0;        // == PointSim.Z
	double SlopeRiseRun = 0;   // gradient magnitude at the point
	bool bGraded = false;      // the point is on a graded ground tile (road earthworks), so HeightM is the graded ground, not the natural terrain
};

/** What one edit's regrade cost per thread (see FCPGroundEditTiming in the Sim module's private CPGradedGround.h), milliseconds. */
struct FCPGroundTimingRecord
{
	double PlanMs = 0;           // game thread, inside the edit
	double ExecuteMs = 0;        // worker thread (or inline when synchronous)
	double ApplyMs = 0;          // game thread: meshing and applying tiles, over all frames
	double MaxApplySliceMs = 0;  // longest single frame's share of ApplyMs
	double ReadyMs = 0;          // wall time from the edit until its last tile was applied
	int Tiles = 0;
	bool bAsync = false;
};

/** What the last edit's re-grading spent, for the playtest log and the budget check (milliseconds). */
struct FCPGradingStats
{
	double TotalMs = 0;        // grading, imprint and meshing of the changed tiles
	double CoreMs = 0;         // sim_core part (resample, prepare, grade, imprint)
	double SampleMs = 0, PrepareMs = 0, GradeMs = 0, ImprintMs = 0;
	int TilesGraded = 0;       // tiles graded (some come out unchanged and are not re-meshed)
	int TilesChanged = 0;      // tiles whose mesh changed
	int TilesRestored = 0;     // tiles that went back to natural terrain
	int RoadsResampled = 0;    // edges re-sampled (the edit's changed edges only)
};

struct FCPGraphStats
{
	std::size_t Nodes = 0, Edges = 0;
	std::size_t UndoDepth = 0;
	bool bCanUndo = false, bCanRedo = false;
};

/** One road edge as the playtest and tools read it back: its end nodes and the clicked points between them (sim metres). */
struct FCPEdgeSummary
{
	std::uint64_t Id = 0;
	std::string RoadType;
	bool bOneWay = false;
	CPFrame::FD3 A, B;                       // end node positions
	std::vector<CPFrame::FD3> Interior;      // clicked points between the ends
};

/** What one edit did: success, why not, the tiles it changed and the graph afterwards. */
struct FCPEditResult
{
	bool bOk = false;
	std::string Error;
	FCPChangeSet Changes;
	FCPGraphStats Graph;
	double UpdateMs = 0;       // wall time of the command and the cache update (includes GradingMs)
	double GradingMs = 0;      // the graded ground's share of UpdateMs
	double CommandMs = 0;      // the command itself (graph edit)
	double CacheMs = 0;        // cp cache update (road tiles, markings, snapshots)
	double CoverMs = 0;        // the world_cover layer's share of CacheMs (trees, hedges, ground patches: its own system, not the ground)
	std::string LayerMs;       // per cp layer wall time of the cache update ("name ms, ...")
	double ConvertMs = 0;      // converting the change list for the render layers
};

class CITYPAINTERSIM_API FCPSimWorld
{
public:
	// Null on failure (Error filled). A missing region pack is only a warning (see Warning): the world then has no roads.
	static std::unique_ptr<FCPSimWorld> Create(const FCPSimWorldConfig& Config, std::string& Error, std::string& Warning);
	~FCPSimWorld();

	// ---- terrain ----
	const FCPTerrainGrid& TerrainGrid() const { return Grid; }
	double HeightM(double SimX, double SimY) const;
	double SlopeRiseRun(double SimX, double SimY) const;

	// Ray in the sim frame. False when it misses the terrain.
	bool PickGround(CPFrame::FD3 OriginSim, CPFrame::FD3 DirSim, FCPGroundPick& Out) const;

	// Terrain tile covering heightfield cells [CellI0, CellI0+Cells] x [CellJ0, CellJ0+Cells] (clamped to the grid).
	// Vertices are shared between neighbouring tiles at the borders and normals are taken from the full field, so
	// tiles join without lighting seams.
	void BuildTerrainTile(int CellI0, int CellJ0, int Cells, FCPMeshSection& Out) const;

	/** Terrain tiles are (GroundTileCells x GroundTileCells) cells; the renderer asks for tile (I, J) = cells [I*n, (I+1)*n]. */
	int GroundTileCells() const { return GroundCells; }
	/** The ground height the renderer SHOWS at (SimX, SimY): graded around roads (road formation, cut, fill, verge), natural elsewhere. */
	double RenderedGroundHeightM(double SimX, double SimY) const;
	/** The natural terrain MESH height (triangulated heightfield): what is drawn where no road reaches, and what undo must restore. */
	double NaturalMeshHeightM(double SimX, double SimY) const;
	bool IsGroundGraded(double SimX, double SimY) const;
	std::size_t NumGradedGroundTiles() const;
	/** Wall time and tile count of the last edit's re-grading (0 without roads). */
	double LastGradingMs() const;
	int LastGradingTiles() const;
	FCPGradingStats LastGradingStats() const;
	/** Worker mode: delivers the ground tiles the worker finished (meshing and applying until BudgetMs is spent, at least one tile) into Out.Ground.
	 *  True when it delivered any. Call once per frame. A no-op in synchronous mode. */
	bool PollGround(FCPChangeSet& Out, double BudgetMs);
	/** True when every edit's ground tiles have been delivered (nothing queued or running). */
	bool GroundIdle() const;
	/** Waits for the worker and delivers everything into Out.Ground (tests, shutdown). */
	void FlushGround(FCPChangeSet& Out);
	/** The per-thread cost of the edits whose ground finished since the last call (oldest first). */
	std::vector<FCPGroundTimingRecord> TakeGroundTimings();
	/** The slope (rise over run) of the ground the renderer shows at a point: what the HUD reports. */
	double RenderedGroundSlope(double SimX, double SimY) const;

	// ---- roads ----
	/** False when the region pack did not load; RoadsUnavailableReason() says why. */
	bool HasRoads() const;
	const std::string& RoadsUnavailableReason() const { return RoadsReason; }
	/** Road types of the loaded region pack, sorted by id. */
	std::vector<FCPRoadTypeInfo> RoadTypes() const;

	/** Executes a command (one undo step), updates the world cache and reports the changed tiles. */
	FCPEditResult Submit(FCPCommandHandle Command);
	FCPEditResult Undo();
	FCPEditResult Redo();

	FCPGraphStats GraphStats() const;
	/** Every edge of the road graph (control points as committed), for tests and the playtest. */
	std::vector<FCPEdgeSummary> EdgeSummaries() const;
	/** The centreline of one edge as built (clothoid spans and vertical profile) every StepM metres, end to end (sim metres). Empty for an unknown id. */
	std::vector<CPFrame::FD3> EdgeCentreline(std::uint64_t EdgeId, double StepM) const;
	std::uint64_t WorldVersion() const;
	/** Wall time of the first cache build done in Create (all layers on the empty graph). */
	double PrimeMs() const { return PrimeMsValue; }
	/** Every currently exported tile as Added: lets a render layer that starts late catch up. */
	FCPChangeSet SnapshotAll() const;

	/** The road-drawing tool (one per sim world); null without roads. */
	FCPToolSession* ToolSession() const;

private:
	FCPSimWorld();
	FCPEditResult RunCacheUpdate(double ExtraMs);  // THE function a worker takes over in M4

	struct FImpl;
	std::unique_ptr<FImpl> Impl;
	FCPTerrainGrid Grid;
	std::string RoadsReason;
	int GroundCells = 64;
	double PrimeMsValue = 0;
};
