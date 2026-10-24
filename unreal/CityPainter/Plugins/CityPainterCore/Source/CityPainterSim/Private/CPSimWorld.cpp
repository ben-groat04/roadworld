// FCPSimWorld facade implementation. Includes sim_core; keep the includes of cp/ headers inside Private/.
#include "CPSimWorld.h"

#include "CPCommandImpl.h"
#include "CPSimCore.h"
#include "CPGroundColour.h"
#include "CPTerrainMesher.h"
#include "CPTileConvert.h"
#include "CPEditSessionImpl.h"
#include "CPToolSessionImpl.h"

#include <chrono>
#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
double NowMs()
{
	using Clock = std::chrono::steady_clock;
	return std::chrono::duration<double, std::milli>(Clock::now().time_since_epoch()).count();
}

// The browser prototype's terrain (prototypes/road-draw/src/terrain.js genTerrain), same constants, same integer hash (32-bit wrap, as Math.imul and |0),
// so a point of the prototype has the same ground height here: 513 x 513 samples at 4 m over 2048 m, centred on the sim origin (prototype x = sim x + 1024).
double ProtoHash(int X, int Y)
{
	const std::uint64_t V = static_cast<std::uint64_t>(static_cast<std::int64_t>(X) * 374761393LL + static_cast<std::int64_t>(Y) * 668265263LL + 1337LL * 2246822519LL);
	std::uint32_t H = static_cast<std::uint32_t>(V & 0xffffffffULL);
	H = (H ^ (H >> 13)) * 1274126177u;
	H = H ^ (H >> 16);
	return static_cast<double>(H) / 4294967295.0;
}
double ProtoSmooth(double T) { return T * T * (3 - 2 * T); }
double ProtoValueNoise(double X, double Y)
{
	const double Xi = std::floor(X), Yi = std::floor(Y), Xf = ProtoSmooth(X - Xi), Yf = ProtoSmooth(Y - Yi);
	const int Ix = static_cast<int>(Xi), Iy = static_cast<int>(Yi);
	const double A = ProtoHash(Ix, Iy), B = ProtoHash(Ix + 1, Iy), C = ProtoHash(Ix, Iy + 1), D = ProtoHash(Ix + 1, Iy + 1);
	return A + (B - A) * Xf + (C - A) * Yf + (A - B - C + D) * Xf * Yf;
}
double ProtoFbm(double X, double Y)
{
	double S = 0, A = 0.5, F = 1;
	for (int O = 0; O < 5; ++O)
	{
		S += A * ProtoValueNoise(X * F, Y * F);
		A *= 0.42;
		F *= 2.03;
	}
	return S / 0.84;
}
// Gradient magnitude (rise/run), central difference over 3 m as cp::TestWorld::slope, read from the heightfield so it holds for any terrain.
double GroundSlope(const cp::Heightfield& Hf, double X, double Y)
{
	constexpr double D = 1.5;
	const double Gx = (Hf.height(X + D, Y) - Hf.height(X - D, Y)) / (2 * D);
	const double Gy = (Hf.height(X, Y + D) - Hf.height(X, Y - D)) / (2 * D);
	return std::sqrt(Gx * Gx + Gy * Gy);
}
std::shared_ptr<const cp::Heightfield> MakeProtoTerrain()
{
	constexpr int N = 513;
	constexpr double World = 2048.0, Cell = World / (N - 1);
	auto Hf = std::make_shared<cp::Heightfield>(cp::Vec2{-World / 2, -World / 2}, Cell, N, N, 0.0f);
	for (int J = 0; J < N; ++J)
	{
		for (int I = 0; I < N; ++I)
		{
			const double X = I * Cell, Y = J * Cell;
			double H = 10 + 150 * std::pow(ProtoFbm(X / 900, Y / 900), 1.7);
			const double Vx = X - (Y * 0.85 + 180 * std::sin(Y / 260));
			H -= 45 * std::exp(-(Vx - 300) * (Vx - 300) / (2 * 140 * 140));
			H += 35 / (1 + std::exp(-((Y - X * 0.4) - 1250) / 25));
			Hf->set(I, J, static_cast<float>(std::max(2.0, H)));
		}
	}
	return Hf;
}
}  // namespace

