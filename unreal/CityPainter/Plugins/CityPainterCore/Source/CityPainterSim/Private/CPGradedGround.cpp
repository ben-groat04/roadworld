#include "CPGradedGround.h"

#include "CPFrame.h"
#include "CPTerrainMesher.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <set>

namespace
{
// Formation level below the road surface in the game: 3 cm (the region value, 15 cm, is the engineering sub-base depth; the
// game draws the asphalt itself and must not show a 15 cm gap at its edge). The renderer's terrain is then 0.03 m under the
// carriageway everywhere: asphalt never sinks into it and never floats.
constexpr double kFormationDropM = 0.03;
// How far beyond a road's grading reach (GradingRoad::bbox) a tile still counts as touched: the smoothing pass reaches this far.
constexpr double kReachMarginM = 16.0;
constexpr int kBlockVerts = 64;     // vertices graded per call (at 0.5 m texels: 129 x 129)
constexpr double kChunkTileM = 256.0;       // WorldCacheParams::tile_size (not overridden by FCPSimWorld)
constexpr double kImprintMaxStepM = 1.0;    // road surface and graded ground further apart than this: a structure, keep the graded ground
constexpr double kAsphaltReachM = 2.0;      // terrain vertices this close to an asphalt triangle take its plane height (a 1 m mesh cannot follow a 15 cm kerb step)

std::uint64_t Mix(std::uint64_t H, double V)
{
	std::uint64_t B = 0;
	std::memcpy(&B, &V, sizeof(B));
	H ^= B + 0x9e3779b97f4a7c15ull + (H << 6) + (H >> 2);
	return H;
}

bool Overlaps(const cp::Box2& B, double X0, double Y0, double X1, double Y1, double Margin)
{
	return !(B.x1 + Margin < X0 || B.x0 - Margin > X1 || B.y1 + Margin < Y0 || B.y0 - Margin > Y1);
}
}  // namespace

FCPGradedGround::FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& InGraph, int TileCells) : Hf(Terrain), Graph(InGraph), Cells(TileCells)
{
	const double C = Hf.cell();
	// Whole-metre cells only: the mesh is 1 m and the grading texels 0.5 m, both aligned to the cell corners.
	bEnabled = Cells > 0 && C >= 1.0 && std::abs(C - std::round(C)) < 1e-9;
	MeshRes = 1.0;
}

bool FCPGradedGround::TileExtent(int I, int J, double& X0, double& Y0, int& Nx, int& Ny) const
{
	const int CellsX = std::min(Cells, (Hf.nx() - 1) - I * Cells), CellsY = std::min(Cells, (Hf.ny() - 1) - J * Cells);
	if (I < 0 || J < 0 || CellsX <= 0 || CellsY <= 0)
	{
		return false;
	}
	X0 = Hf.origin().x + I * Cells * Hf.cell();
	Y0 = Hf.origin().y + J * Cells * Hf.cell();
	Nx = static_cast<int>(std::lround(CellsX * Hf.cell() / MeshRes));
	Ny = static_cast<int>(std::lround(CellsY * Hf.cell() / MeshRes));
	return true;
}

double FCPGradedGround::TriHeight(double H00, double H10, double H11, double H01, double Fx, double Fy)
{
	// The terrain mesher splits each cell A(i,j) B(i+1,j) C(i+1,j+1) / A C D(i,j+1): the same here, so a natural point has the height the natural mesh shows.
	return Fx >= Fy ? H00 + Fx * (H10 - H00) + Fy * (H11 - H10) : H00 + Fx * (H11 - H01) + Fy * (H01 - H00);
}

double FCPGradedGround::NaturalTri(double X, double Y) const
{
	const double C = Hf.cell();
	const double U = std::clamp((X - Hf.origin().x) / C, 0.0, static_cast<double>(Hf.nx() - 1));
	const double V = std::clamp((Y - Hf.origin().y) / C, 0.0, static_cast<double>(Hf.ny() - 1));
	const int I = std::min(static_cast<int>(std::floor(U)), Hf.nx() - 2), J = std::min(static_cast<int>(std::floor(V)), Hf.ny() - 2);
	return TriHeight(Hf.at(I, J), Hf.at(I + 1, J), Hf.at(I + 1, J + 1), Hf.at(I, J + 1), U - I, V - J);
}

