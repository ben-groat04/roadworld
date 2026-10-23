#pragma once

// FCPGradedGround: the ground the game draws where roads are, as render meshes. All of the work (sim_core's grading, the road
// surface imprint, the incremental regrade of only the tiles a changed road reaches, picking heights) is cp::GradedGround
// (cp/graded_ground.h, doctests in tests/test_graded_ground.cpp and test_ground_imprint.cpp). This class only converts its tiles
// to FCPMeshSection (the UE frame, normals from the 1 m heights) and back to the natural terrain mesh for tiles a road left.
//
// Threads. In worker mode an edit costs the game thread only the plan (resample and prepare the changed roads, copy what each tile
// needs: cp::GradedGround::plan_update); the grading and imprint run on one worker thread (execute, which never reads the graph or the
// cache); the game thread meshes and applies the finished tiles in Poll, a few per frame, in edit order. Until a tile is applied the
// old ground (natural or the previous grade) is what the renderer, the picks and the heights show, all consistently.
//
// Only files of the Sim module include this (it includes sim_core). It must not know about Unreal types beyond CPFrame/CPMeshData,
// the world cache or the renderer: its output is FCPGroundTile (plain mesh data).

#include "CPSimCore.h"
#include "CPTileData.h"

#include "cp/graded_ground.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

/** What one edit's regrade cost, split by thread (milliseconds), for the log and the playtest guard. */
struct FCPGroundEditTiming
{
	double PlanMs = 0;           // game thread: resample, prepare, copy what the worker needs (inside the edit)
	double ExecuteMs = 0;        // worker thread (or inline when synchronous): grade and imprint
	double ApplyMs = 0;          // game thread: meshing and putting the tiles in place, summed over every Poll that touched this edit
	double MaxApplySliceMs = 0;  // the longest single Poll for this edit (one frame's share)
	double ReadyMs = 0;          // wall time from the edit to its last tile applied
	int Tiles = 0;               // tiles delivered (graded again, newly graded, back to natural)
	bool bAsync = false;
};

class FCPGradedGround
{
public:
	/** TileCells: heightfield cells per terrain tile side (the render layer's tile grid). */
	FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& Graph, int TileCells);
	~FCPGradedGround();

	/** Worker mode: Update only plans (game thread, cheap) and the grading runs on a worker; the tiles arrive through Poll. Set before the
	 *  first Update. Off = Update grades inline and returns the tiles at once. */
	void SetAsync(bool bOn);
	bool IsAsync() const { return bAsync; }

	/** False when the tile grid cannot be graded at 1 m (cell size not a whole number of metres): the ground stays natural. */
	bool Enabled() const { return Core.enabled(); }

	/** Re-grades after the graph changed (Cache is already updated and Changes is its change list). Synchronous mode: appends the tiles
	 *  whose mesh changed (graded again, newly graded, or back to natural). Worker mode: appends nothing, Poll delivers them. Only tiles
	 *  the changed roads' footprints reach are regraded. */
	void Update(const cp::WorldCache& Cache, const cp::ChangeList& Changes, std::vector<FCPGroundTile>& Changed);
	/** Worker mode: takes finished plans in edit order, meshes and applies tiles until BudgetMs is spent (at least one tile) and appends them
	 *  to Changed. True when it delivered anything. */
	bool Poll(std::vector<FCPGroundTile>& Changed, double BudgetMs);
	/** True when no plan is waiting or running (every tile of every edit has been delivered). */
	bool Idle() const;
	/** Waits for the worker and delivers everything (tests, shutdown). */
	void Flush(std::vector<FCPGroundTile>& Changed);
	/** Timings of the edits that finished since the last call (oldest first). */
	std::vector<FCPGroundEditTiming> TakeFinished();

	/** Every currently graded tile (a render layer that starts after edits exist). */
	void AppendAll(std::vector<FCPGroundTile>& Out) const;

	/** The ground height the renderer shows at (X, Y): the graded mesh where a tile is graded, else the natural mesh (same triangulation). */
	double RenderedHeight(double X, double Y) const { return Core.height(X, Y); }
	/** Rise over run of the surface the renderer shows at (X, Y) (central differences of RenderedHeight), for the HUD. */
	double RenderedSlope(double X, double Y) const { return Core.slope(X, Y); }
	/** The natural terrain MESH height (the triangulated heightfield the renderer draws where no road reaches). */
	double NaturalMeshHeight(double X, double Y) const { return Core.natural_height(X, Y); }
	bool IsGraded(double X, double Y) const { return Core.graded(X, Y); }
	std::size_t NumGradedTiles() const { return Core.num_tiles(); }
	/** Game-thread milliseconds the last Update spent (plan; plus grading and meshing when synchronous) and tiles it rebuilt / graded. */
	double LastUpdateMs() const { return LastMs; }
	int LastRebuiltTiles() const { return LastRebuilt; }
	const cp::GradedGroundUpdate& LastStats() const { return Last; }

	int TileCells() const { return Core.tile_cells(); }

private:
	struct FPending
	{
		std::shared_ptr<cp::GradingPlan> Plan;
		std::atomic<bool> bStarted{false}, bDone{false};
		bool bPublished = false;   // game thread: Core.publish was called (the tiles this plan took are known to the apply order)
		std::size_t NextJob = 0, NextRestore = 0;
		FCPGroundEditTiming Timing;
		std::chrono::steady_clock::time_point Enqueued;
	};
	void MakeMesh(const cp::GroundTile& T, FCPMeshSection& Out) const;
	void WorkerMain();
	/** Applies the plan's remaining tiles until the budget is spent; true when the plan is finished. */
	bool ApplySome(FPending& P, std::vector<FCPGroundTile>& Changed, double BudgetMs);
	void Finish(FPending& P);

	const cp::Heightfield& Hf;
	cp::GradedGround Core;
	double LastMs = 0;
	int LastRebuilt = 0;
	cp::GradedGroundUpdate Last;
	std::vector<FCPGroundEditTiming> Finished;
	bool bAsync = false;
	// worker
	mutable std::mutex Mutex;
	std::condition_variable Cv;
	std::deque<std::shared_ptr<FPending>> Queue;   // oldest first; the owner pops finished ones from the front
	std::thread Worker;
	bool bStop = false;
};
