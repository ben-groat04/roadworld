#include "CPGradedGround.h"

#include "CPFrame.h"
#include "CPTerrainMesher.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

FCPGradedGround::FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& Graph, int TileCells)
	: Hf(Terrain), Core(Terrain, Graph, [TileCells] { cp::GradedGroundParams P; P.tile_cells = TileCells; P.imprint = !FParse::Param(FCommandLine::Get(), TEXT("CPNoImprint")); /* -CPNoImprint: the pure graded ground, the "before" of the imprint pictures */ return P; }())
{
}

void FCPGradedGround::MakeMesh(const cp::GroundTile& T, FCPMeshSection& Out) const
{
	Out = FCPMeshSection();
	const double Res = T.grid.res;
	// Mesh vertex (A, B), A in [0, Nx + 2], is tile vertex (A - 1, B - 1): the tile grid carries a one-vertex halo for the normals.
	auto Hh = [&](int A, int B) { return T.vertex(A - 1, B - 1); };
	const CPFrame::FD3 OriginSim{T.x0, T.y0, Hh(1, 1)};
	const CPFrame::FD3 OriginUe = CPFrame::SimToUE(OriginSim);
	Out.OriginUeCm[0] = OriginUe.X;
	Out.OriginUeCm[1] = OriginUe.Y;
	Out.OriginUeCm[2] = OriginUe.Z;
	const std::size_t NumVerts = static_cast<std::size_t>(T.nx + 1) * (T.ny + 1);
	Out.Position.reserve(NumVerts);
	Out.Normal.reserve(NumVerts);
	Out.TangentX.reserve(NumVerts);
	Out.UV0.reserve(NumVerts);
	for (int B = 1; B <= T.ny + 1; ++B)
	{
		for (int A = 1; A <= T.nx + 1; ++A)
		{
			const double X = T.x0 + (A - 1) * Res, Y = T.y0 + (B - 1) * Res, Z = Hh(A, B);
			const CPFrame::FD3 P = CPFrame::SimToUE({X - OriginSim.X, Y - OriginSim.Y, Z - OriginSim.Z});
			Out.Position.push_back({static_cast<float>(P.X), static_cast<float>(P.Y), static_cast<float>(P.Z)});
			const double Dx = (Hh(A + 1, B) - Hh(A - 1, B)) / (2.0 * Res), Dy = (Hh(A, B + 1) - Hh(A, B - 1)) / (2.0 * Res);
			const double L = std::sqrt(Dx * Dx + Dy * Dy + 1.0);
			const CPFrame::FD3 N{-Dx / L, -Dy / L, 1.0 / L};
			const CPFrame::FD3 Nu = CPFrame::SimDirToUE(N);
			Out.Normal.push_back({static_cast<float>(Nu.X), static_cast<float>(Nu.Y), static_cast<float>(Nu.Z)});
			CPFrame::FD3 Tg{1.0 - N.X * N.X, -N.X * N.Y, -N.X * N.Z};
			const double TL = std::sqrt(Tg.X * Tg.X + Tg.Y * Tg.Y + Tg.Z * Tg.Z);
			Tg = {Tg.X / TL, Tg.Y / TL, Tg.Z / TL};
			const CPFrame::FD3 Tu = CPFrame::SimDirToUE(Tg);
			Out.TangentX.push_back({static_cast<float>(Tu.X), static_cast<float>(Tu.Y), static_cast<float>(Tu.Z)});
			Out.UV0.push_back({static_cast<float>(X), static_cast<float>(Y)});
		}
	}
	Out.Indices.reserve(static_cast<std::size_t>(T.nx) * T.ny * 6);
	const int Stride = T.nx + 1;
	for (int J = 0; J < T.ny; ++J)
	{
		for (int I = 0; I < T.nx; ++I)
		{
			// the terrain mesher's split: A B C / A C D (cp::triangulated_height is the same surface)
			const std::int32_t A = J * Stride + I, B = A + 1, C = A + Stride + 1, D = A + Stride;
			Out.Indices.insert(Out.Indices.end(), {A, B, C, A, C, D});
		}
	}
	Out.bTangentFlipY = true;
}

namespace
{
double MsSince(const std::chrono::steady_clock::time_point& T0)
{
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count();
}
}