// Declaration order = construction order; destruction runs in reverse, so the session (which points into the graph and
// the terrain) goes first and the cache before the graph it reads.
struct FCPSimWorld::FImpl
{
	cp::TestWorldBundle Bundle;
	std::shared_ptr<const cp::RegionPack> Region;
	std::shared_ptr<const cp::MarkingRules> Rules;
	cp::RoadGraph Graph;
	std::unique_ptr<cp::CommandStack<cp::RoadGraph>> Stack;
	std::unique_ptr<cp::WorldCache> Cache;
	std::unique_ptr<FCPToolSession> Session;
	std::unique_ptr<FCPEditSession> Edit;
	std::shared_ptr<const cp::RegionPack> TunedRegion;   // the graph's region while a tuning is applied (Region stays the base pack)
	// Displayed ground (bGradeGround): the prepared roads and their boxes, redone after every graph change.
	bool bGradeGround = false;
	cp::GradingParams GradeParams;
	std::vector<cp::GradingRoad> Prepared;
	std::vector<cp::Box2> GradeBoxes;
	std::vector<cp::StructureWallRun> WallRuns;                   // retaining walls of the graded roads (cut and fill walls)
	std::set<std::pair<std::int64_t, std::int64_t>> StructureKeys; // tiles the structure layer currently shows
};

// The structures of the whole graph: every bridge and tunnel, and the retaining walls of the graded ground.
cp::StructureMeshes BuildStructureMeshes(const cp::RoadGraph& Graph, const cp::Heightfield& Terrain, const std::vector<cp::StructureWallRun>* Walls)
{
	const cp::RegionPack& Region = *Graph.region();
	const cp::HeightfieldGround Ground(Terrain, Region.road_tool.water_level);
	return cp::build_structures(Graph, Region, Ground, cp::structure_params_for(Region), Walls);
}

FCPSimWorld::FCPSimWorld() : Impl(std::make_unique<FImpl>()) {}
FCPSimWorld::~FCPSimWorld() = default;

