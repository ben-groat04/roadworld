#include "CPPlayerController.h"

#include "CPCameraPawn.h"
#include "CPInputConfig.h"
#include "Tools/CPToolManager.h"
#include "Playtest/CPPlaytestDriver.h"
#include "CityPainterLog.h"

#include "Blueprint/UserWidget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputActionValue.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"
#include "Widgets/SWindow.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
constexpr double TwoPi = 6.283185307179586;
}

// One line with everything that decides whether GetMousePosition works (see UGameViewportClient::GetMousePosition: a mouse must be attached
// and the viewport's cached cursor must be >= 0) and who owns the OS foreground. Logged when the pointer state changes, for the mouse-loss hunt.
FString ACPPlayerController::DescribePointerState() const
{
	FString S;
	FSlateApplication& Slate = FSlateApplication::Get();
	const FVector2D Cursor = Slate.GetCursorPos();
	S += FString::Printf(TEXT("slate cursor=(%.0f,%.0f) mouseAttached=%d"), Cursor.X, Cursor.Y, Slate.IsMouseAttached() ? 1 : 0);
	if (const ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UGameViewportClient* VC = LP->ViewportClient)
		{
			if (FViewport* Vp = VC->Viewport)
			{
				S += FString::Printf(TEXT(" viewport mouse=(%d,%d) focus=%d capture=%d size=(%d,%d)"), Vp->GetMouseX(), Vp->GetMouseY(), Vp->HasFocus() ? 1 : 0, Vp->HasMouseCapture() ? 1 : 0, Vp->GetSizeXY().X, Vp->GetSizeXY().Y);
			}
			if (TSharedPtr<SWindow> W = VC->GetWindow())
			{
				const FVector2D Pos = W->GetPositionInScreen(), Size = W->GetSizeInScreen();
				S += FString::Printf(TEXT(" window=(%.0f,%.0f %.0fx%.0f) minimised=%d activeWindow=%d"), Pos.X, Pos.Y, Size.X, Size.Y, W->IsWindowMinimized() ? 1 : 0, W->HasFocusedDescendants() || W->IsActive() ? 1 : 0);
			}
		}
	}
	S += FString::Printf(TEXT(" slateActive=%d"), Slate.IsActive() ? 1 : 0);
#if PLATFORM_WINDOWS
	POINT Pt{};
	GetCursorPos(&Pt);
	S += FString::Printf(TEXT(" osCursor=(%ld,%ld) fgWindow=%p mousePresent=%d"), Pt.x, Pt.y, static_cast<void*>(GetForegroundWindow()), GetSystemMetrics(SM_MOUSEPRESENT));
#endif
	return S;
}

ACPPlayerController::ACPPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

ACPCameraPawn* ACPPlayerController::CameraPawn() const
{
	return Cast<ACPCameraPawn>(GetPawn());
}

void ACPPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);

	if (InputConfig)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InputConfig->Context, 0);
		}
	}
	Hud = CreateWidget<UCPHudWidget>(this, UCPHudWidget::StaticClass());
	if (Hud)
	{
		Hud->AddToViewport();
	}
	if (Tools)
	{
		Tools->Begin();   // M2 tools hook
	}
	UCPPlaytestDriver::MaybeStart(this);
}

void ACPPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputConfig = NewObject<UCPInputConfig>(this);
	InputConfig->Build();
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC)
	{
		UE_LOG(LogCPGame, Error, TEXT("Input component is not an EnhancedInputComponent; check DefaultInputComponentClass in DefaultInput.ini"));
		return;
	}
	EIC->BindAction(InputConfig->RotateHold, ETriggerEvent::Started, this, &ACPPlayerController::OnRotateHold);
	EIC->BindAction(InputConfig->RotateHold, ETriggerEvent::Completed, this, &ACPPlayerController::OnRotateHold);
	EIC->BindAction(InputConfig->RotateHold, ETriggerEvent::Canceled, this, &ACPPlayerController::OnRotateHold);
	EIC->BindAction(InputConfig->PanHold, ETriggerEvent::Started, this, &ACPPlayerController::OnPanHold);
	EIC->BindAction(InputConfig->PanHold, ETriggerEvent::Completed, this, &ACPPlayerController::OnPanHold);
	EIC->BindAction(InputConfig->PanHold, ETriggerEvent::Canceled, this, &ACPPlayerController::OnPanHold);
	EIC->BindAction(InputConfig->FastHold, ETriggerEvent::Started, this, &ACPPlayerController::OnFast);
	EIC->BindAction(InputConfig->FastHold, ETriggerEvent::Completed, this, &ACPPlayerController::OnFast);
	EIC->BindAction(InputConfig->Zoom, ETriggerEvent::Triggered, this, &ACPPlayerController::OnZoom);
	EIC->BindAction(InputConfig->Move, ETriggerEvent::Triggered, this, &ACPPlayerController::OnMove);
	EIC->BindAction(InputConfig->Move, ETriggerEvent::Completed, this, &ACPPlayerController::OnMove);
	EIC->BindAction(InputConfig->RotateKey, ETriggerEvent::Triggered, this, &ACPPlayerController::OnRotateKey);
	EIC->BindAction(InputConfig->RotateKey, ETriggerEvent::Completed, this, &ACPPlayerController::OnRotateKey);

	Tools = UCPToolManager::Create(this, EIC);   // M2 tools hook: binds its own actions (left/right click, keys)
}

