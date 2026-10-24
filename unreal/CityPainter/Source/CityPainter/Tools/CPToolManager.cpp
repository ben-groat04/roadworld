#include "Tools/CPToolManager.h"
#include <cctype>

#include "CPCameraPawn.h"
#include "Tools/CPEditTool.h"
#include "Tools/CPRoadDrawTool.h"
#include "Tools/CPToolActions.h"
#include "Tools/CPToolHudWidget.h"

#include "CPOverlayComponent.h"
#include "CPPlayerController.h"
#include "CPRenderSubsystem.h"
#include "CPSettings.h"
#include "CPSimWorld.h"
#include "CPToolSession.h"
#include "CPWorldSubsystem.h"
#include "CityPainterLog.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#endif
#include "RHI.h"
#include "RHIStats.h"

namespace
{
constexpr double StatusSeconds = 3.0;
constexpr double DoubleClickSeconds = 0.35;    // two primary clicks this close (and within the click travel) are a double click
constexpr float ProfileFraction = 220.f / 900.f;   // the prototype's profile panel: 220 px of a 900 px window
constexpr double TuneRegradeDelayS = 0.12;     // the prototype's refit delay after a slider moves
constexpr double TuneWaterDelayS = 0.15;       // and for the water level
}

UCPToolManager* UCPToolManager::Create(APlayerController* Controller, UEnhancedInputComponent* Input)
{
	UCPToolManager* M = NewObject<UCPToolManager>(Controller);
	M->Controller = Controller;
	M->Actions = NewObject<UCPToolActions>(M);
	M->Actions->Build();
	M->RoadDraw = NewObject<UCPRoadDrawTool>(M);
	M->Edit = NewObject<UCPEditTool>(M);
	M->BindInput(Input);
	return M;
}

void UCPToolManager::BindInput(UEnhancedInputComponent* Input)
{
	// Buttons: pressed and released (a click is decided on release, see FCPClickGesture).
	Input->BindAction(Actions->Primary, ETriggerEvent::Started, this, &UCPToolManager::OnPrimary, true);
	Input->BindAction(Actions->Primary, ETriggerEvent::Completed, this, &UCPToolManager::OnPrimary, false);
	Input->BindAction(Actions->Secondary, ETriggerEvent::Started, this, &UCPToolManager::OnSecondary, true);
	Input->BindAction(Actions->Secondary, ETriggerEvent::Completed, this, &UCPToolManager::OnSecondary, false);
	// Keys: one event per press.
	for (int32 I = 0; I < Actions->KeyActions.Num(); ++I)
	{
		Input->BindAction(Actions->KeyActions[I], ETriggerEvent::Started, this, &UCPToolManager::OnKeyAction, Actions->Keys[I]);
	}
}

void UCPToolManager::Begin()
{
	if (bBegun || !Controller)
	{
		return;
	}
	bBegun = true;
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(Actions->Context, 1);
	}
	else
	{
		UE_LOG(LogCPGame, Error, TEXT("No Enhanced Input subsystem: the road tool has no input"));
	}
	Hud = CreateWidget<UCPToolHudWidget>(Controller, UCPToolHudWidget::StaticClass());
	if (Hud)
	{
		Hud->AddToViewport(1);
		Hud->OnTuningChanged = [this](int32 Index, double Value) { SetTuningValue(Index, Value); };
		Hud->OnLoadScene = [this] { BrowseScene(); };
		InspectText = UTF8_TO_TCHAR(CPToolUi::InspectIdleText().c_str());
		Hud->SetInspectText(InspectText);
		// The help rows name the first four palette types (keys 1 to 4), as the prototype's table does.
		std::vector<std::string> Names;
		if (const UWorld* World = Controller->GetWorld())
		{
			if (const UCPWorldSubsystem* Sub = World->GetSubsystem<UCPWorldSubsystem>())
			{
				if (const FCPSimWorld* Sim = Sub->GetSim())
				{
					const std::vector<FCPRoadTypeInfo> Types = Sim->RoadTypes();
					for (const FString& Id : GetDefault<UCPSettings>()->RoadTypePalette)
					{
						for (const FCPRoadTypeInfo& T : Types)
						{
							if (T.Id == TCHAR_TO_UTF8(*Id))
							{
								// Help wording as the prototype: the part of the name before " / ", "street" dropped, dual types read "Dual carriageway".
								std::string Short = T.Name.substr(0, T.Name.find(" / "));
								const size_t StreetAt = Short.rfind(" street");
								if (StreetAt != std::string::npos) { Short.erase(StreetAt); }
								// A dual type named "A road / dual carriageway" reads "Dual carriageway"; a dual type with its own name ("Motorway") keeps it (prototype key 4).
								const size_t SlashAt = T.Name.find(" / ");
								if (T.bDual && SlashAt != std::string::npos)
								{
									std::string After = T.Name.substr(SlashAt + 3);
									if (!After.empty()) { After[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(After[0]))); }
									Short = After;
								}
								Names.push_back(Short);
							}
						}
					}
				}
			}
		}
		Hud->SetHelp(CPToolUi::Help(Names));
	}
	SetPerfShown(false);
	SetActiveTool(RoadDraw);
}

