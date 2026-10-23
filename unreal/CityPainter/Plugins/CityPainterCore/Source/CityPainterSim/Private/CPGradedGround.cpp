#include "CPGradedGround.h"

#include "CPFrame.h"
#include "CPTerrainMesher.h"

#include <chrono>
#include <cmath>

FCPGradedGround::FCPGradedGround(const cp::Heightfield& Terrain, const cp::RoadGraph& Graph, int TileCells)
	: Hf(Terrain), Core(Terrain, Graph, [TileCells] { cp::GradedGroundParams P; P.tile_cells = TileCells; return P; }())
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

void FCPGradedGround::Update(const cp::WorldCache& Cache, const cp::ChangeList& Changes, std::vector<FCPGroundTile>& Changed)
{
	LastMs = 0;
	LastRebuilt = 0;
	Last = cp::GradedGroundUpdate();
	if (!Core.enabled())
	{
		return;
	}
	const auto T0 = std::chrono::steady_clock::now();
	Last = Core.update(Cache, Changes);
	const int Cells = Core.tile_cells();
	for (const cp::TileKey& K : Last.rebuilt)
	{
		const cp::GroundTile* T = Core.tile(K);
		if (!T)
		{
			continue;
		}
		FCPGroundTile Out;
		Out.I = static_cast<int>(K.i);
		Out.J = static_cast<int>(K.j);
		Out.bGraded = true;
		MakeMesh(*T, Out.Mesh);
		Changed.push_back(std::move(Out));
	}
	// Tiles no road reaches any more go back to the natural terrain mesh.
	for (const cp::TileKey& K : Last.restored)
	{
		FCPGroundTile Out;
		Out.I = static_cast<int>(K.i);
		Out.J = static_cast<int>(K.j);
		Out.bGraded = false;
		CPTerrain::BuildTile(Hf, Out.I * Cells, Out.J * Cells, Cells, Out.Mesh);
		Changed.push_back(std::move(Out));
	}
	LastRebuilt = static_cast<int>(Last.rebuilt.size() + Last.restored.size());
	LastMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count();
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
