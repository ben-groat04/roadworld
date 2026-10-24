#pragma once

// FCPInstanceLayer: draws the instances (FCPLayerTile::Instances) of one sim layer: one pool per (tile, module id),
// swapped tile by tile as change sets arrive (the new pools exist before the old ones go). Street lights today; trees and
// hedge shrubs are further sim layers with their own module ids and use this class unchanged. It has no light-specific
// names: the sim layer name and the module table are its only inputs. It must not know about other layers or input.

#include "CPInstanceModules.h"
#include "CPTileData.h"
#include "ICPInstancePool.h"
#include "ICPRenderLayer.h"

class CITYPAINTERRENDER_API FCPInstanceLayer : public ICPRenderLayer
{
public:
	FCPInstanceLayer(FName InLayerName, const char* InSimLayer);
	FCPInstanceLayer(const FCPInstanceLayer&) = delete;
	FCPInstanceLayer& operator=(const FCPInstanceLayer&) = delete;

	virtual FName LayerName() const override { return Name; }
	virtual void Build(const FCPRenderContext& Context) override;
	virtual void Teardown() override;
	virtual void OnTilesChanged(const FCPChangeSet& Changes) override;

	int32 NumTiles() const { return Tiles.Num(); }
	/** Instances currently shown over all tiles and modules. */
	int32 NumInstances() const;
	FCPInstanceModules& Modules() { return ModuleTable; }

private:
	struct FTilePools
	{
		TArray<TPair<FName, TUniquePtr<ICPInstancePool>>> Pools;
	};
	const FName Name;
	const FString SimLayer;
	FCPInstanceModules ModuleTable;
	TWeakObjectPtr<AActor> Root;
	TMap<FIntPoint, FTilePools> Tiles;
};