void UCPToolManager::SetActiveTool(UCPTool* Tool)
{
	const FCPToolContext Context = MakeContext();
	if (ActiveTool)
	{
		ActiveTool->OnDeactivated(Context);
	}
	ActiveTool = Tool;
	LastSignature = FHoverSignature();
	if (ActiveTool)
	{
		ActiveTool->OnActivated(Context);
	}
}

bool UCPToolManager::PointerPx(FVector2D& Out) const
{
	double X = 0, Y = 0;
	if (!Controller || !Controller->GetMousePosition(X, Y))
	{
		return false;
	}
	Out = FVector2D(X, Y);
	return true;
}

FCPToolContext UCPToolManager::MakeContext(bool bWithPicks) const
{
	FCPToolContext C;
	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	if (!World)
	{
		return C;
	}
	C.World = World->GetSubsystem<UCPWorldSubsystem>();
	C.TimeSeconds = World->GetTimeSeconds();
	C.bSnapOff = Controller->IsInputKeyDown(EKeys::LeftShift) || Controller->IsInputKeyDown(EKeys::RightShift);
	FVector2D Pointer;
	FVector Origin, Direction, Origin2, Direction2;
	if (PointerPx(Pointer) && Controller->DeprojectScreenPositionToWorld(static_cast<float>(Pointer.X), static_cast<float>(Pointer.Y), Origin, Direction)
		&& Controller->DeprojectScreenPositionToWorld(static_cast<float>(Pointer.X + 1.0), static_cast<float>(Pointer.Y), Origin2, Direction2))
	{
		// Ground metres per screen pixel per metre of distance = the angle one pixel spans (small angle), the same scale
		// the sim multiplies by the hit distance for its snap radii.
		const double Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Direction.GetSafeNormal(), Direction2.GetSafeNormal()), -1.0, 1.0));
		if (Angle > 0.0)
		{
			C.bHasRay = true;
			C.RayOriginCm = Origin;
			C.RayDirectionUE = Direction;
			C.MetresPerPixelPerMetre = Angle;
			if (bWithPicks && C.World)
			{
				// The pixel scale at the ground hit, and the hit on a road surface standing above the ground (a bridge deck), for every ray.
				FCPUEGroundPick Ground;
				if (C.World->PickGroundUE(Origin, Direction, Ground))
				{
					const double DistM = FVector::Dist(Origin, Ground.LocationCm) / 100.0;
					C.MetresPerPixel = Angle * DistM;
					C.bHasSurfaceHit = C.World->PickRoadSurfaceUE(Origin, Direction, DistM, C.SurfaceHitCm);
				}
			}
		}
	}
	return C;
}

bool UCPToolManager::PointerOverUi() const
{
	FVector2D P;
	return Hud && PointerPx(P) && Hud->IsPointOverUi(P);
}

ECPColourMode UCPToolManager::GetColourMode() const
{
	const UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	const UCPWorldSubsystem* Sub = World ? World->GetSubsystem<UCPWorldSubsystem>() : nullptr;
	const FCPToolSession* S = Sub ? Sub->GetToolSession() : nullptr;
	return S ? S->ColourMode() : ECPColourMode::Plain;
}