void FCPGradedGround::BuildTile(int I, int J, const std::vector<cp::GradingRoad>& Roads, const cp::GradingParams& P, const cp::GroundFn& Natural, cp::GradeWorkspace& Ws, FTile& Out) const
{
	double X0 = 0, Y0 = 0;
	int Nx = 0, Ny = 0;
	TileExtent(I, J, X0, Y0, Nx, Ny);
	Out.Nx = Nx;
	Out.Ny = Ny;
	Out.X0 = X0;
	Out.Y0 = Y0;
	const int V = Nx + 3, W = Ny + 3;
	Out.H.assign(static_cast<std::size_t>(V) * W, 0.0f);
	std::vector<float> Block;
	for (int B0 = 0; B0 < W; B0 += kBlockVerts)
	{
		const int B1 = std::min(B0 + kBlockVerts - 1, W - 1);
		for (int A0 = 0; A0 < V; A0 += kBlockVerts)
		{
			const int A1 = std::min(A0 + kBlockVerts - 1, V - 1);
			const double Bx0 = X0 + (A0 - 1) * MeshRes, Bx1 = X0 + (A1 - 1) * MeshRes;
			const double By0 = Y0 + (B0 - 1) * MeshRes, By1 = Y0 + (B1 - 1) * MeshRes;
			bool bNear = false;
			for (const cp::GradingRoad& R : Roads)
			{
				if (Overlaps(R.bbox, Bx0, By0, Bx1, By1, kReachMarginM)) { bNear = true; break; }
			}
			if (!bNear)
			{
				for (int B = B0; B <= B1; ++B)
				{
					for (int A = A0; A <= A1; ++A)
					{
						Out.H[static_cast<std::size_t>(B) * V + A] = static_cast<float>(NaturalTri(X0 + (A - 1) * MeshRes, Y0 + (B - 1) * MeshRes));
					}
				}
				continue;
			}
			// Grade at 0.5 m texels (texel spacing is half the mesh spacing); keep every second texel.
			const int Tx = 2 * (A1 - A0) + 1, Ty = 2 * (B1 - B0) + 1;
			Block.assign(static_cast<std::size_t>(Tx) * Ty, 0.0f);
			const cp::TileSpec Spec{Bx0, By0, Tx, Ty, MeshRes * 0.5};
			cp::grade_tile_smooth_into(Roads, P, Spec, Natural, Block.data(), nullptr, Ws);
			for (int B = B0; B <= B1; ++B)
			{
				for (int A = A0; A <= A1; ++A)
				{
					Out.H[static_cast<std::size_t>(B) * V + A] = Block[static_cast<std::size_t>(2 * (B - B0)) * Tx + 2 * (A - A0)];
				}
			}
		}
	}
}

