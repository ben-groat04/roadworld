#include "CPGroundLayer.h"

#include "CPRenderSettings.h"
#include "CPSimWorld.h"
#include "CPTileData.h"
#include "CityPainterRender.h"

#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "CPMaterialTable.h"

void FCPGroundLayer::BuildTile(const FCPRenderContext& Context, int32 I, int32 J)
{
	FCPMeshSection Section;
	Context.Sim->BuildTerrainTile(I * CellsPerTile, J * CellsPerTile, CellsPerTile, Section);
	if (Section.IsEmpty())
	{
		Tiles.Remove(FIntPoint(I, J));
		return;
	}
	TUniquePtr<ICPTileMesh>* Found = Tiles.Find(FIntPoint(I, J));
	if (!Found)
	{
		Found = &Tiles.Add(FIntPoint(I, J), ICPTileMesh::Create(*Context.Root, FName(*FString::Printf(TEXT("Ground_%d_%d"), I, J))));
	}
	(*Found)->SetSection(0, Section, Material.Get());
}

void FCPGroundLayer::Build(const FCPRenderContext& Context)
{
	Teardown();
	if (!Context.Sim || !Context.Root)
	{
		return;
	}
	Ctx = Context;
	const UCPRenderSettings* Settings = GetDefault<UCPRenderSettings>();
	Material.Reset(CPSoftGroundMaterial(Settings->GroundMaterial.LoadSynchronous(), /*bVertexTint*/ true));
	if (!Material.IsValid())
	{
		UE_LOG(LogCPRender, Warning, TEXT("Ground material %s not found; tiles use the default material"), *Settings->GroundMaterial.ToString());
	}

	const FCPTerrainGrid& Grid = Context.Sim->TerrainGrid();
	CellsPerTile = Settings->TerrainTileCells;
	TilesX = (Grid.Nx - 1 + CellsPerTile - 1) / CellsPerTile;
	TilesY = (Grid.Ny - 1 + CellsPerTile - 1) / CellsPerTile;

	const double T0 = FPlatformTime::Seconds();
	for (int32 J = 0; J < TilesY; ++J)
	{
		for (int32 I = 0; I < TilesX; ++I)
		{
			BuildTile(Context, I, J);
		}
	}
	UE_LOG(LogCPRender, Log, TEXT("Ground layer: %d tiles (%d x %d, %d cells = %.0f m each), total build %.0f ms"),
		Tiles.Num(), TilesX, TilesY, CellsPerTile, CellsPerTile * Grid.CellM, (FPlatformTime::Seconds() - T0) * 1000.0);
}

void FCPGroundLayer::OnTilesChanged(const FCPChangeSet& Changes)
{
	if (Changes.GroundBoxes.empty() || !Ctx.Sim || !Ctx.Root || CellsPerTile <= 0)
	{
		return;
	}
	const FCPTerrainGrid& Grid = Ctx.Sim->TerrainGrid();
	const double TileM = CellsPerTile * Grid.CellM;
	TSet<FIntPoint> Dirty;
	for (const std::array<double, 4>& B : Changes.GroundBoxes)
	{
		const int32 I0 = FMath::Clamp(FMath::FloorToInt((B[0] - Grid.MinX) / TileM), 0, TilesX - 1), I1 = FMath::Clamp(FMath::FloorToInt((B[2] - Grid.MinX) / TileM), 0, TilesX - 1);
		const int32 J0 = FMath::Clamp(FMath::FloorToInt((B[1] - Grid.MinY) / TileM), 0, TilesY - 1), J1 = FMath::Clamp(FMath::FloorToInt((B[3] - Grid.MinY) / TileM), 0, TilesY - 1);
		for (int32 J = J0; J <= J1; ++J)
		{
			for (int32 I = I0; I <= I1; ++I)
			{
				Dirty.Add(FIntPoint(I, J));
			}
		}
	}
	const double T0 = FPlatformTime::Seconds();
	for (const FIntPoint& P : Dirty)
	{
		BuildTile(Ctx, P.X, P.Y);
	}
	UE_LOG(LogCPRender, Log, TEXT("Ground layer: %d tiles rebuilt for the graded ground in %.0f ms"), Dirty.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

void FCPGroundLayer::Teardown()
{
	for (TPair<FIntPoint, TUniquePtr<ICPTileMesh>>& Tile : Tiles)
	{
		Tile.Value->Clear();
	}
	Tiles.Reset();
	Ctx = FCPRenderContext();
}