FCPGradedGround::~FCPGradedGround()
{
	{
		std::lock_guard<std::mutex> Lock(Mutex);
		bStop = true;
	}
	Cv.notify_all();
	if (Worker.joinable())
	{
		Worker.join();
	}
}

void FCPGradedGround::SetAsync(bool bOn)
{
	if (bOn == bAsync || !Core.enabled())
	{
		return;
	}
	bAsync = bOn;
	if (bOn)
	{
		Worker = std::thread([this] { WorkerMain(); });
	}
}

void FCPGradedGround::WorkerMain()
{
	for (;;)
	{
		std::shared_ptr<FPending> Job;
		{
			std::unique_lock<std::mutex> Lock(Mutex);
			Cv.wait(Lock, [this, &Job]
			{
				if (bStop) { return true; }
				for (const auto& P : Queue)
				{
					if (!P->bStarted.load()) { Job = P; return true; }
				}
				return false;
			});
			if (bStop)
			{
				return;
			}
			Job->bStarted.store(true);
		}
		const auto T0 = std::chrono::steady_clock::now();
		Core.execute(*Job->Plan);
		Job->Timing.ExecuteMs = MsSince(T0);
		Job->bDone.store(true);
	}
}

void FCPGradedGround::Update(const cp::WorldCache& Cache, const cp::ChangeList& Changes, std::vector<FCPGroundTile>& Changed)
{
	LastMs = 0;
	LastRebuilt = 0;
	if (!Core.enabled())
	{
		Last = cp::GradedGroundUpdate();
		return;
	}
	const auto T0 = std::chrono::steady_clock::now();
	if (!bAsync)
	{
		Last = Core.update(Cache, Changes);
		FCPGroundEditTiming Timing;
		Timing.PlanMs = Last.ms_sample + Last.ms_prepare;
		Timing.ExecuteMs = Last.ms_grade + Last.ms_imprint;
		const std::size_t Before = Changed.size();
		// (the synchronous path delivers what core.update already applied)
		const int Cells = Core.tile_cells();
		for (const cp::TileKey& K : Last.rebuilt)
		{
			const cp::GroundTile* T = Core.tile(K);
			if (!T) { continue; }
			FCPGroundTile Out;
			Out.I = static_cast<int>(K.i);
			Out.J = static_cast<int>(K.j);
			Out.bGraded = true;
			MakeMesh(*T, Out.Mesh);
			Changed.push_back(std::move(Out));
		}
		for (const cp::TileKey& K : Last.restored)
		{
			FCPGroundTile Out;
			Out.I = static_cast<int>(K.i);
			Out.J = static_cast<int>(K.j);
			Out.bGraded = false;
			CPTerrain::BuildTile(Hf, Out.I * Cells, Out.J * Cells, Cells, Out.Mesh);
			Changed.push_back(std::move(Out));
		}
		LastRebuilt = static_cast<int>(Changed.size() - Before);
		LastMs = MsSince(T0);
		Timing.ApplyMs = LastMs - Last.ms_total;
		Timing.MaxApplySliceMs = LastMs;
		Timing.ReadyMs = LastMs;
		Timing.Tiles = LastRebuilt;
		Finished.push_back(Timing);
		return;
	}
	auto P = std::make_shared<FPending>();
	P->Plan = Core.plan_update(Cache, Changes);
	P->Enqueued = T0;
	P->Timing.bAsync = true;
	P->Timing.PlanMs = MsSince(T0);
	LastMs = P->Timing.PlanMs;
	Last = P->Plan->stat;
	{
		std::lock_guard<std::mutex> Lock(Mutex);
		Queue.push_back(P);
	}
	Cv.notify_all();
}

