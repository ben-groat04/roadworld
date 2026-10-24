#include "CPStructureLayer.h"

FCPStructureLayer::FCPStructureLayer() : FCPTileSectionLayer(CPLayer::Structures) {}

UMaterialInterface* FCPStructureLayer::MaterialFor(const FCPKeyedSection& Section)
{
	return Materials.ForSurface(UTF8_TO_TCHAR(Section.Key.c_str()));
}