std::unique_ptr<FCPSimWorld> FCPSimWorld::Create(const FCPSimWorldConfig& Config, std::string& Error, std::string& Warning)
{
	if (Config.SizeM <= 0 || Config.CellM <= 0 || Config.SizeM / Config.CellM < 2)
	{
		Error = "world size and cell size must be positive and give at least two cells";
		return nullptr;
	}
	std::unique_ptr<FCPSimWorld> W(new FCPSimWorld());
	FImpl& I = *W->Impl;

	// Region data first: the vegetation rules (cover source of the test world) come from it.
	std::shared_ptr<const cp::VegetationRules> VegRules;
	if (Config.DataDir.empty())
	{
		W->RoadsReason = "no data directory given";
	}
	else
	{
		auto Region = cp::load_region_pack_by_id(Config.DataDir, Config.RegionId);
		if (!Region)
		{
			W->RoadsReason = "region pack '" + Config.RegionId + "' not loaded from " + Config.DataDir + ": " + Region.error;
			Warning = W->RoadsReason;
		}
		else
		{
			I.Region = std::make_shared<const cp::RegionPack>(*Region);
			auto Rules = cp::load_marking_rules_by_id(Config.DataDir, Config.RegionId);
			if (Rules)
			{
				I.Rules = std::make_shared<const cp::MarkingRules>(*Rules);
			}
			else
			{
				Warning += "marking rules not loaded (roads get no markings): " + Rules.error + "\n";
			}
			if (Config.bVegetationLayers)
			{
				auto Veg = cp::load_vegetation_rules_by_id(Config.DataDir, Config.RegionId, I.Region.get());
				if (Veg)
				{
					VegRules = std::make_shared<const cp::VegetationRules>(*Veg);
				}
				else
				{
					Warning += "vegetation rules not loaded (no vegetation layers): " + Veg.error + "\n";
				}
			}
		}
	}

	I.bGradeGround = Config.bGradeGround;
	cp::TestWorldParams P;
	P.seed = Config.Seed;
	P.size_m = Config.SizeM;
	P.cell_m = Config.CellM;
	I.Bundle = cp::make_test_world(P, VegRules);
	if (Config.bPrototypeTerrain)
	{
		I.Bundle.terrain = MakeProtoTerrain();
		const std::shared_ptr<const cp::Heightfield> Proto = I.Bundle.terrain;
		I.Bundle.ground_height = [Proto](double X, double Y) { return Proto->height(X, Y); };
	}
	const cp::Heightfield& Hf = *I.Bundle.terrain;
	if (Hf.empty())
	{
		Error = "test world produced an empty heightfield";
		return nullptr;
	}
	W->Grid.MinX = Hf.origin().x;
	W->Grid.MinY = Hf.origin().y;
	W->Grid.CellM = Hf.cell();
	W->Grid.Nx = Hf.nx();
	W->Grid.Ny = Hf.ny();
	W->Grid.MaxX = W->Grid.MinX + (Hf.nx() - 1) * Hf.cell();
	W->Grid.MaxY = W->Grid.MinY + (Hf.ny() - 1) * Hf.cell();

	if (!I.Region)
	{
		return W;
	}

	// The road graph, its command stack and the world cache with its layers.
	I.Graph.set_region(I.Region);
	I.Stack = std::make_unique<cp::CommandStack<cp::RoadGraph>>(I.Graph);
	cp::WorldCacheParams WP;
	WP.mesh.chord_tolerance = 0.02;  // as the legacy road build (near LOD)
	WP.markings = cp::MarkingParams::for_mesh_tolerance(WP.mesh.chord_tolerance);
	WP.marking_lift_m = 0.003;       // 3 mm, as the legacy build
	I.Cache = std::make_unique<cp::WorldCache>(I.Graph, I.Region, I.Rules, WP);
	if (VegRules)
	{
		cp::VegetationParams VP;
		cp::apply_to_vegetation_params(I.Bundle, Config.Seed, VP);
		std::string LayerError;
		if (!cp::add_vegetation_layers(*I.Cache, VegRules, VP, &LayerError))
		{
			Warning += "vegetation layers not registered: " + LayerError + "\n";
		}
	}
	// Build every layer once on the empty graph now (not at the first click); the result is empty or not rendered.
	const double T0 = NowMs();
	I.Cache->update();
	W->PrimeMsValue = NowMs() - T0;

	auto SessionImpl = std::make_unique<FCPToolSession::FImpl>(I.Graph, *I.Bundle.terrain);
	SessionImpl->Region = I.Region.get();
	SessionImpl->Tuning = cp::default_tuning(I.Region.get());   // the panel's start values come from the region pack
	cp::apply_tuning(SessionImpl->Tuning, SessionImpl->Session.params());
	I.Session = std::make_unique<FCPToolSession>(std::move(SessionImpl));
	auto EditImpl = std::make_unique<FCPEditSession::FImpl>(I.Graph, *I.Bundle.terrain);
	EditImpl->Region = I.Region.get();
	EditImpl->Draw = I.Session.get();
	EditImpl->Session.params().water_level = I.Region ? I.Region->road_tool.water_level : 14.0;
	I.Edit = std::make_unique<FCPEditSession>(std::move(EditImpl));
	return W;
}

double FCPSimWorld::HeightM(double SimX, double SimY) const { return Impl->Bundle.terrain->height(SimX, SimY); }

double FCPSimWorld::SlopeRiseRun(double SimX, double SimY) const { return GroundSlope(*Impl->Bundle.terrain, SimX, SimY); }

bool FCPSimWorld::PickGround(CPFrame::FD3 OriginSim, CPFrame::FD3 DirSim, FCPGroundPick& Out) const
{
	cp::Ray Ray{{OriginSim.X, OriginSim.Y, OriginSim.Z}, {DirSim.X, DirSim.Y, DirSim.Z}};
	const auto Hit = cp::pick_ground(*Impl->Bundle.terrain, Ray);
	if (!Hit)
	{
		return false;
	}
	Out.PointSim = {Hit->point.x, Hit->point.y, Hit->point.z};
	Out.Distance = Hit->distance;
	Out.HeightM = Hit->point.z;
	Out.SlopeRiseRun = GroundSlope(*Impl->Bundle.terrain, Hit->point.x, Hit->point.y);
	return true;
}

