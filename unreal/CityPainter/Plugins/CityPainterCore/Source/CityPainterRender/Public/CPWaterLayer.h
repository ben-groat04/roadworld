#pragma once

// FCPWaterLayer: the lake and sea surface. One translucent plane at the region's water level (road_tool.water_level_m)
// covering the terrain rectangle plus the skirt; it only shows where the terrain dips below that level, and the depth-fade
// material blends shallow to deep colour (ground_look.water_* of the region pack). Purely visual; picking ignores it.

#include "ICPRenderLayer.h"
#include "ICPTileMesh.h"

class CITYPAINTERRENDER_API FCPWaterLayer : public ICPRenderLayer
{
public:
	FCPWaterLayer() = default;
	FCPWaterLayer(const FCPWaterLayer&) = delete;
	FCPWaterLayer& operator=(const FCPWaterLayer&) = delete;
	static FName Name() { return FName(TEXT("Water")); }
	virtual FName LayerName() const override { return Name(); }
	virtual void Build(const FCPRenderContext& Context) override;
	virtual void Teardown() override;

private:
	TUniquePtr<ICPTileMesh> Mesh;
};