void UCPToolManager::CycleColour()
{
	const FCPToolContext Context = MakeContext(false);
	if (FCPToolSession* S = Context.World ? Context.World->GetToolSession() : nullptr)
	{
		S->CycleColourMode();
		LastSignature = FHoverSignature();   // the header says "colour: ..."
	}
}

void UCPToolManager::SetPerfShown(bool bShown)
{
	if (Hud)
	{
		Hud->SetPerfShown(bShown);
	}
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(Controller))
	{
		PC->SetReadoutVisible(bShown);   // the M1 cursor readout belongs to the frame stats panel
	}
}

void UCPToolManager::SetTuningValue(int32 Index, double Value)
{
	const FCPToolContext Context = MakeContext(false);
	FCPSimWorld* Sim = Context.World ? Context.World->GetSim() : nullptr;
	if (!Sim)
	{
		return;
	}
	bool bRegrade = false;
	if (!Sim->SetTuningValue(Index, Value, bRegrade))
	{
		return;
	}
	if (bRegrade)
	{
		const std::vector<FCPTuningField> Fields = Sim->TuningFields();
		const bool bWater = Index >= 0 && Index < static_cast<int32>(Fields.size()) && Fields[Index].Key == "water_level";
		TuneApplyAt = Context.TimeSeconds + (bWater ? TuneWaterDelayS : TuneRegradeDelayS);   // restarts while the slider is still moving
	}
	LastSignature = FHoverSignature();
}

void UCPToolManager::RefreshTuning(const FCPToolContext& Context)
{
	if (Hud && Context.World && Context.World->GetSim())
	{
		Hud->SetTuning(Context.World->GetSim()->TuningFields());
	}
}

void UCPToolManager::UpdateInspectText()
{
	if (Scene.IsValid())
	{
		InspectText = UTF8_TO_TCHAR(CPToolUi::InspectStatusText(TCHAR_TO_UTF8(*Scene->FileName), Scene->Roads, Scene->Junctions, Scene->BridgeSamples, Scene->TunnelSamples, Scene->Connectors, Scene->DisabledConnectors, bConnectorsOn).c_str());
	}
	else
	{
		InspectText = UTF8_TO_TCHAR(CPToolUi::InspectIdleText().c_str());
	}
	if (Hud)
	{
		Hud->SetInspectText(InspectText);
	}
}

bool UCPToolManager::LoadScene(const FString& Path)
{
	const FCPToolContext Context = MakeContext(false);
	if (!Context.World || !Context.World->GetSim())
	{
		return false;
	}
	TSharedPtr<FCPInspectScene> Loaded = MakeShared<FCPInspectScene>();
	FString Error;
	if (!CPInspectScene::Load(Path, *Context.World, *Loaded, Error))
	{
		InspectText = Error;
		if (Hud)
		{
			Hud->SetInspectText(InspectText);
		}
		UE_LOG(LogCPGame, Warning, TEXT("Scene load failed: %s"), *Error);
		return false;
	}
	Scene = Loaded;
	bHeatDirty = true;
	UpdateInspectText();
	if (ACPCameraPawn* Pawn = Cast<ACPCameraPawn>(Controller ? Controller->GetPawn() : nullptr))
	{
		Pawn->SetView(Scene->CentreCm, FMath::Max(120.0, Scene->ExtentM * 0.6), 0.45, 1.0);   // the prototype's inspect framing
	}
	UE_LOG(LogCPGame, Display, TEXT("Scene loaded: %s"), *InspectText);
	return true;
}

void UCPToolManager::ClearScene()
{
	Scene.Reset();
	bHeatDirty = true;
	bConnectorsOn = true;
	UpdateInspectText();
}

void UCPToolManager::ToggleConnectors()
{
	if (!Scene.IsValid())
	{
		ShowStatus(TEXT("Connectors: no scene is loaded"));
		return;
	}
	bConnectorsOn = !bConnectorsOn;
	bHeatDirty = true;
	UpdateInspectText();
}

void UCPToolManager::BrowseScene()
{
#if WITH_EDITOR
	if (IDesktopPlatform* Platform = FDesktopPlatformModule::Get())
	{
		TArray<FString> Files;
		const FString Dir = FPaths::ProjectDir();
		if (Platform->OpenFileDialog(nullptr, TEXT("Load scene JSON"), Dir, TEXT(""), TEXT("Scene JSON|*.json"), 0, Files) && Files.Num() > 0)
		{
			LoadScene(Files[0]);
		}
		return;
	}
#endif
	ShowStatus(TEXT("Use the console command CPLoadScene <path> in this build"));
}