void FCPSimWorld::BuildTerrainTile(int CellI0, int CellJ0, int Cells, FCPMeshSection& Out) const
{
	const cp::Heightfield& Nat = *Impl->Bundle.terrain;
	CPTerrain::FGroundStyle StyleValue;
	const CPTerrain::FGroundStyle* Style = nullptr;
	if (const cp::RegionPack* Rp = Impl->Graph.region())
	{
		StyleValue.Look = &Rp->ground_look;
		StyleValue.Base = &Nat;
		StyleValue.WaterLevel = Rp->road_tool.water_level;
		Style = &StyleValue;
	}
	if (Impl->bGradeGround && !Impl->Prepared.empty())
	{
		const int I0 = std::clamp(CellI0, 0, Nat.nx() - 1), J0 = std::clamp(CellJ0, 0, Nat.ny() - 1);
		const int I1 = std::min(I0 + Cells, Nat.nx() - 1), J1 = std::min(J0 + Cells, Nat.ny() - 1);
		const double X0 = Nat.origin().x + I0 * Nat.cell(), Y0 = Nat.origin().y + J0 * Nat.cell();
		const double X1 = Nat.origin().x + I1 * Nat.cell(), Y1 = Nat.origin().y + J1 * Nat.cell();
		bool bHit = false;
		for (const cp::Box2& B : Impl->GradeBoxes)
		{
			bHit = bHit || (B.x1 >= X0 && B.x0 <= X1 && B.y1 >= Y0 && B.y0 <= Y1);
		}
		if (bHit && I1 > I0 && J1 > J0)
		{
			// Fine display mesh (1 m texels) with a one-texel halo so the normals join the neighbours; the sim grades it tile-independently.
			constexpr double Res = 1.0;
			const int Nx = static_cast<int>(std::lround((X1 - X0) / Res)), Ny = static_cast<int>(std::lround((Y1 - Y0) / Res));
			cp::TileSpec Ts;
			Ts.x0 = X0 - Res;
			Ts.y0 = Y0 - Res;
			Ts.nx = Nx + 3;
			Ts.ny = Ny + 3;
			Ts.res = Res;
			const cp::Heightfield* NatPtr = &Nat;
			const cp::GroundFn Gf = [NatPtr](double X, double Y) { return NatPtr->height(X, Y); };
			cp::Heightfield F(cp::Vec2{Ts.x0, Ts.y0}, Res, Ts.nx, Ts.ny, 0.0f);
			std::vector<float> Graded(static_cast<std::size_t>(Ts.nx) * Ts.ny);
			cp::GradeWorkspace Ws;
			cp::grade_tile_smooth_into(Impl->Prepared, Impl->GradeParams, Ts, Gf, Graded.data(), nullptr, Ws);
			for (int J = 0; J < Ts.ny; ++J)
			{
				for (int I = 0; I < Ts.nx; ++I)
				{
					F.set(I, J, Graded[static_cast<std::size_t>(J) * Ts.nx + I]);
				}
			}
			CPTerrain::BuildTile(F, 1, 1, std::max(Nx, Ny), Out, Style);
			return;
		}
	}
	CPTerrain::BuildTile(Nat, CellI0, CellJ0, Cells, Out, Style);
}

bool FCPSimWorld::HasRoads() const
{
	return Impl->Cache != nullptr;
}

std::vector<FCPRoadTypeInfo> FCPSimWorld::RoadTypes() const
{
	std::vector<FCPRoadTypeInfo> Out;
	if (Impl->Region)
	{
		for (const auto& [Id, Type] : Impl->Region->road_types)  // std::map: sorted by id
		{
			Out.push_back({Id, Type.name, Type.dual, Type.two_way, Type.roundabout_ring});
		}
	}
	return Out;
}

FCPGraphStats FCPSimWorld::GraphStats() const
{
	FCPGraphStats S;
	S.Nodes = Impl->Graph.nodes().size();
	S.Edges = Impl->Graph.edges().size();
	if (Impl->Stack)
	{
		S.UndoDepth = Impl->Stack->undo_depth();
		S.bCanUndo = Impl->Stack->can_undo();
		S.bCanRedo = Impl->Stack->can_redo();
	}
	return S;
}

std::uint64_t FCPSimWorld::WorldVersion() const
{
	return Impl->Cache ? Impl->Cache->world_version() : 0;
}

FCPChangeSet FCPSimWorld::SnapshotAll() const
{
	FCPChangeSet Set = Impl->Cache ? CPTile::SnapshotAll(*Impl->Cache) : FCPChangeSet();
	if (Impl->Cache && Impl->Graph.region())
	{
		std::set<std::pair<std::int64_t, std::int64_t>> NoneKnown;
		CPTile::ConvertStructures(BuildStructureMeshes(Impl->Graph, *Impl->Bundle.terrain, Impl->bGradeGround && !Impl->WallRuns.empty() ? &Impl->WallRuns : nullptr), Set.WorldVersion, Set, NoneKnown);
	}
	return Set;
}

