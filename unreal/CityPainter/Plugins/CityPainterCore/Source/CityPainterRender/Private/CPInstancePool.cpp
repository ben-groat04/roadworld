// The ICPInstancePool implementations. THIS IS THE ONLY FILE that includes the instanced mesh component headers, so
// switching instancing technology (ISM, HISM, instanced skinned) touches one place. Collision is off (picking is
// analytic in the sim).

#include "ICPInstancePool.h"

#include "CityPainterRender.h"

#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace
{
class FCPStaticPool final : public ICPInstancePool
{
public:
	FCPStaticPool(AActor& Owner, FName DebugName, UStaticMesh* Mesh, const FVector& OriginCm)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(&Owner, DebugName);
		C->SetMobility(EComponentMobility::Static);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetStaticMesh(Mesh);
		// Not attached: the root is not static (attaching a static component to it is refused); the world location is set directly.
		C->SetWorldLocation(OriginCm);
		C->RegisterComponent();
		Component = C;
	}
	virtual void Set(const TArray<FTransform>& LocalTransforms) override
	{
		if (UInstancedStaticMeshComponent* C = Component.Get())
		{
			C->ClearInstances();
			if (LocalTransforms.Num() > 0)
			{
				C->AddInstances(LocalTransforms, false, false, false);
			}
		}
	}
	virtual void RemoveAll() override
	{
		if (UInstancedStaticMeshComponent* C = Component.Get())
		{
			C->ClearInstances();
		}
	}
	virtual int32 Num() const override
	{
		const UInstancedStaticMeshComponent* C = Component.Get();
		return C ? C->GetInstanceCount() : 0;
	}
	virtual void Clear() override
	{
		if (UInstancedStaticMeshComponent* C = Component.Get())
		{
			C->DestroyComponent();
		}
		Component.Reset();
	}

private:
	TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
};

// Skinned path (the PVE trees are Nanite skinned meshes). API checked in C:\UE_5.8 Engine/Classes/Components/
// InstancedSkinnedMeshComponent.h: SetSkinnedAssetAndUpdate (USkinnedMeshComponent), AddInstances(Transforms,
// AnimationIndices, bShouldReturnIds, bWorldSpace), ClearInstances. Animation index 0 = no bank animation.
class FCPSkinnedPool final : public ICPInstancePool
{
public:
	FCPSkinnedPool(AActor& Owner, FName DebugName, USkinnedAsset* Mesh, const FVector& OriginCm)
	{
		UInstancedSkinnedMeshComponent* C = NewObject<UInstancedSkinnedMeshComponent>(&Owner, DebugName);
		C->SetMobility(EComponentMobility::Static);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Mesh)
		{
			C->SetSkinnedAssetAndUpdate(Mesh);
		}
		// Not attached: the root is not static (attaching a static component to it is refused); the world location is set directly.
		C->SetWorldLocation(OriginCm);
		C->RegisterComponent();
		Component = C;
		Count = 0;
	}
	virtual void Set(const TArray<FTransform>& LocalTransforms) override
	{
		if (UInstancedSkinnedMeshComponent* C = Component.Get())
		{
			C->ClearInstances();
			Count = 0;
			if (LocalTransforms.Num() > 0)
			{
				TArray<int32> Anim;
				Anim.SetNumZeroed(LocalTransforms.Num());
				C->AddInstances(LocalTransforms, Anim, false, false);
				Count = LocalTransforms.Num();
			}
		}
	}
	virtual void RemoveAll() override
	{
		if (UInstancedSkinnedMeshComponent* C = Component.Get())
		{
			C->ClearInstances();
		}
		Count = 0;
	}
	virtual int32 Num() const override { return Count; }
	virtual void Clear() override
	{
		if (UInstancedSkinnedMeshComponent* C = Component.Get())
		{
			C->DestroyComponent();
		}
		Component.Reset();
		Count = 0;
	}

private:
	TWeakObjectPtr<UInstancedSkinnedMeshComponent> Component;
	int32 Count = 0;
};
}  // namespace

TUniquePtr<ICPInstancePool> ICPInstancePool::Create(AActor& Owner, FName DebugName, ECPInstanceKind Kind, UObject* MeshAsset, const FVector& OriginCm)
{
	if (Kind == ECPInstanceKind::SkinnedMesh)
	{
		return MakeUnique<FCPSkinnedPool>(Owner, DebugName, Cast<USkinnedAsset>(MeshAsset), OriginCm);
	}
	return MakeUnique<FCPStaticPool>(Owner, DebugName, Cast<UStaticMesh>(MeshAsset), OriginCm);
}
