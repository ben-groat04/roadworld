#pragma once

// UCPOverlayComponent: draws the road tool's feedback in the world, rebuilt on every hover (it is not tiled): the ghost
// ribbon (the type's TOTAL width, one per carriageway; red only when the preview has an error, amber advisories do not
// recolour it), the snap ring in its three colours (an annulus, as the prototype's RingGeometry), the three kinds of dashed
// guide, the dots of the placed points, and the colour-mode road strips (curvature / gradient, one vertex colour per centreline
// sample). Colours and pixel sizes come from the theme sim_core publishes (CPToolUi::Theme); ring and dot sizes are constant on
// screen: they are scaled by the metres-per-pixel the preview carries. Meshes go through ICPTileMesh; the rest are batched lines
// and points. It takes a preview from the World module and draws it; it must not know about input, the tool state machine or the sim.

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
	/** Hides the preview. (The colour-mode strips stay: they are not part of the tool's hover.) */
	void Clear();
	/** The colour-mode road strips; an empty array removes them. */
	void SetHeat(const TArray<FCPUEHeatStrip>& Strips, const TArray<FCPUEHeatPoly>* Polys = nullptr);

	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	/** For tests: what the last preview drew. Ghost vertices (0 = no ghost), whether it used the error (red) material, and whether the ghost material tests depth (it must not: the ghost shows through hills). */
	int32 GetGhostVertexCount() const { return GhostVertices; }
	bool IsGhostRed() const { return bGhostRed; }
	/** For tests: the ghost ribbon's vertices in world space (UE cm), to compare with the terrain (a bridge ghost is above it, a tunnel ghost below it). */
	const TArray<FVector>& GetGhostWorldVertices() const { return GhostWorld; }
	/** For tests: the placed-point dots of the last preview: how many, polygon sides per dot, and the smallest and largest rim radius (cm). A round disc has many sides and equal radii; a square sprite has 4 sides. */
	int32 GetDotCount() const { return DotCount; }
	int32 GetDotSides() const { return DotSidesDrawn; }
	void GetDotRadiusRangeCm(double& OutMin, double& OutMax) const { OutMin = DotMinRadiusCm; OutMax = DotMaxRadiusCm; }
	/** True when both ghost materials exist and have depth test disabled; false when a material is missing or tests depth. */
	bool GhostDepthTestOff() const;

private:
	void EnsureObjects();
	void DrawRibbon(const FCPUEToolPreview& Preview);
	void DrawMarks(const FCPUEToolPreview& Preview);
	/** Edit mode: the hovered and selected road lines and the handles (round discs, constant size on screen). */
	void DrawEditMarks(const FCPUEToolPreview& Preview);
	UMaterialInstanceDynamic* RingMaterial(uint32 Rgb);

	UPROPERTY(Transient) TObjectPtr<ULineBatchComponent> Lines;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostNormal;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostError;
	UPROPERTY(Transient) TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> RingMaterials;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> RingBase;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> HeatMaterial;
	TUniquePtr<ICPTileMesh> Ribbon;
	TUniquePtr<ICPTileMesh> Marks;     // the snap ring
	TUniquePtr<ICPTileMesh> Dots;      // the placed points, round
	TUniquePtr<ICPTileMesh> Heat;      // colour-mode strips, one section per road
	int32 HeatSections = 0;
	bool bObjectsReady = false;
	int32 GhostVertices = 0;
	bool bGhostRed = false;
	TArray<FVector> GhostWorld;
	int32 DotCount = 0, DotSidesDrawn = 0;
	double DotMinRadiusCm = 0, DotMaxRadiusCm = 0;
};