void UCPToolManager::RefreshHeat(const FCPToolContext& Context)
{
	const UCPRenderSubsystem* Render = Context.World ? Context.World->GetWorld()->GetSubsystem<UCPRenderSubsystem>() : nullptr;
	UCPOverlayComponent* Overlay = Render ? Render->GetOverlay() : nullptr;
	if (!Overlay || !Context.World->GetSim())
	{
		return;
	}
	const ECPColourMode Mode = GetColourMode();
	const uint64 Version = Context.World->GetSim()->WorldVersion();
	if (!bHeatDirty && Mode == HeatMode && (Mode == ECPColourMode::Plain || Version == HeatVersion))
	{
		return;
	}
	bHeatDirty = false;
	HeatMode = Mode;
	HeatVersion = Version;
	TArray<FCPUEHeatStrip> Strips = Mode == ECPColourMode::Plain ? TArray<FCPUEHeatStrip>() : Context.World->HeatStripsUE(Mode);
	if (Scene.IsValid())
	{
		Strips.Append(Scene->RoadStrips);
		if (bConnectorsOn)
		{
			Strips.Append(Scene->ConnectorStrips);
		}
	}
	Overlay->SetHeat(Strips, Scene.IsValid() ? &Scene->JunctionPolys : nullptr);
}

void UCPToolManager::UpdatePerf(const FCPToolContext& Context, float DeltaTime)
{
	if (DeltaTime > 0.f)
	{
		SmoothedMs += (DeltaTime * 1000.0 - SmoothedMs) * 0.1;
	}
	if (!Hud || !Hud->IsPerfShown() || Context.TimeSeconds < PerfNextUpdate)
	{
		return;
	}
	PerfNextUpdate = Context.TimeSeconds + 0.5;
	FVector2D Size = FVector2D::ZeroVector;
	if (Controller)
	{
		int32 W = 0, H = 0;
		Controller->GetViewportSize(W, H);
		Size = FVector2D(W, H);
	}
	// Built by the host from engine counters: the prototype's JS cost buckets map to the host's own (pick, hover, overlay).
	PerfText = FString::Printf(TEXT("%.1f ms/frame (%.0f fps)\nGPU: %s\nhost %.2f ms/frame: pick %.2f hover %.2f overlay %.2f\ncalls %d  tris %dk\npx %dx%d"),
		SmoothedMs, SmoothedMs > 0.0 ? 1000.0 / SmoothedMs : 0.0, *GRHIAdapterName, PickMs + HoverMs + OverlayMs, PickMs, HoverMs, OverlayMs,
		GNumDrawCallsRHI[0], GNumPrimitivesDrawnRHI[0] / 1000, static_cast<int32>(Size.X), static_cast<int32>(Size.Y));
	Hud->SetPerfText(PerfText);
}

void UCPToolManager::SyncViewportInset()
{
	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport || !Hud)
	{
		return;
	}
	const float Inset = Hud->IsProfileShown() ? ProfileFraction : 0.f;
	if (Inset == ViewInset)
	{
		return;
	}
	ViewInset = Inset;
	for (FSplitscreenData& Data : Viewport->SplitscreenInfo)
	{
		if (Data.PlayerData.Num() > 0)
		{
			Data.PlayerData[0].SizeY = 1.f - Inset;
			Data.PlayerData[0].OriginY = 0.f;
		}
	}
	Viewport->LayoutPlayers();
	LastSignature = FHoverSignature();
}

