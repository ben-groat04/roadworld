#pragma once

// FCPStructureLayer: draws the bridges (deck, parapets, piers, abutments), tunnels (lining, portals) and retaining walls the
// sim builds from the road graph and the graded ground (sim_core structure_mesh.h), as tile meshes with one section per surface
// class. The facade publishes them as the "structures" tiles of every change set. It must not know about roads or the tool.

#include "CPTileSectionLayer.h"

class CITYPAINTERRENDER_API FCPStructureLayer : public FCPTileSectionLayer
{
public:
	FCPStructureLayer();
	static FName Name() { return FName(TEXT("Structures")); }
	virtual FName LayerName() const override { return Name(); }

protected:
	virtual UMaterialInterface* MaterialFor(const FCPKeyedSection& Section) override;
};
