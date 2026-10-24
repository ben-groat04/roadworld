#pragma once

// ICPInstancePool: the one contract for "many copies of one mesh, placed by transform". A pool holds the instances of ONE
// module in ONE tile; the layer keeps one pool per (tile, module id). Static meshes use an instanced static mesh
// component, skinned meshes (the PVE trees are Nanite skinned meshes) an instanced skinned mesh component; both sit
// behind this interface and only Private/CPInstancePool.cpp knows which. It must not know what the instances
// represent (lights, trees) or where the sim keeps them.

#include "CoreMinimal.h"

class AActor;
class UObject;

/** How a module's mesh asset is drawn. The module table (CPInstanceModules.h) says which a module id is. */
enum class ECPInstanceKind : uint8
{
	StaticMesh,   // UStaticMesh asset, UInstancedStaticMeshComponent
	SkinnedMesh,  // USkinnedAsset (skeletal mesh), UInstancedSkinnedMeshComponent
};

class CITYPAINTERRENDER_API ICPInstancePool
{
public:
	virtual ~ICPInstancePool() = default;

	/** Replaces every instance. Transforms are local to the pool's origin (centimetres, UE frame). */
	virtual void Set(const TArray<FTransform>& LocalTransforms) = 0;
	/** Removes every instance but keeps the component (used by the timing spike). */
	virtual void RemoveAll() = 0;
	virtual int32 Num() const = 0;
	/** Destroys the component. */
	virtual void Clear() = 0;

	/** A pool owned by `Owner`, placed at OriginCm (world, double). `MeshAsset` must match `Kind` (UStaticMesh or USkinnedAsset), or be null (an empty pool that still registers). */
	static TUniquePtr<ICPInstancePool> Create(AActor& Owner, FName DebugName, ECPInstanceKind Kind, UObject* MeshAsset, const FVector& OriginCm);
};