void UCPToolManager::Tick(float DeltaTime)
{
	if (!bBegun || !ActiveTool)
	{
		return;
	}
	const FCPToolContext Light = MakeContext(false);
	if (!Light.World)
	{
		return;
	}
	if (!StatusText.IsEmpty() && Light.TimeSeconds > StatusExpires)
	{
		StatusText.Reset();
	}
	SyncViewportInset();
	UpdatePerf(Light, DeltaTime);
	RefreshTuning(Light);
	if (TuneApplyAt >= 0.0 && Light.TimeSeconds >= TuneApplyAt)
	{
		TuneApplyAt = -1.0;
		Light.World->ApplyRegionTuning();   // every edge refits against the tuned region, tiles re-export
		LastSignature = FHoverSignature();
	}
	RefreshHeat(Light);

	FHoverSignature Signature;
	PointerPx(Signature.Pointer);
	if (Controller->PlayerCameraManager)
	{
		Signature.CameraLocation = Controller->PlayerCameraManager->GetCameraLocation();
		Signature.CameraRotation = Controller->PlayerCameraManager->GetCameraRotation();
	}
	Signature.ToolRevision = ActiveTool->GetRevision();
	Signature.WorldVersion = Light.World->GetSim() ? Light.World->GetSim()->WorldVersion() : 0;
	Signature.bSnapOff = Light.bSnapOff;
	Signature.Extra = static_cast<int32>(GetColourMode());
	// While a timed message is on screen, re-evaluate a few times a second so it disappears on time.
	const bool bTimed = !ActiveTool->GetFeedback().RefusalText.IsEmpty() || !StatusText.IsEmpty();
	Signature.ToolRevision += bTimed ? static_cast<int32>(Light.TimeSeconds * 4.0) * 1000003 : 0;
	if (Signature == LastSignature)
	{
		return;
	}
	LastSignature = Signature;

	const double T0 = FPlatformTime::Seconds();
	const FCPToolContext Context = MakeContext(true);
	const double T1 = FPlatformTime::Seconds();
	ActiveTool->OnHover(Context);
	const double T2 = FPlatformTime::Seconds();
	PickMs = (T1 - T0) * 1000.0;
	HoverMs = (T2 - T1) * 1000.0;
	const FCPToolFeedback& Feedback = ActiveTool->GetFeedback();

	if (const UCPRenderSubsystem* Render = Context.World->GetWorld()->GetSubsystem<UCPRenderSubsystem>())
	{
		if (UCPOverlayComponent* Overlay = Render->GetOverlay())
		{
			if (Feedback.bHasPreview)
			{
				Overlay->SetPreview(Feedback.Preview);
			}
			else
			{
				Overlay->Clear();
			}
		}
	}
	OverlayMs = (FPlatformTime::Seconds() - T2) * 1000.0;
	if (Hud)
	{
		std::vector<FCPHudLine> Lines = Feedback.Preview.HudLines;
		// A refusal the tool holds (a failed submit, a key with no road type) joins the HUD as a red line, unless the sim's own lines already say it.
		if (!Feedback.RefusalText.IsEmpty())
		{
			const std::string Text = TCHAR_TO_UTF8(*Feedback.RefusalText);
			bool bShown = false;
			for (const FCPHudLine& L : Lines)
			{
				bShown = bShown || L.Text().find(Text) != std::string::npos;
			}
			if (!bShown)
			{
				Lines.push_back(CPToolUi::ErrorLine(Text));
			}
		}
		if (!StatusText.IsEmpty())
		{
			FCPHudLine L;
			L.Runs.push_back({std::string(TCHAR_TO_UTF8(*StatusText)), false, ECPHudTone::Normal});
			Lines.push_back(std::move(L));
		}
		Hud->SetHud(Lines);
		Hud->SetProfile(Feedback.Preview.Profile);
	}
}

void UCPToolManager::OnPrimary(bool bPressed)
{
	FVector2D P;
	if (!PointerPx(P))
	{
		return;
	}
	if (bPressed)
	{
		if (PointerOverUi())
		{
			PrimaryGesture.Reset();   // a panel took it
			return;
		}
		if (ActiveTool && ActiveTool->OnPrimaryDown(MakeContext()))
		{
			PrimaryGesture.Reset();
			bPrimaryCaptured = true;   // a handle drag: the release commits it
			LastSignature = FHoverSignature();
			return;
		}
		PrimaryGesture.Press(P);
	}
	else if (bPrimaryCaptured)
	{
		bPrimaryCaptured = false;
		if (ActiveTool)
		{
			ActiveTool->OnPrimaryUp(MakeContext());
		}
		LastSignature = FHoverSignature();
	}
	else if (PrimaryGesture.Release(P) && ActiveTool)
	{
		const FCPToolContext Context = MakeContext();
		if (Context.TimeSeconds - LastClickTime <= DoubleClickSeconds && FVector2D::Distance(P, LastClickPx) <= FCPClickGesture::DefaultMaxTravelPx)
		{
			LastClickTime = -100.0;
			ActiveTool->OnDoubleClick(Context);   // the second click of a double click places nothing
		}
		else
		{
			LastClickTime = Context.TimeSeconds;
			LastClickPx = P;
			ActiveTool->OnClick(Context);
		}
	}
}

