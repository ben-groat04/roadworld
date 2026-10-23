#pragma once

// FCPGroundLayer: draws the terrain of the sim world as a grid of mesh tiles (one section each, ground material).
// It asks the sim facade for each tile's mesh and hands it to ICPTileMesh. It must not know about roads, input, the
// camera, or how tile meshes are stored.

#include "ICPRenderLayer.h"
#include "ICPTileMesh.h"

#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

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
	/** Graded display ground: rebuilds the tiles that touch the changed road boxes (the sim reports them in GroundBoxes). */
	virtual void OnTilesChanged(const FCPChangeSet& Changes) override;

private:
	void BuildTile(const FCPRenderContext& Context, int32 I, int32 J);

	TMap<FIntPoint, TUniquePtr<ICPTileMesh>> Tiles;
	FCPRenderContext Ctx;
	TStrongObjectPtr<UMaterialInterface> Material;
	int32 TilesX = 0, TilesY = 0, CellsPerTile = 0;
};
