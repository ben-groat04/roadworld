#pragma once

// UCPToolManager: owns the player tools and routes input to the active one. It binds the tool Enhanced Input actions,
// turns the cursor into a pointer ray every tick (with the pixel scale at the ground hit and the hit on a road surface),
// tells a click from a drag and a double click (left click places, right CLICK finishes, right DRAG is the camera's),
// forwards keys, handles undo / redo (Ctrl+Z, Ctrl+Y / Ctrl+Shift+Z) through the world subsystem, and pushes the active
// tool's feedback to the overlay (render) and the tool screen furniture (HUD, profile, tuning, help, frame stats, colour
// modes). The player controller holds one of these and calls three hooks (Begin, Tick, and Create from
// SetupInputComponent). It must not contain road rules (tools forward to the sim) nor camera maths.

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "CPToolUi.h"
#include "Tools/CPClickGesture.h"
#include "Tools/CPInspectScene.h"
#include "Tools/CPTool.h"

#include "CPToolManager.generated.h"

class APlayerController;
class UCPEditTool;
class UCPRoadDrawTool;
class UCPToolActions;
class UCPToolHudWidget;
class UEnhancedInputComponent;

UCLASS()
class UCPToolManager : public UObject
{
	GENERATED_BODY()

public:
	/** Builds the manager for a controller and binds its tool actions to the controller's input component. */
	static UCPToolManager* Create(APlayerController* Controller, UEnhancedInputComponent* Input);

	/** Controller BeginPlay (local player): mapping context, HUD, first tool. */
	void Begin();
	/** Controller PlayerTick: hover, overlay and HUD refresh. */
	void Tick(float DeltaTime);

	UCPTool* GetActiveTool() const { return ActiveTool; }
	UCPToolHudWidget* GetHud() const { return Hud; }
	/** The tool HUD text currently shown (for the playtest and logs). */
	FString GetHudText() const;

	/** Plain entry points (the input bindings call these; the playtest and tests may too). */
	void DoUndo();
	void DoRedo();
	/** Tab: switches between the road tool and the edit tool. */
	void ToggleEditMode();
	bool IsEditMode() const;
	/** C: plain / curvature / gradient road colours. */
	void CycleColour();
	ECPColourMode GetColourMode() const;
	/** F: the frame-stats panel (also shows the M1 cursor readout). */
	void SetPerfShown(bool bShown);
	/** The frame stats text as the panel shows it (for logs). */
	FString GetPerfText() const { return PerfText; }
	/** Inspect: loads a sim_core scene JSON (roads and lane connectors drawn as strips, the camera framed on it). */
	bool LoadScene(const FString& Path);
	/** Inspect: removes the scene again. */
	void ClearScene();
	/** Inspect: the lane connector overlay (J). */
	void ToggleConnectors();
	bool HasScene() const { return Scene.IsValid(); }
	bool AreConnectorsOn() const { return bConnectorsOn; }
	/** The inspect bar text as shown (for logs). */
	FString GetInspectText() const { return InspectText; }
	/** The inspect bar's button: opens a file dialog in the editor build. */
	void BrowseScene();
	/** A tuning slider moved: applies the tool-side value now and schedules the regrade (120 ms; 150 ms for the water level). */
	void SetTuningValue(int32 Index, double Value);

private:
	void BindInput(UEnhancedInputComponent* Input);
	void OnPrimary(bool bPressed);
	void OnSecondary(bool bPressed);
	void OnKeyAction(FKey Key);
	void SetActiveTool(UCPTool* Tool);

	FCPToolContext MakeContext(bool bWithPicks = true) const;
	bool PointerPx(FVector2D& Out) const;
	void ShowStatus(const FString& Text);
	bool PointerOverUi() const;
	void RefreshHeat(const FCPToolContext& Context);
	void RefreshTuning(const FCPToolContext& Context);
	void UpdateInspectText();
	void UpdatePerf(const FCPToolContext& Context, float DeltaTime);
	/** The profile panel takes the bottom of the window and the 3D view shrinks to the rest, as the prototype's canvas does. */
	void SyncViewportInset();

	UPROPERTY(Transient) TObjectPtr<APlayerController> Controller;
	UPROPERTY(Transient) TObjectPtr<UCPToolActions> Actions;
	UPROPERTY(Transient) TObjectPtr<UCPRoadDrawTool> RoadDraw;
	UPROPERTY(Transient) TObjectPtr<UCPEditTool> Edit;
	UPROPERTY(Transient) TObjectPtr<UCPTool> ActiveTool;
	UPROPERTY(Transient) TObjectPtr<UCPToolHudWidget> Hud;

	FCPClickGesture PrimaryGesture, SecondaryGesture;
	bool bPrimaryCaptured = false;      // the active tool took the press (a handle drag): the release goes to OnPrimaryUp
	double LastClickTime = -100.0;
	FVector2D LastClickPx = FVector2D::ZeroVector;

	// Hover is recomputed only when one of these changed since the last tick (a still pointer costs nothing).
	struct FHoverSignature
	{
		FVector2D Pointer = FVector2D(-1, -1);
		FVector CameraLocation = FVector::ZeroVector;
		FRotator CameraRotation = FRotator::ZeroRotator;
		int32 ToolRevision = -1;
		uint64 WorldVersion = 0;
		bool bSnapOff = false;
		int32 Extra = 0;                // colour mode and the like
		bool operator==(const FHoverSignature& O) const
		{
			return Pointer == O.Pointer && CameraLocation == O.CameraLocation && CameraRotation == O.CameraRotation && ToolRevision == O.ToolRevision && WorldVersion == O.WorldVersion && bSnapOff == O.bSnapOff && Extra == O.Extra;
		}
	};
	FHoverSignature LastSignature;
	FString StatusText;                 // undo / redo outcome, shown for a few seconds
	double StatusExpires = 0.0;
	bool bBegun = false;

	// colour modes
	ECPColourMode HeatMode = ECPColourMode::Plain;
	uint64 HeatVersion = ~0ull;
	// inspect scene
	TSharedPtr<FCPInspectScene> Scene;
	bool bConnectorsOn = true;
	bool bHeatDirty = false;
	FString InspectText;
	// tuning debounce
	double TuneApplyAt = -1.0;
	// frame stats
	FString PerfText;
	double PerfNextUpdate = 0.0;
	double SmoothedMs = 16.7;
	double HoverMs = 0.0, PickMs = 0.0, OverlayMs = 0.0;
	float ViewInset = -1.f;             // the bottom fraction of the window given to the profile panel
};
