#include "CPGroundLayer.h"

#include "CPRenderSettings.h"
#include "CPSimWorld.h"
#include "CityPainterRender.h"

#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

void FCPGroundLayer::Build(const FCPRenderContext& Context)
{
	Teardown();
	if (!Context.Sim || !Context.Root)
	{
		return;
	}
	Root = Context.Root;
	const UCPRenderSettings* Settings = GetDefault<UCPRenderSettings>();
	Material.Reset(Settings->GroundMaterial.LoadSynchronous());
	if (!Material.IsValid())
	{
		UE_LOG(LogCPRender, Warning, TEXT("Ground material %s not found; tiles use the default material"), *Settings->GroundMaterial.ToString());
	}

	const FCPTerrainGrid& Grid = Context.Sim->TerrainGrid();
	// The tile grid is the sim's: the graded tiles it sends are indexed on it (UCPRenderSettings::TerrainTileCells must match).
	const int32 Cells = Context.Sim->GroundTileCells();
	if (Cells != Settings->TerrainTileCells)
	{
		UE_LOG(LogCPRender, Warning, TEXT("UCPRenderSettings::TerrainTileCells is %d but the sim world tiles its ground by %d cells: using %d"), Settings->TerrainTileCells, Cells, Cells);
	}
	const int32 TilesX = (Grid.Nx - 1 + Cells - 1) / Cells;
	const int32 TilesY = (Grid.Ny - 1 + Cells - 1) / Cells;

	const double T0 = FPlatformTime::Seconds();
	double SimSeconds = 0.0;
	int64 Triangles = 0;
	FCPMeshSection Section;
	for (int32 J = 0; J < TilesY; ++J)
	{
		for (int32 I = 0; I < TilesX; ++I)
		{
			const double S0 = FPlatformTime::Seconds();
			Context.Sim->BuildTerrainTile(I * Cells, J * Cells, Cells, Section);
			SimSeconds += FPlatformTime::Seconds() - S0;
			if (Section.IsEmpty())
			{
				continue;
			}
			TUniquePtr<ICPTileMesh> Tile = ICPTileMesh::Create(*Context.Root, FName(*FString::Printf(TEXT("Ground_%d_%d"), I, J)));
			Tile->SetSection(0, Section, Material.Get());
			Triangles += static_cast<int64>(Section.TriangleCount());
			Vertices += static_cast<int64>(Section.Position.size());
			TileVertices.Add(FIntPoint(I, J), static_cast<int32>(Section.Position.size()));
			Tiles.Add(FIntPoint(I, J), MoveTemp(Tile));
		}
	}
	UE_LOG(LogCPRender, Log, TEXT("Ground layer: %d tiles (%d x %d, %d cells = %.0f m each), %lld triangles, %lld vertices; sim meshing %.0f ms, total build %.0f ms"),
		Tiles.Num(), TilesX, TilesY, Cells, Cells * Grid.CellM, Triangles, Vertices, SimSeconds * 1000.0, (FPlatformTime::Seconds() - T0) * 1000.0);
}

void FCPGroundLayer::OnTilesChanged(const FCPChangeSet& Changes)
{
	AActor* Owner = Root.Get();
	if (!Owner || Changes.Ground.empty())
	{
		return;
	}
	int32 NumGraded = 0, NumNatural = 0;
	for (const FCPGroundTile& G : Changes.Ground)
	{
		const FIntPoint Key(G.I, G.J);
		if (G.Mesh.IsEmpty())
		{
			continue;
		}
		// The replacement exists before the old mesh goes.
		TUniquePtr<ICPTileMesh> Fresh = ICPTileMesh::Create(*Owner, FName(*FString::Printf(TEXT("Ground_%d_%d_%s_%u"), G.I, G.J, G.bGraded ? TEXT("graded") : TEXT("natural"), ++Serial)));
		Fresh->SetSection(0, G.Mesh, Material.Get());
		if (TUniquePtr<ICPTileMesh>* Old = Tiles.Find(Key))
		{
			(*Old)->Clear();
		}
		Tiles.Add(Key, MoveTemp(Fresh));
		Vertices += static_cast<int64>(G.Mesh.Position.size()) - TileVertices.FindRef(Key);
		TileVertices.Add(Key, static_cast<int32>(G.Mesh.Position.size()));
		if (G.bGraded)
		{
			this->Graded.Add(Key);
			++NumGraded;
		}
		else
		{
			this->Graded.Remove(Key);
			++NumNatural;
		}
	}
	UE_LOG(LogCPRender, Log, TEXT("Ground layer: %d tiles graded around roads, %d back to natural; %d graded now, world v%llu"), NumGraded, NumNatural, this->Graded.Num(), static_cast<unsigned long long>(Changes.WorldVersion));
}

bool FCPGroundLayer::SampleDrawnHeightCm(double XCm, double YCm, double& OutZCm) const
{
	for (const TPair<FIntPoint, TUniquePtr<ICPTileMesh>>& Pair : Tiles)
	{
		if (Pair.Value->SampleHeightCm(XCm, YCm, OutZCm))
		{
			return true;
		}
	}
	return false;
}

void FCPGroundLayer::Teardown()
{
	for (TPair<FIntPoint, TUniquePtr<ICPTileMesh>>& Pair : Tiles)
	{
		Pair.Value->Clear();
	}
	Tiles.Reset();
	Graded.Reset();
	TileVertices.Reset();
	Vertices = 0;
	Root.Reset();
	Material.Reset();
}
