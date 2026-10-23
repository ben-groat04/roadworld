#pragma once

// UCPOverlayComponent: draws the road tool's feedback in the world, rebuilt on every hover (it is not tiled): the ghost
// ribbon (white; red only when the preview has an error, amber advisories do not recolour it), the snap ring in its
// three colours, the three kinds of dashed guide, the dots of the placed points and the finish marker. Sizes of the
// ring, dots and finish marker are constant on screen: they are scaled by the metres-per-pixel the preview carries.
// The ribbon is a mesh (through ICPTileMesh); the rest are batched lines and points. It takes a preview from the World
// module and draws it; it must not know about input, the tool state machine or the sim.

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"

#include "CPToolBridge.h"
#include "ICPTileMesh.h"

#include "CPOverlayComponent.generated.h"

class ULineBatchComponent;
class UMaterialInstanceDynamic;

UCLASS()
class CITYPAINTERRENDER_API UCPOverlayComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UCPOverlayComponent();

	/** Redraws everything for this preview (and hides everything when it has no pick). */
	void SetPreview(const FCPUEToolPreview& Preview);
	/** Hides everything. */
	void Clear();

	/** For tests: what the last preview drew. Ghost vertices (0 = no ghost), whether it used the error (red) material, and whether the ghost material tests depth (it must not: the ghost shows through hills). */
	int32 GetGhostVertexCount() const { return GhostVertices; }
	bool IsGhostRed() const { return bGhostRed; }
	/** For tests: the ghost ribbon's vertices in world space (UE cm), to compare with the terrain (a bridge ghost is above it, a tunnel ghost below it). */
	const TArray<FVector>& GetGhostWorldVertices() const { return GhostWorld; }
	/** True when both ghost materials exist and have depth test disabled; false when a material is missing or tests depth. */
	bool GhostDepthTestOff() const;

	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	void EnsureObjects();
	void DrawRibbon(const FCPUEToolPreview& Preview);
	void DrawMarks(const FCPUEToolPreview& Preview);

	UPROPERTY(Transient) TObjectPtr<ULineBatchComponent> Lines;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostNormal;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostError;
	TUniquePtr<ICPTileMesh> Ribbon;
	bool bObjectsReady = false;
	int32 GhostVertices = 0;
	bool bGhostRed = false;
	TArray<FVector> GhostWorld;
};