FCPToolSession* FCPSimWorld::ToolSession() const
{
	return Impl->Session.get();
}

FCPEditSession* FCPSimWorld::EditSession() const
{
	return Impl->Edit.get();
}

std::vector<FCPTuningField> FCPSimWorld::TuningFields() const
{
	return Impl->Session ? Impl->Session->TuningFields() : std::vector<FCPTuningField>();
}

bool FCPSimWorld::SetTuningValue(int Index, double Value, bool& bRegrade)
{
	bRegrade = false;
	if (!Impl->Session)
	{
		return false;
	}
	const auto& Fields = cp::tuning_fields();
	if (Index < 0 || Index >= static_cast<int>(Fields.size()) || !Impl->Session->SetTuningValue(Index, Value))
	{
		return false;
	}
	bRegrade = Fields[Index].scope == cp::TuningScope::Region || Fields[Index].regrades;
	return true;
}

FCPEditResult FCPSimWorld::ApplyRegionTuning()
{
	FCPEditResult R;
	if (!HasRoads())
	{
		R.Error = "roads unavailable: " + RoadsReason;
		return R;
	}
	const double T0 = NowMs();
	// The K multiplier is applied to the BASE pack's values, so 1.0 restores them (cp::tuned_region).
	Impl->TunedRegion = cp::tuned_region(*Impl->Region, Impl->Session->Impl->Tuning);
	Impl->Graph.set_region(Impl->TunedRegion);
	return RunCacheUpdate(NowMs() - T0);
}

void FCPSimWorld::GroundColourAt(double SimX, double SimY, std::uint8_t& R, std::uint8_t& G, std::uint8_t& B) const
{
	R = G = B = 255;
	const cp::RegionPack* Rp = Impl->Graph.region();
	const cp::Heightfield* Nat = Impl->Bundle.terrain.get();
	if (!Rp || !Nat)
	{
		return;
	}
	constexpr double E = 2.0;
	const double Gx = (Nat->height(SimX + E, SimY) - Nat->height(SimX - E, SimY)) / (2 * E), Gy = (Nat->height(SimX, SimY + E) - Nat->height(SimX, SimY - E)) / (2 * E);
	const double H = Nat->height(SimX, SimY);
	const CPGroundColour::FRgb C = CPGroundColour::At(Rp->ground_look, SimX, SimY, H, std::sqrt(Gx * Gx + Gy * Gy), 0.0, Rp->road_tool.water_level);
	const auto Byte = [](float V) { return static_cast<std::uint8_t>(std::clamp(V, 0.f, 1.f) * 255.f + 0.5f); };
	R = Byte(C.R);
	G = Byte(C.G);
	B = Byte(C.B);
}

double FCPSimWorld::WaterLevelM() const
{
	const cp::RegionPack* Rp = Impl->Graph.region();
	return Rp ? Rp->road_tool.water_level : 14.0;
}

void FCPSimWorld::WaterColours(std::uint32_t& Shallow, std::uint32_t& Deep) const
{
	const cp::GroundLookRules Defaults;
	const cp::RegionPack* Rp = Impl->Graph.region();
	Shallow = Rp ? Rp->ground_look.water_shallow : Defaults.water_shallow;
	Deep = Rp ? Rp->ground_look.water_deep : Defaults.water_deep;
}

double FCPSimWorld::RoadWidthM(const std::string& TypeId, bool bOneWay) const
{
	if (!Impl->Graph.region() || !Impl->Graph.region()->road_type(TypeId))
	{
		return 0.0;
	}
	return cp::road_widths(Impl->Graph, TypeId, bOneWay).total;
}

std::vector<FCPHeatStrip> FCPSimWorld::HeatStrips(ECPColourMode Mode) const
{
	std::vector<FCPHeatStrip> Out;
	if (!Impl->Cache || Mode == ECPColourMode::Plain || !Impl->Graph.region())
	{
		return Out;
	}
	const cp::ColourMode M = Mode == ECPColourMode::Curvature ? cp::ColourMode::Curvature : cp::ColourMode::Gradient;
	const cp::HeatMapRules& Rules = Impl->Graph.region()->road_tool.heat;
	for (const auto& [Id, E] : Impl->Graph.edges())
	{
		const std::vector<cp::HeatVertex> V = cp::heat_vertices(Impl->Graph, E, M);
		if (V.size() < 2)
		{
			continue;
		}
		FCPHeatStrip& S = Out.emplace_back();
		S.WidthM = cp::road_widths(Impl->Graph, E.road_type, E.one_way).total;
		for (const cp::HeatVertex& H : V)
		{
			S.Centreline.push_back({H.pos.x, H.pos.y, H.pos.z});
			const std::array<float, 3> C = cp::heat_rgb(H.cls, Rules);
			S.Rgb.push_back(C);
		}
	}
	return Out;
}