// Hold actions: Started / Completed / Canceled all arrive here; the bool value tells which (true while held).
void ACPPlayerController::OnRotateHold(const FInputActionValue& V)
{
	bRotating = V.Get<bool>();
	const bool bOk = GetMousePosition(MouseLast.X, MouseLast.Y);
	if (HoldLogs++ < 6)
	{
		UE_LOG(LogCPGame, Display, TEXT("Pointer: rotate hold %d, GetMousePosition %s (%.0f,%.0f); %s"), bRotating ? 1 : 0, bOk ? TEXT("OK") : TEXT("FAILED"), MouseLast.X, MouseLast.Y, *DescribePointerState());
	}
}

void ACPPlayerController::OnPanHold(const FInputActionValue& V)
{
	bPanning = V.Get<bool>();
	GetMousePosition(MouseLast.X, MouseLast.Y);
}

void ACPPlayerController::OnFast(const FInputActionValue& V)
{
	bFast = V.Get<bool>();
	PushKeyInput();
}

void ACPPlayerController::OnZoom(const FInputActionValue& V)
{
	if (ACPCameraPawn* P = CameraPawn())
	{
		P->AddZoom(V.Get<float>());
	}
}

void ACPPlayerController::OnMove(const FInputActionValue& V)
{
	KeyMove = FVector2D(V.Get<FVector2D>());
	PushKeyInput();
}

void ACPPlayerController::OnRotateKey(const FInputActionValue& V)
{
	KeyRotate = V.Get<float>();
	PushKeyInput();
}

void ACPPlayerController::PushKeyInput()
{
	if (ACPCameraPawn* P = CameraPawn())
	{
		P->SetKeyInput(KeyMove, KeyRotate, bFast);
	}
}

void ACPPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// Mouse drags: deltas of the cursor position while a button is held (keeps the cursor visible and independent of capture).
	double Mx = 0, My = 0;
	const bool bMouseOk = GetMousePosition(Mx, My);
	if (bMouseOk != bMouseWasOk || MouseStateLogs < 3)
	{
		bMouseWasOk = bMouseOk;
		++MouseStateLogs;
		UE_LOG(LogCPGame, Display, TEXT("Pointer: GetMousePosition %s at (%.0f,%.0f); %s"), bMouseOk ? TEXT("OK") : TEXT("FAILED"), Mx, My, *DescribePointerState());
	}
	if (bMouseOk)
	{
		const FVector2D Now(Mx, My);
		const FVector2D Delta = Now - MouseLast;
		MouseLast = Now;
		int32 Sx = 0, Sy = 0;
		GetViewportSize(Sx, Sy);
		if (ACPCameraPawn* P = CameraPawn())
		{
			if (bRotating && Sy > 0)
			{
				// OrbitControls: a full viewport height of drag is one turn; dragging right decreases the azimuth, down decreases the polar angle.
				P->AddOrbit(-TwoPi * Delta.X / Sy, -TwoPi * Delta.Y / Sy);
			}
			else if (bPanning)
			{
				P->AddPanDrag(Delta.X, Delta.Y, Sy);
			}
		}
	}

	// Cursor pick through the sim (cp::pick_ground), never Unreal collision.
	FVector Origin, Direction;
	UCPWorldSubsystem* Sub = GetWorld() ? GetWorld()->GetSubsystem<UCPWorldSubsystem>() : nullptr;
	bPickValid = Sub && DeprojectMousePositionToWorld(Origin, Direction) && Sub->PickGroundUE(Origin, Direction, Pick);

	SmoothedFrameMs = FMath::Lerp(SmoothedFrameMs, static_cast<double>(DeltaTime) * 1000.0, 0.1);
	if (Hud)
	{
		FCPHudData Data;
		Data.bCursorOnGround = bPickValid;
		Data.SimX = Pick.SimX;
		Data.SimY = Pick.SimY;
		Data.HeightM = Pick.HeightM;
		Data.SlopeRiseRun = Pick.SlopeRiseRun;
		Data.FrameMs = SmoothedFrameMs;
		Hud->SetData(Data);
	}

	if (Tools)
	{
		Tools->Tick(DeltaTime);   // M2 tools hook: hover, overlay, tool HUD
	}
}

void ACPPlayerController::SetReadoutVisible(bool bVisible)
{
	if (Hud)
	{
		Hud->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FString ACPPlayerController::GetToolHudText() const
{
	return Tools ? Tools->GetHudText() : FString();
}

bool ACPPlayerController::GetCursorPick(FCPUEGroundPick& Out) const
{
	if (bPickValid)
	{
		Out = Pick;
	}
	return bPickValid;
}

void ACPPlayerController::CPPick(float FractionX, float FractionY)
{
	int32 Sx = 0, Sy = 0;
	GetViewportSize(Sx, Sy);
	FVector Origin, Direction;
	UCPWorldSubsystem* Sub = GetWorld() ? GetWorld()->GetSubsystem<UCPWorldSubsystem>() : nullptr;
	FCPUEGroundPick Result;
	if (Sub && DeprojectScreenPositionToWorld(FractionX * Sx, FractionY * Sy, Origin, Direction) && Sub->PickGroundUE(Origin, Direction, Result))
	{
		UE_LOG(LogCPGame, Display, TEXT("CPPick %.2f %.2f (viewport %dx%d): sim x %.2f y %.2f height %.2f m slope %.1f %% ; ue %s"),
			FractionX, FractionY, Sx, Sy, Result.SimX, Result.SimY, Result.HeightM, Result.SlopeRiseRun * 100.0, *Result.LocationCm.ToString());
	}
	else
	{
		UE_LOG(LogCPGame, Display, TEXT("CPPick %.2f %.2f (viewport %dx%d): no ground hit"), FractionX, FractionY, Sx, Sy);
	}
}

void ACPPlayerController::CPLoadScene(const FString& Path)
{
	if (Tools)
	{
		Tools->LoadScene(Path);
	}
}