void UCPToolManager::OnSecondary(bool bPressed)
{
	FVector2D P;
	if (!PointerPx(P))
	{
		return;
	}
	if (bPressed)
	{
		if (PointerOverUi())
		{
			SecondaryGesture.Reset();
			return;
		}
		SecondaryGesture.Press(P);
	}
	else if (SecondaryGesture.Release(P) && ActiveTool)
	{
		ActiveTool->OnSecondaryClick(MakeContext());   // a drag already rotated the camera and is not a click
	}
}

void UCPToolManager::OnKeyAction(FKey Key)
{
	const bool bCtrl = Controller->IsInputKeyDown(EKeys::LeftControl) || Controller->IsInputKeyDown(EKeys::RightControl);
	const bool bShift = Controller->IsInputKeyDown(EKeys::LeftShift) || Controller->IsInputKeyDown(EKeys::RightShift);
	if (Key == EKeys::Z)
	{
		if (bCtrl)
		{
			bShift ? DoRedo() : DoUndo();   // Ctrl+Shift+Z redoes
		}
		return;
	}
	if (Key == EKeys::Y)
	{
		if (bCtrl)
		{
			DoRedo();
		}
		return;
	}
	if (bCtrl || !ActiveTool)
	{
		return;   // other Ctrl combinations are not ours
	}
	if (Key == EKeys::C)
	{
		CycleColour();
	}
	else if (Key == EKeys::P)
	{
		if (Hud)
		{
			Hud->ToggleProfile();
		}
	}
	else if (Key == EKeys::H)
	{
		if (Hud)
		{
			Hud->ToggleHelp();
		}
	}
	else if (Key == EKeys::F)
	{
		SetPerfShown(Hud ? !Hud->IsPerfShown() : false);
	}
	else if (Key == EKeys::J)
	{
		ToggleConnectors();
	}
	else if (Key == EKeys::Tab)
	{
		ToggleEditMode();
	}
	else if (Key == EKeys::Escape)
	{
		ActiveTool->OnCancel(MakeContext());
	}
	else
	{
		ActiveTool->OnKey(Key, MakeContext());
	}
}

bool UCPToolManager::IsEditMode() const
{
	return ActiveTool && ActiveTool == Edit;
}

void UCPToolManager::ToggleEditMode()
{
	SetActiveTool(IsEditMode() ? static_cast<UCPTool*>(RoadDraw) : static_cast<UCPTool*>(Edit));
	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	if (UCPRenderSubsystem* Render = World ? World->GetSubsystem<UCPRenderSubsystem>() : nullptr)
	{
		if (UCPOverlayComponent* Overlay = Render->GetOverlay())
		{
			Overlay->Clear();   // the other tool's preview is not ours
		}
	}
}

void UCPToolManager::DoUndo()
{
	const FCPToolContext Context = MakeContext(false);
	if (!Context.World)
	{
		return;
	}
	const FCPEditResult R = Context.World->Undo();
	ShowStatus(R.bOk ? TEXT("Undo") : TEXT("Nothing to undo"));
}

void UCPToolManager::DoRedo()
{
	const FCPToolContext Context = MakeContext(false);
	if (!Context.World)
	{
		return;
	}
	const FCPEditResult R = Context.World->Redo();
	ShowStatus(R.bOk ? TEXT("Redo") : TEXT("Nothing to redo"));
}

void UCPToolManager::ShowStatus(const FString& Text)
{
	StatusText = Text;
	StatusExpires = (Controller && Controller->GetWorld() ? Controller->GetWorld()->GetTimeSeconds() : 0.0) + StatusSeconds;
	LastSignature = FHoverSignature();   // redraw the HUD now
}

FString UCPToolManager::GetHudText() const
{
	return Hud ? Hud->GetShownText() : FString();
}