void FCPGradedGround::MakeMesh(int, int, const FTile& T, FCPMeshSection& Out) const
{
	Out = FCPMeshSection();
	const int V = T.Nx + 3;
	auto Hh = [&](int A, int B) { return static_cast<double>(T.H[static_cast<std::size_t>(B) * V + A]); };
	const CPFrame::FD3 OriginSim{T.X0, T.Y0, Hh(1, 1)};
	const CPFrame::FD3 OriginUe = CPFrame::SimToUE(OriginSim);
	Out.OriginUeCm[0] = OriginUe.X;
	Out.OriginUeCm[1] = OriginUe.Y;
	Out.OriginUeCm[2] = OriginUe.Z;
	const std::size_t NumVerts = static_cast<std::size_t>(T.Nx + 1) * (T.Ny + 1);
	Out.Position.reserve(NumVerts);
	Out.Normal.reserve(NumVerts);
	Out.TangentX.reserve(NumVerts);
	Out.UV0.reserve(NumVerts);
	for (int B = 1; B <= T.Ny + 1; ++B)
	{
		for (int A = 1; A <= T.Nx + 1; ++A)
		{
			const double X = T.X0 + (A - 1) * MeshRes, Y = T.Y0 + (B - 1) * MeshRes, Z = Hh(A, B);
			const CPFrame::FD3 P = CPFrame::SimToUE({X - OriginSim.X, Y - OriginSim.Y, Z - OriginSim.Z});
			Out.Position.push_back({static_cast<float>(P.X), static_cast<float>(P.Y), static_cast<float>(P.Z)});
			const double Dx = (Hh(A + 1, B) - Hh(A - 1, B)) / (2.0 * MeshRes), Dy = (Hh(A, B + 1) - Hh(A, B - 1)) / (2.0 * MeshRes);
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
	Out.Indices.reserve(static_cast<std::size_t>(T.Nx) * T.Ny * 6);
	const int Stride = T.Nx + 1;
	for (int J = 0; J < T.Ny; ++J)
	{
		for (int I = 0; I < T.Nx; ++I)
		{
			const std::int32_t A = J * Stride + I, B = A + 1, C = A + Stride + 1, D = A + Stride;
			Out.Indices.insert(Out.Indices.end(), {A, B, C, A, C, D});
		}
	}
	Out.bTangentFlipY = true;
}

std::uint64_t FCPGradedGround::RoadMeshSignature(const cp::WorldCache& Cache, double X0, double Y0, double X1, double Y1) const
{
	std::uint64_t Sig = 1469598103934665603ull;
	const cp::TileKey A = cp::tile_of({X0, Y0}, kChunkTileM), B = cp::tile_of({X1, Y1}, kChunkTileM);
	for (std::int64_t J = A.j; J <= B.j; ++J)
	{
		for (std::int64_t I = A.i; I <= B.i; ++I)
		{
			Sig = (Sig ^ Cache.tile_version(cp::kLayerRoadMesh, {I, J})) * 1099511628211ull;
		}
	}
	return Sig;
}

namespace
{
// Plan distance from (Px, Py) to the triangle (0 inside) and the barycentric plane height at that point extrapolated from the triangle's plane.
struct FTriHit
{
	double Dist = 1e30, Z = 0;
};

FTriHit TriangleHit(double Px, double Py, double X0, double Y0, double Z0, double X1, double Y1, double Z1, double X2, double Y2, double Z2, double Den)
{
	const double L0 = ((Y1 - Y2) * (Px - X2) + (X2 - X1) * (Py - Y2)) / Den, L1 = ((Y2 - Y0) * (Px - X2) + (X0 - X2) * (Py - Y2)) / Den, L2 = 1.0 - L0 - L1;
	FTriHit H;
	H.Z = L0 * Z0 + L1 * Z1 + L2 * Z2;   // the plane, extrapolated outside the triangle
	if (L0 >= -1e-9 && L1 >= -1e-9 && L2 >= -1e-9)
	{
		H.Dist = 0;
		return H;
	}
	auto Seg = [&](double Ax, double Ay, double Bx, double By)
	{
		const double Dx = Bx - Ax, Dy = By - Ay, Len2 = Dx * Dx + Dy * Dy;
		const double U = Len2 > 0 ? std::clamp(((Px - Ax) * Dx + (Py - Ay) * Dy) / Len2, 0.0, 1.0) : 0.0;
		return std::hypot(Px - (Ax + U * Dx), Py - (Ay + U * Dy));
	};
	H.Dist = std::min({Seg(X0, Y0, X1, Y1), Seg(X1, Y1, X2, Y2), Seg(X2, Y2, X0, Y0)});
	return H;
}
}  // namespace

void FCPGradedGround::ImprintRoadSurfaces(const cp::WorldCache& Cache, FTile& T) const
{
	// The terrain must meet the surface the renderer DRAWS, not an idealised profile: crossfall, kerbs and junction blends make the
	// rendered road differ from the edge profile by centimetres (junctions: up to decimetres), and a 1 m terrain mesh cannot follow a 15 cm
	// kerb step. So (1) every terrain vertex within kAsphaltReachM of an ASPHALT triangle gets that triangle's plane height (extrapolated
	// outside it; the nearest triangle wins, the lowest where several cover the vertex) minus the formation drop: under the carriageway the
	// terrain is exactly drop below the asphalt, and the kerb and footway above it sit on ground that ramps up beneath them; (2) a vertex
	// further out but under another road surface (footway, kerb, island) gets the lowest covering surface minus the drop. Where the
	// result is more than kImprintMaxStepM from the graded ground (a bridge deck far above the ground, a tunnel far below it) the graded ground is kept.
	const int V = T.Nx + 3, W = T.Ny + 3;
	const double Xmin = T.X0 - MeshRes, Ymin = T.Y0 - MeshRes, Xmax = T.X0 + (T.Nx + 1) * MeshRes, Ymax = T.Y0 + (T.Ny + 1) * MeshRes;
	const cp::TileKey K0 = cp::tile_of({Xmin - kAsphaltReachM, Ymin - kAsphaltReachM}, kChunkTileM), K1 = cp::tile_of({Xmax + kAsphaltReachM, Ymax + kAsphaltReachM}, kChunkTileM);
	std::vector<float> AsphaltDist(T.H.size(), 1e30f), AsphaltZ(T.H.size(), 0.0f), OtherZ(T.H.size(), 1e30f);
	for (std::int64_t J = K0.j; J <= K1.j; ++J)
	{
		for (std::int64_t I = K0.i; I <= K1.i; ++I)
		{
			const std::shared_ptr<const cp::MeshChunk> Chunk = Cache.road_mesh({I, J});
			if (!Chunk) { continue; }
			for (const auto& [Class, Buf] : Chunk->surfaces)
			{
				const bool bAsphalt = Class == "asphalt";
				const double Reach = bAsphalt ? kAsphaltReachM : 0.0;
				for (std::size_t K = 0; K + 2 < Buf.indices.size(); K += 3)
				{
					const cp::Float3 &P0 = Buf.positions[Buf.indices[K]], &P1 = Buf.positions[Buf.indices[K + 1]], &P2 = Buf.positions[Buf.indices[K + 2]];
					const double X0 = Chunk->origin.x + P0.x, Y0 = Chunk->origin.y + P0.y, Z0 = Chunk->origin.z + P0.z;
					const double X1 = Chunk->origin.x + P1.x, Y1 = Chunk->origin.y + P1.y, Z1 = Chunk->origin.z + P1.z;
					const double X2 = Chunk->origin.x + P2.x, Y2 = Chunk->origin.y + P2.y, Z2 = Chunk->origin.z + P2.z;
					const double Den = (Y1 - Y2) * (X0 - X2) + (X2 - X1) * (Y0 - Y2);
					if (std::abs(Den) < 1e-9) { continue; }   // vertical faces (kerb sides) have no plan area
					const int A0 = std::max(0, static_cast<int>(std::ceil((std::min({X0, X1, X2}) - Reach - T.X0) / MeshRes)) + 1), A1 = std::min(V - 1, static_cast<int>(std::floor((std::max({X0, X1, X2}) + Reach - T.X0) / MeshRes)) + 1);
					const int B0 = std::max(0, static_cast<int>(std::ceil((std::min({Y0, Y1, Y2}) - Reach - T.Y0) / MeshRes)) + 1), B1 = std::min(W - 1, static_cast<int>(std::floor((std::max({Y0, Y1, Y2}) + Reach - T.Y0) / MeshRes)) + 1);
					for (int B = B0; B <= B1; ++B)
					{
						for (int A = A0; A <= A1; ++A)
						{
							const std::size_t N = static_cast<std::size_t>(B) * V + A;
							const FTriHit H = TriangleHit(T.X0 + (A - 1) * MeshRes, T.Y0 + (B - 1) * MeshRes, X0, Y0, Z0, X1, Y1, Z1, X2, Y2, Z2, Den);
							if (bAsphalt)
							{
								if (H.Dist > Reach) { continue; }
								// nearest wins; where several cover the vertex (distance 0) the lowest, so the terrain is never above any covering asphalt
								if (H.Dist < AsphaltDist[N] - 1e-9 || (H.Dist < 1e-9 && AsphaltDist[N] < 1e-9 && H.Z < AsphaltZ[N]))
								{
									AsphaltDist[N] = static_cast<float>(H.Dist);
									AsphaltZ[N] = static_cast<float>(H.Z);
								}
							}
							else if (H.Dist < 1e-9)
							{
								OtherZ[N] = std::min(OtherZ[N], static_cast<float>(H.Z));
							}
						}
					}
				}
			}
		}
	}
	for (std::size_t N = 0; N < T.H.size(); ++N)
	{
		double Z;
		if (AsphaltDist[N] < 1e29f) { Z = AsphaltZ[N]; }
		else if (OtherZ[N] < 1e29f) { Z = OtherZ[N]; }
		else { continue; }
		const double Target = Z - kFormationDropM;
		if (std::abs(Target - T.H[N]) < kImprintMaxStepM)
		{
			T.H[N] = static_cast<float>(Target);
		}
	}
}

void FCPGradedGround::Update(const cp::WorldCache& Cache, std::vector<FCPGroundTile>& Changed)
{
	LastMs = 0;
	LastRebuilt = 0;
	if (!bEnabled)
	{
		return;
	}
	const auto T0 = std::chrono::steady_clock::now();
	const cp::RegionPack* Region = Graph.region();
	std::vector<cp::GradingRoad> Roads;
	cp::GradingParams P;
	const cp::GroundFn Natural = cp::ground_fn(Hf);
	if (Region)
	{
		P = cp::GradingParams::from_rules(Region->grading);
		P.formation_drop = kFormationDropM;
		std::vector<cp::SampledRoad> Sampled = cp::sample_graph_for_grading(Graph, P);
		for (cp::SampledRoad& R : Sampled)
		{
			cp::classify_road(R, Natural, P, cp::StructureMode::Authored);
		}
		Roads = cp::prepare_grading_roads(Sampled, Natural, P);
	}

	// Tiles a road reaches, with the signature of everything that can change their ground.
	std::set<std::pair<int, int>> Wanted;
	const double TileM = Cells * Hf.cell();
	for (const cp::GradingRoad& R : Roads)
	{
		const int I0 = std::max(0, static_cast<int>(std::floor((R.bbox.x0 - kReachMarginM - Hf.origin().x) / TileM)));
		const int I1 = static_cast<int>(std::floor((R.bbox.x1 + kReachMarginM - Hf.origin().x) / TileM));
		const int J0 = std::max(0, static_cast<int>(std::floor((R.bbox.y0 - kReachMarginM - Hf.origin().y) / TileM)));
		const int J1 = static_cast<int>(std::floor((R.bbox.y1 + kReachMarginM - Hf.origin().y) / TileM));
		for (int J = J0; J <= J1; ++J)
		{
			for (int I = I0; I <= I1; ++I)
			{
				double X0, Y0;
				int Nx, Ny;
				if (TileExtent(I, J, X0, Y0, Nx, Ny)) { Wanted.insert({I, J}); }
			}
		}
	}

	cp::GradeWorkspace Ws;
	int Rebuilt = 0;
	for (const std::pair<int, int>& Key : Wanted)
	{
		double X0, Y0;
		int Nx, Ny;
		TileExtent(Key.first, Key.second, X0, Y0, Nx, Ny);
		std::uint64_t Sig = 1469598103934665603ull;
		for (const cp::GradingRoad& R : Roads)
		{
			if (!Overlaps(R.bbox, X0 - 1, Y0 - 1, X0 + Nx * MeshRes + 1, Y0 + Ny * MeshRes + 1, kReachMarginM)) { continue; }
			Sig = Mix(Sig, R.half_width);
			Sig = Mix(Sig, R.reach);
			for (const cp::GradingSample& S : R.samples)
			{
				Sig = Mix(Sig, S.x); Sig = Mix(Sig, S.y); Sig = Mix(Sig, S.z);
				Sig = Mix(Sig, S.wwL); Sig = Mix(Sig, S.wwR);
				Sig = Mix(Sig, S.wL + 4.0 * S.wR + 16.0 * S.br + 32.0 * S.tu);
			}
		}
		Sig = Mix(Sig, static_cast<double>(RoadMeshSignature(Cache, X0 - 2, Y0 - 2, X0 + Nx * MeshRes + 2, Y0 + Ny * MeshRes + 2) & 0xFFFFFFFFFFFFull));
		auto It = Tiles.find(Key);
		if (It != Tiles.end() && It->second.Signature == Sig)
		{
			continue;
		}
		FTile& T = Tiles[Key];
		T.Signature = Sig;
		BuildTile(Key.first, Key.second, Roads, P, Natural, Ws, T);
		ImprintRoadSurfaces(Cache, T);
		FCPGroundTile Out;
		Out.I = Key.first;
		Out.J = Key.second;
		Out.bGraded = true;
		MakeMesh(Key.first, Key.second, T, Out.Mesh);
		Changed.push_back(std::move(Out));
		++Rebuilt;
	}
	// Tiles no road reaches any more go back to the natural terrain mesh.
	for (auto It = Tiles.begin(); It != Tiles.end();)
	{
		if (Wanted.count(It->first))
		{
			++It;
			continue;
		}
		FCPGroundTile Out;
		Out.I = It->first.first;
		Out.J = It->first.second;
		Out.bGraded = false;
		CPTerrain::BuildTile(Hf, Out.I * Cells, Out.J * Cells, Cells, Out.Mesh);
		Changed.push_back(std::move(Out));
		It = Tiles.erase(It);
		++Rebuilt;
	}
	LastRebuilt = Rebuilt;
	LastMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count();
}

void FCPGradedGround::AppendAll(std::vector<FCPGroundTile>& Out) const
{
	for (const auto& [Key, T] : Tiles)
	{
		FCPGroundTile G;
		G.I = Key.first;
		G.J = Key.second;
		G.bGraded = true;
		MakeMesh(Key.first, Key.second, T, G.Mesh);
		Out.push_back(std::move(G));
	}
}

bool FCPGradedGround::IsGraded(double X, double Y) const
{
	const double TileM = Cells * Hf.cell();
	const int I = static_cast<int>(std::floor((X - Hf.origin().x) / TileM)), J = static_cast<int>(std::floor((Y - Hf.origin().y) / TileM));
	return Tiles.count({I, J}) != 0;
}

double FCPGradedGround::RenderedHeight(double X, double Y) const
{
	const double TileM = Cells * Hf.cell();
	const int I = static_cast<int>(std::floor((X - Hf.origin().x) / TileM)), J = static_cast<int>(std::floor((Y - Hf.origin().y) / TileM));
	const auto It = Tiles.find({I, J});
	if (It == Tiles.end())
	{
		return NaturalTri(X, Y);
	}
	const FTile& T = It->second;
	const int V = T.Nx + 3;
	const double U = std::clamp((X - T.X0) / MeshRes, 0.0, static_cast<double>(T.Nx));
	const double Vv = std::clamp((Y - T.Y0) / MeshRes, 0.0, static_cast<double>(T.Ny));
	const int A = std::min(static_cast<int>(std::floor(U)), T.Nx - 1), B = std::min(static_cast<int>(std::floor(Vv)), T.Ny - 1);
	auto Hh = [&](int Ai, int Bi) { return static_cast<double>(T.H[static_cast<std::size_t>(Bi + 1) * V + (Ai + 1)]); };
	return TriHeight(Hh(A, B), Hh(A + 1, B), Hh(A + 1, B + 1), Hh(A, B + 1), U - A, Vv - B);
}
