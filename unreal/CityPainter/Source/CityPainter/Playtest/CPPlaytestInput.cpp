#include "CPPlaytestInput.h"

#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "../CityPainterLog.h"

FVector2D FCPPlaytestInput::ToAbsolute(const FVector2D& ViewportPixels) const
{
	const TSharedPtr<SViewport> Widget = ViewportClient ? ViewportClient->GetGameViewportWidget() : nullptr;
	if (!Widget.IsValid() || !ViewportClient->Viewport)
	{
		return ViewportPixels;
	}
	const FGeometry Geo = Widget->GetCachedGeometry();
	const FIntPoint Size = ViewportClient->Viewport->GetSizeXY();
	const FVector2D Local(ViewportPixels.X * Geo.GetLocalSize().X / FMath::Max(1, Size.X), ViewportPixels.Y * Geo.GetLocalSize().Y / FMath::Max(1, Size.Y));
	return FVector2D(Geo.LocalToAbsolute(FVector2f(Local)));
}

FModifierKeysState FCPPlaytestInput::Modifiers() const
{
	return FModifierKeysState(HeldKeys.Contains(EKeys::LeftShift), HeldKeys.Contains(EKeys::RightShift), false, false, false, false, false, false, false);
}

void FCPPlaytestInput::MoveMouse(const FVector2D& ViewportPixels)
{
	const FVector2D Last = ToAbsolute(PointerPx), Now = ToAbsolute(ViewportPixels);
	PointerPx = ViewportPixels;
	FSlateApplication& Slate0 = FSlateApplication::Get();
	FPointerEvent Move(Slate0.GetUserIndexForMouse(), FSlateApplicationBase::CursorPointerIndex, Now, Last, HeldButtons, EKeys::Invalid, 0.f, Modifiers());
	FSlateApplication& Slate = FSlateApplication::Get();
	Slate.ProcessMouseMoveEvent(Move);
	// Mouse-loss hunt: does the viewport see the position that was sent? Log the first mismatches with everything that routes a move.
	if (ViewportClient && ViewportClient->Viewport)
	{
		const FIntPoint Seen(ViewportClient->Viewport->GetMouseX(), ViewportClient->Viewport->GetMouseY());
		const bool bSeen = FMath::Abs(Seen.X - ViewportPixels.X) <= 1.5 && FMath::Abs(Seen.Y - ViewportPixels.Y) <= 1.5;
		if (!bSeen && MismatchLogs < 12)
		{
			++MismatchLogs;
			const TSharedPtr<SWindow> Window = ViewportClient->GetWindow();
			const FWidgetPath Path = Slate.LocateWindowUnderMouse(UE::Slate::CastToVector2f(Now), Slate.GetInteractiveTopLevelWindows());
			FString Under = Path.IsValid() ? Path.GetLastWidget()->GetTypeAsString() : FString(TEXT("none"));
			UE_LOG(LogCPGame, Display, TEXT("Input: moved to (%.0f,%.0f) px = abs (%.1f,%.1f); the viewport sees (%d,%d); buttons held %d; slate cursor (%.1f,%.1f); widget under abs = %s; window rect (%.0f,%.0f %.0fx%.0f) visible=%d; slate active=%d"),
				ViewportPixels.X, ViewportPixels.Y, Now.X, Now.Y, Seen.X, Seen.Y, HeldButtons.Num(), Slate.GetCursorPos().X, Slate.GetCursorPos().Y, *Under,
				Window.IsValid() ? Window->GetPositionInScreen().X : -1.0, Window.IsValid() ? Window->GetPositionInScreen().Y : -1.0, Window.IsValid() ? Window->GetSizeInScreen().X : -1.0, Window.IsValid() ? Window->GetSizeInScreen().Y : -1.0,
				Window.IsValid() && Window->IsVisible() ? 1 : 0, Slate.IsActive() ? 1 : 0);
		}
	}
}

void FCPPlaytestInput::MouseButton(const FKey& Button, bool bDown)
{
	const FVector2D P = ToAbsolute(PointerPx);
	if (bDown)
	{
		HeldButtons.Add(Button);
		const TSharedPtr<SWindow> Window = ViewportClient ? ViewportClient->GetWindow() : nullptr;
		FPointerEvent Down(FSlateApplication::Get().GetUserIndexForMouse(), FSlateApplicationBase::CursorPointerIndex, P, P, HeldButtons, Button, 0.f, Modifiers());
		FSlateApplication::Get().ProcessMouseButtonDownEvent(Window.IsValid() ? Window->GetNativeWindow() : nullptr, Down);
	}
	else
	{
		HeldButtons.Remove(Button);
		FPointerEvent Up(FSlateApplication::Get().GetUserIndexForMouse(), FSlateApplicationBase::CursorPointerIndex, P, P, HeldButtons, Button, 0.f, Modifiers());
		FSlateApplication::Get().ProcessMouseButtonUpEvent(Up);
	}
}

void FCPPlaytestInput::Wheel(float Notches)
{
	const FVector2D P = ToAbsolute(PointerPx);
	FPointerEvent Wheel(FSlateApplication::Get().GetUserIndexForMouse(), FSlateApplicationBase::CursorPointerIndex, P, P, HeldButtons, EKeys::MouseScrollUp, Notches, Modifiers());
	FSlateApplication::Get().ProcessMouseWheelOrGestureEvent(Wheel, nullptr);
}

void FCPPlaytestInput::KeyDown(const FKey& Key)
{
	HeldKeys.Add(Key);
	FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, Modifiers(), 0, false, 0, 0));
}

void FCPPlaytestInput::KeyUp(const FKey& Key)
{
	HeldKeys.Remove(Key);
	FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, Modifiers(), 0, false, 0, 0));
}

void FCPPlaytestInput::ReleaseAll()
{
	for (const FKey& K : TArray<FKey>(HeldKeys.Array()))
	{
		KeyUp(K);
	}
	for (const FKey& B : TArray<FKey>(HeldButtons.Array()))
	{
		MouseButton(B, false);
	}
}
