#pragma once

// ICPTileMesh: the one contract for "a chunk of static triangle mesh in the world". Layers use only this; the
// implementation (today a ProceduralMeshComponent, see Private/CPProcTileMesh.cpp, the only file that includes it)
// can be swapped for another mesh technology without touching any layer. It must not know what the mesh represents
// (ground, road, markings) and layers must not know how it is stored.

#include "CoreMinimal.h"

#include "CPMeshData.h"

class AActor;
class UMaterialInterface;

class CITYPAINTERRENDER_API ICPTileMesh
{
public:
	virtual ~ICPTileMesh() = default;

	/** Creates or replaces one section. The data is positioned by Data.OriginUeCm. */
	virtual void SetSection(int32 SectionIndex, const FCPMeshSection& Data, UMaterialInterface* Material) = 0;
	/** Removes one section (no-op when it does not exist); the other sections stay. */
	virtual void ClearSection(int32 SectionIndex) = 0;
	virtual void Clear() = 0;
	/** Reads the mesh the ENGINE holds (not the data it was given): the height in Unreal cm of the surface at world (XCm, YCm), by barycentric
	 *  interpolation of the stored triangles, section 0. False when the point is outside the mesh. For tests of what is really drawn. */
	virtual bool SampleHeightCm(double XCm, double YCm, double& OutZCm) const = 0;

	/** A tile mesh owned by `Owner` (the component lives and dies with that actor). */
	static TUniquePtr<ICPTileMesh> Create(AActor& Owner, FName DebugName);
};
