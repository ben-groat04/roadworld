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
	/** Fired after every edit that changed exported tiles; the change set is valid during the call. */
	FCPOnTilesChanged& OnTilesChanged() { return TilesChanged; }

	// ---- ground regrade worker (m2fix5a) ----
	/** True when every edit's graded ground has been delivered to the listeners (the worker is idle and nothing waits to be applied). */
	bool IsGroundIdle() const { return !Sim || Sim->GroundIdle(); }
	/** Per-edit regrade timings, oldest first, since the session began: game-thread plan + apply and worker times, and the wall time to ready. */
	const TArray<FCPGroundTimingRecord>& GroundTimings() const { return TimingHistory; }
	/** The game-thread wall time of every successful edit so far (command, cache update, ground plan), oldest first; aligned with GroundTimings(). */
	const TArray<double>& EditUpdateMs() const { return EditMs; }   // edit call minus the world_cover layer (the ground and road share, what this system owns)
	const TArray<double>& EditTotalMs() const { return EditTotal; }   // the whole edit call
	const TArray<double>& EditCoverMs() const { return EditCover; }
	/** The longest single Tick's ground apply (meshing and putting tiles in place) so far, milliseconds: the frame cost of the swap-in. */
	double MaxTickApplyMs() const { return MaxTickApply; }
	/** Frames since the session began in which a Tick's apply exceeded 33 ms. */
	int32 TickApplyOver33() const { return TickOver33; }

	/** Terrain extent in Unreal centimetres (X north, Y east); an invalid box without a sim. */
	FBox2D WorldBoundsCm() const;

private:
	/** Logs the result of an edit and broadcasts its tiles. */
	FCPEditResult Publish(const TCHAR* What, FCPEditResult Result);

	void CollectTimings();

	TUniquePtr<FCPSimWorld> Sim;
	TArray<FCPGroundTimingRecord> TimingHistory;
	TArray<double> EditMs;
	TArray<double> EditTotal;
	TArray<double> EditCover;
	double MaxTickApply = 0;
	int32 TickOver33 = 0;
	FCPOnTilesChanged TilesChanged;
};