bool FCPGradedGround::ApplySome(FPending& P, std::vector<FCPGroundTile>& Changed, double BudgetMs)
{
	const auto T0 = std::chrono::steady_clock::now();
	const int Cells = Core.tile_cells();
	cp::GradingPlan& Plan = *P.Plan;
	bool bAny = false;
	// Restores first: a tile a later job of this plan grades again was already left out by the sequence check.
	while (P.NextJob < Plan.jobs.size() || P.NextRestore < Plan.restores.size())
	{
		if (bAny && MsSince(T0) >= BudgetMs)
		{
			break;
		}
		cp::GradedGroundUpdate Out;
		if (P.NextJob < Plan.jobs.size())
		{
			if (Core.apply_job(Plan, P.NextJob++, Out))
			{
				const cp::TileKey K = Out.rebuilt.back();
				FCPGroundTile Tile;
				Tile.I = static_cast<int>(K.i);
				Tile.J = static_cast<int>(K.j);
				Tile.bGraded = true;
				MakeMesh(*Core.tile(K), Tile.Mesh);
				Changed.push_back(std::move(Tile));
				++P.Timing.Tiles;
				bAny = true;
			}
		}
		else if (Core.apply_restore(Plan, P.NextRestore++, Out))
		{
			const cp::TileKey K = Out.restored.back();
			FCPGroundTile Tile;
			Tile.I = static_cast<int>(K.i);
			Tile.J = static_cast<int>(K.j);
			Tile.bGraded = false;
			CPTerrain::BuildTile(Hf, Tile.I * Cells, Tile.J * Cells, Cells, Tile.Mesh);
			Changed.push_back(std::move(Tile));
			++P.Timing.Tiles;
			bAny = true;
		}
	}
	const double Slice = MsSince(T0);
	P.Timing.ApplyMs += Slice;
	P.Timing.MaxApplySliceMs = (std::max)(P.Timing.MaxApplySliceMs, Slice);
	return P.NextJob >= Plan.jobs.size() && P.NextRestore >= Plan.restores.size();
}

void FCPGradedGround::Finish(FPending& P)
{
	P.Timing.ReadyMs = MsSince(P.Enqueued);
	Last = P.Plan->stat;
	Last.tiles_graded = static_cast<int>(P.Plan->jobs.size());
	LastRebuilt = P.Timing.Tiles;
	Finished.push_back(P.Timing);
}

bool FCPGradedGround::Poll(std::vector<FCPGroundTile>& Changed, double BudgetMs)
{
	if (!bAsync)
	{
		return false;
	}
	const auto T0 = std::chrono::steady_clock::now();
	const std::size_t Before = Changed.size();
	{
		// Tell the ground which tiles every finished plan took before any tile is applied: an earlier plan's tile that a later finished plan
		// grades again is then left out (the later plan's result is what shows).
		std::lock_guard<std::mutex> Lock(Mutex);
		for (const auto& P : Queue)
		{
			if (P->bDone.load() && !P->bPublished)
			{
				Core.publish(*P->Plan);
				P->bPublished = true;
			}
		}
	}
	for (;;)
	{
		std::shared_ptr<FPending> P;
		{
			std::lock_guard<std::mutex> Lock(Mutex);
			if (!Queue.empty() && Queue.front()->bDone.load())
			{
				P = Queue.front();
			}
		}
		if (!P)
		{
			break;
		}
		const double Left = BudgetMs - MsSince(T0);
		const bool bDone = ApplySome(*P, Changed, (std::max)(Left, 0.0));
		if (!bDone)
		{
			break;   // budget spent: the rest of this edit comes next Poll
		}
		Finish(*P);
		{
			std::lock_guard<std::mutex> Lock(Mutex);
			Queue.pop_front();
		}
		if (MsSince(T0) >= BudgetMs)
		{
			break;
		}
	}
	return Changed.size() > Before;
}

bool FCPGradedGround::Idle() const
{
	std::lock_guard<std::mutex> Lock(Mutex);
	return Queue.empty();
}

void FCPGradedGround::Flush(std::vector<FCPGroundTile>& Changed)
{
	while (!Idle())
	{
		if (!Poll(Changed, 1e9))
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}
}

std::vector<FCPGroundEditTiming> FCPGradedGround::TakeFinished()
{
	std::vector<FCPGroundEditTiming> Out;
	Out.swap(Finished);
	return Out;
}

void FCPGradedGround::AppendAll(std::vector<FCPGroundTile>& Out) const
{
	for (const auto& [Key, T] : Core.tiles())
	{
		FCPGroundTile G;
		G.I = static_cast<int>(Key.i);
		G.J = static_cast<int>(Key.j);
		G.bGraded = true;
		MakeMesh(T, G.Mesh);
		Out.push_back(std::move(G));
	}
}