bool FCPSimWorld::PickRoadSurface(CPFrame::FD3 OriginSim, CPFrame::FD3 DirSim, double MaxDistanceM, CPFrame::FD3& Out) const
{
	if (!Impl->Cache)
	{
		return false;
	}
	const double DLen = std::sqrt(DirSim.X * DirSim.X + DirSim.Y * DirSim.Y + DirSim.Z * DirSim.Z);
	if (DLen <= 0.0)
	{
		return false;
	}
	const cp::Vec3 O{OriginSim.X, OriginSim.Y, OriginSim.Z}, D{DirSim.X / DLen, DirSim.Y / DLen, DirSim.Z / DLen};
	double Best = MaxDistanceM;
	bool bHit = false;
	// Moller-Trumbore on the two triangles of every quad of a road that stands well above the ground (the deck of a bridge).
	auto Tri = [&](const cp::Vec3& A, const cp::Vec3& B, const cp::Vec3& C)
	{
		const cp::Vec3 E1{B.x - A.x, B.y - A.y, B.z - A.z}, E2{C.x - A.x, C.y - A.y, C.z - A.z};
		const cp::Vec3 P{D.y * E2.z - D.z * E2.y, D.z * E2.x - D.x * E2.z, D.x * E2.y - D.y * E2.x};
		const double Det = E1.x * P.x + E1.y * P.y + E1.z * P.z;
		if (std::abs(Det) < 1e-12)
		{
			return;
		}
		const double Inv = 1.0 / Det;
		const cp::Vec3 T{O.x - A.x, O.y - A.y, O.z - A.z};
		const double U = (T.x * P.x + T.y * P.y + T.z * P.z) * Inv;
		if (U < 0.0 || U > 1.0)
		{
			return;
		}
		const cp::Vec3 Q{T.y * E1.z - T.z * E1.y, T.z * E1.x - T.x * E1.z, T.x * E1.y - T.y * E1.x};
		const double V = (D.x * Q.x + D.y * Q.y + D.z * Q.z) * Inv;
		if (V < 0.0 || U + V > 1.0)
		{
			return;
		}
		const double Dist = (E2.x * Q.x + E2.y * Q.y + E2.z * Q.z) * Inv;
		if (Dist > 0.0 && Dist < Best)
		{
			Best = Dist;
			bHit = true;
		}
	};
	for (const auto& [Id, E] : Impl->Graph.edges())
	{
		const std::vector<cp::EdgeSample> S = cp::sample_centreline(E);
		const double Half = cp::road_widths(Impl->Graph, E.road_type, E.one_way).total * 0.5;
		bool bElevated = false;
		for (const cp::EdgeSample& P : S)
		{
			if (P.pos.z - Impl->Bundle.terrain->height(P.pos.x, P.pos.y) > 1.0)
			{
				bElevated = true;
				break;
			}
		}
		if (!bElevated || Half <= 0.0)
		{
			continue;
		}
		for (std::size_t I = 0; I + 1 < S.size(); ++I)
		{
			auto Side = [&Half](const cp::EdgeSample& P, double K) { return cp::Vec3{P.pos.x - std::sin(P.heading) * Half * K, P.pos.y + std::cos(P.heading) * Half * K, P.pos.z}; };
			const cp::Vec3 L0 = Side(S[I], 1), R0 = Side(S[I], -1), L1 = Side(S[I + 1], 1), R1 = Side(S[I + 1], -1);
			Tri(L0, R0, L1);
			Tri(R0, R1, L1);
		}
	}
	if (!bHit)
	{
		return false;
	}
	Out = {O.x + D.x * Best, O.y + D.y * Best, O.z + D.z * Best};
	return true;
}

