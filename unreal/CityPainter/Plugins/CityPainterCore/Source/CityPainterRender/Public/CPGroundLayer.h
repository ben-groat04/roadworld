#pragma once

// FCPGroundLayer: draws the terrain of the sim world as a grid of mesh tiles (one section each, ground material).
// It asks the sim facade for each tile's mesh and hands it to ICPTileMesh. Where roads are, the sim hands it graded tiles
// (road formation, cut, fill, verge: FCPChangeSet::Ground) that replace the natural tile mesh; a tile no road reaches any more
// gets its natural mesh back. It must not know about roads, input, the camera, or how tile meshes are stored.

#include "ICPRenderLayer.h"
#include "ICPTileMesh.h"

class UMaterialInterface;

class CITYPAINTERRENDER_API FCPGroundLayer : public ICPRenderLayer
{
public:
	FCPGroundLayer() = default;
	FCPGroundLayer(const FCPGroundLayer&) = delete;
	FCPGroundLayer& operator=(const FCPGroundLayer&) = delete;
	static FName Name() { return FName(TEXT("Ground")); }
	virtual FName LayerName() const override { return Name(); }
	virtual void Build(const FCPRenderContext& Context) override;
	virtual void Teardown() override;
	virtual void OnTilesChanged(const FCPChangeSet& Changes) override;
	virtual int64 NumVertices() const override { return Vertices; }

	/** The height in Unreal cm of the mesh the engine holds at world (XCm, YCm) (the drawn ground, read back from the engine). False off the tiles. */
	bool SampleDrawnHeightCm(double XCm, double YCm, double& OutZCm) const;
	/** Tiles currently drawn from graded ground (for tests and logs). */
	int32 NumGradedTiles() const { return Graded.Num(); }

private:
	TMap<FIntPoint, TUniquePtr<ICPTileMesh>> Tiles;   // every terrain tile, by (I, J)
	TSet<FIntPoint> Graded;
	TMap<FIntPoint, int32> TileVertices;
	int64 Vertices = 0;
	uint32 Serial = 0;   // component names stay unique: a new component must never reuse the name of the one it replaces
	TWeakObjectPtr<AActor> Root;
	TStrongObjectPtr<UMaterialInterface> Material;
};
