#pragma once

// FCPMaterialTable: the ONE mapping from what the sim says a surface or a marking is (surface class "asphalt", paint
// colour "white") to a material asset, with the fallback when an asset is missing (logged once per key, never silent).
// Layers ask it for a material by sim key; they do not know asset paths. It must not know about tiles or meshes.

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UMaterialInterface;

/** The ground material with its fine texture detail faded out at game camera distances: the 2 m grass tile and the 7 m soil blotches read as a lattice and dark dots from 100+ m (m3ui-r3 item 5);
 *  the prototype's ground is soft tint patches only. Returns a dynamic instance of Base (Base itself when it is null). bVertexTint: the mesh carries its ground colour in the vertex colour (terrain, skirt): the material then follows it (VertexTintWeight 1) and the soil blotches are off. Material parameters of M_Ground (unreal/tools/py/mat_defs.py): DetailFadeStartM, DetailFadeEndM, SoilAmount. */
CITYPAINTERRENDER_API UMaterialInterface* CPSoftGroundMaterial(UMaterialInterface* Base, bool bVertexTint = false);

class CITYPAINTERRENDER_API FCPMaterialTable
{
public:
	/** Material of a road surface class ("asphalt", "paving", "kerb", "grass", "island"). Never null. */
	UMaterialInterface* ForSurface(const FString& SurfaceClass);
	/** Material of a paint colour id ("white", "yellow"). Never null. */
	UMaterialInterface* ForMarking(const FString& ColourId);

private:
	UMaterialInterface* Resolve(const FString& CacheKey, const FString& ObjectPath);
	TMap<FString, TStrongObjectPtr<UMaterialInterface>> Cache;
};