FCPEditResult FCPSimWorld::Submit(FCPCommandHandle Command)
{
	FCPEditResult Failed;
	if (!HasRoads())
	{
		Failed.Error = "roads unavailable: " + RoadsReason;
		return Failed;
	}
	if (!Command || !Command->Command)
	{
		Failed.Error = "no command";
		Failed.Graph = GraphStats();
		return Failed;
	}
	const double T0 = NowMs();
	const std::string Name = Command->Name;
	if (!Impl->Stack->execute(std::move(Command->Command)))
	{
		Failed.Error = "command '" + Name + "' was refused by the road graph";
		Failed.Graph = GraphStats();
		return Failed;
	}
	return RunCacheUpdate(NowMs() - T0);
}

FCPEditResult FCPSimWorld::Undo()
{
	FCPEditResult Failed;
	if (!HasRoads())
	{
		Failed.Error = "roads unavailable: " + RoadsReason;
		return Failed;
	}
	const double T0 = NowMs();
	if (!Impl->Stack->undo())
	{
		Failed.Error = "nothing to undo";
		Failed.Graph = GraphStats();
		return Failed;
	}
	return RunCacheUpdate(NowMs() - T0);
}

FCPEditResult FCPSimWorld::Redo()
{
	FCPEditResult Failed;
	if (!HasRoads())
	{
		Failed.Error = "roads unavailable: " + RoadsReason;
		return Failed;
	}
	const double T0 = NowMs();
	if (!Impl->Stack->redo())
	{
		Failed.Error = "nothing to redo";
		Failed.Graph = GraphStats();
		return Failed;
	}
	return RunCacheUpdate(NowMs() - T0);
}

FCPEditResult FCPSimWorld::RunCacheUpdate(double ExtraMs)
{
	// The graph changed: consume its dirty sets, rebuild what depends on them and publish immutable snapshots.
	const double T0 = NowMs();
	const cp::ChangeList Changes = Impl->Cache->update();
	FCPEditResult R;
	R.bOk = true;
	R.Changes = CPTile::ConvertChanges(*Impl->Cache, Changes);
	if (Impl->bGradeGround && Impl->Graph.region())
	{
		// The displayed ground follows the roads: the old and the new boxes are dirty.
		for (const cp::Box2& B : Impl->GradeBoxes)
		{
			R.Changes.GroundBoxes.push_back({B.x0, B.y0, B.x1, B.y1});
		}
		Impl->GradeParams = cp::GradingParams::from_rules(Impl->Graph.region()->grading);
		std::vector<cp::SampledRoad> Roads = cp::sample_graph_for_grading(Impl->Graph, Impl->GradeParams);
		const cp::Heightfield* NatPtr = Impl->Bundle.terrain.get();
		const cp::GroundFn Gf = [NatPtr](double X, double Y) { return NatPtr->height(X, Y); };
		Impl->Prepared = cp::prepare_grading_roads(Roads, Gf, Impl->GradeParams);
		Impl->GradeBoxes.clear();
		Impl->WallRuns.clear();
		for (const cp::SampledRoad& Road : Roads)
		{
			for (const cp::WallRun& Wr : cp::wall_runs(Road, Gf, Impl->GradeParams))
			{
				cp::StructureWallRun Out;
				Out.side = Wr.side;
				Out.tier = Wr.tier;
				Out.cut = Wr.cut;
				Out.lo = Wr.lo;
				Out.hi = Wr.hi;
				for (const cp::WallPoint& P : Wr.pts)
				{
					Out.pts.push_back({P.x, P.y, P.zTop, P.zBot, P.top, P.h});
				}
				Impl->WallRuns.push_back(std::move(Out));
			}
		}
		for (const cp::SampledRoad& Road : Roads)
		{
			if (Road.samples.size() >= 2)
			{
				const cp::Box2 B = cp::road_box(Road, Impl->GradeParams);
				Impl->GradeBoxes.push_back(B);
				R.Changes.GroundBoxes.push_back({B.x0, B.y0, B.x1, B.y1});
			}
		}
	}
	if (Impl->Graph.region())
	{
		CPTile::ConvertStructures(BuildStructureMeshes(Impl->Graph, *Impl->Bundle.terrain, Impl->bGradeGround && !Impl->WallRuns.empty() ? &Impl->WallRuns : nullptr), Changes.world_version, R.Changes, Impl->StructureKeys);
	}
	R.Graph = GraphStats();
	R.UpdateMs = ExtraMs + (NowMs() - T0);
	Impl->Session->Invalidate();
	Impl->Edit->Invalidate();
	return R;
}
