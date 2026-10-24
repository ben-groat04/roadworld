#pragma once

// UCPWorldSubsystem: owns the simulation world (FCPSimWorld) for one UWorld and is the ONLY adapter between Unreal
// types and the sim: it turns Unreal-frame rays and points into sim queries through CPFrame.h and back. It exists
// only in worlds on a City Painter map (UCPSettings::MapPathPrefix). It also owns edits: Submit / Undo / Redo run through
// the sim world (command stack + world cache) and are announced to listeners (OnTilesChanged) with the tiles that
// changed; the road tool session is reached through GetToolSession(). Later a worker will run the cache update.
// It must not know about meshes, materials, actors, input or UI.

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "CPSimWorld.h"
#include "CPToolBridge.h"

#include "CPWorldSubsystem.generated.h"

/** Result of a ground pick, in Unreal's frame (location, centimetres) plus the sim values a HUD wants. */
struct FCPUEGroundPick
{
	FVector LocationCm = FVector::ZeroVector;
	double SimX = 0, SimY = 0;     // metres east / north of the sim origin
	double HeightM = 0;
	double SlopeRiseRun = 0;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FCPOnTilesChanged, const FCPChangeSet&);

UCLASS()
class CITYPAINTERWORLD_API UCPWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	UCPWorldSubsystem();
	~UCPWorldSubsystem();

	// UWorldSubsystem
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableInEditor() const override { return true; }

	/** The simulation, or null when it failed to start (see the log). */
	FCPSimWorld* GetSim() const { return Sim.Get(); }

	/** Picks the terrain along a ray given in Unreal's frame (centimetres). Analytic, no collision. */
	bool PickGroundUE(const FVector& OriginCm, const FVector& DirectionUE, FCPUEGroundPick& Out) const;

	/** Terrain height in Unreal centimetres below/above an Unreal-frame position (X, Y in cm). 0 without a sim. */
	double GroundZCm(double XCm, double YCm) const;

	/** Terrain height in metres at a sim position (x east, y north). For editor scripts and tests; 0 without a sim. */
	UFUNCTION(BlueprintCallable, Category = "CityPainter", meta = (WorldContext = "WorldContextObject"))
	static double GetTerrainHeightM(const UObject* WorldContextObject, double SimX, double SimY);

	// ---- edits (M2) ----
	/** Executes a command from the tool session (one undo step), updates the world and broadcasts OnTilesChanged. */
	FCPEditResult Submit(FCPCommandHandle Command);
	FCPEditResult Undo();
	FCPEditResult Redo();
	/** The road tool session, or null when roads are unavailable. */
	FCPToolSession* GetToolSession() const { return Sim ? Sim->ToolSession() : nullptr; }
	FCPEditSession* GetEditSession() const { return Sim ? Sim->EditSession() : nullptr; }
	/** Fired after every edit that changed exported tiles; the change set is valid during the call. */
	FCPOnTilesChanged& OnTilesChanged() { return TilesChanged; }

	// ---- tool screen furniture (M3) ----
	/** Nearest hit of a ray (Unreal frame) with a road surface that stands more than 1 m above the ground (a bridge deck); false when none. */
	bool PickRoadSurfaceUE(const FVector& OriginCm, const FVector& DirectionUE, double MaxDistanceM, FVector& OutCm) const;
	/** Applies the tuning panel's region-side values to the graph (every edge refits) and broadcasts the changed tiles. */
	FCPEditResult ApplyRegionTuning();
	/** Colour-mode strips (curvature / gradient) in Unreal's frame; empty for plain. */
	TArray<FCPUEHeatStrip> HeatStripsUE(ECPColourMode Mode) const;

	/** Terrain extent in Unreal centimetres (X north, Y east); an invalid box without a sim. */
	FBox2D WorldBoundsCm() const;

private:
	/** Logs the result of an edit and broadcasts its tiles. */
	FCPEditResult Publish(const TCHAR* What, FCPEditResult Result);

	TUniquePtr<FCPSimWorld> Sim;
	FCPOnTilesChanged TilesChanged;
};
