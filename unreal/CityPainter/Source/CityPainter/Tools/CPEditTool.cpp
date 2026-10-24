#include "Tools/CPEditTool.h"

#include "CPEditSession.h"
#include "CPWorldSubsystem.h"
#include "CityPainterLog.h"

namespace
{
constexpr double RefusalSeconds = 5.0;
constexpr double HeightStepM = 1.0;         // PgUp / PgDn (prototype: 1 m)
constexpr double HeightStepShiftM = 5.0;    // with Shift (5 m)
}  // namespace

FCPEditSession* UCPEditTool::Session(const FCPToolContext& Context) const
{
	return Context.World ? Context.World->GetEditSession() : nullptr;
}

FCPPointerInput UCPEditTool::MakePointer(const FCPToolContext& Context) const
{
	return CPToolBridge::PointerFromUE(Context.RayOriginCm, Context.RayDirectionUE, Context.MetresPerPixelPerMetre, Context.MetresPerPixel, Context.bHasSurfaceHit ? &Context.SurfaceHitCm : nullptr);
}

bool UCPEditTool::HasSelection(const FCPToolContext& Context) const
{
	const FCPEditSession* S = Session(Context);
	return S && S->HasSelection();
}

bool UCPEditTool::IsDragging(const FCPToolContext& Context) const
{
	const FCPEditSession* S = Session(Context);
	return S && S->Dragging();
}

void UCPEditTool::OnDeactivated(const FCPToolContext& Context)
{
	if (FCPEditSession* S = Session(Context))
	{
		S->CancelDrag();
		S->ClearSelection();
	}
	Feedback = FCPToolFeedback();
	Touch();
}

void UCPEditTool::OnHover(const FCPToolContext& Context)
{
	if (Context.TimeSeconds > RefusalExpires)
	{
		Feedback.RefusalText.Reset();
	}
	FCPEditSession* S = Session(Context);
	if (!S)
	{
		Feedback.bHasPreview = false;
		Feedback.RefusalText = TEXT("Roads are unavailable: the region pack did not load (see the log)");
		return;
	}
	FCPToolModifiers Mods;
	Mods.bSnapOff = Context.bSnapOff;
	if (!Context.bHasRay)
	{
		if (Feedback.Preview.HudLines.empty())
		{
			FCPPointerInput Sky = CPToolBridge::PointerFromUE(FVector(0, 0, 100000), FVector(0, 0, 1), 0.0);
			Feedback.Preview = CPToolBridge::PreviewToUE(S->Hover(Sky, Mods));
			Feedback.bHasPreview = false;
		}
		return;   // the pointer left the viewport: keep the last preview
	}
	FCPUEToolPreview Preview = CPToolBridge::PreviewToUE(S->Hover(MakePointer(Context), Mods));
	if (Preview.bHasPick)
	{
		LastMetresPerPixel = Context.MetresPerPixel > 0.0 ? Context.MetresPerPixel : Context.MetresPerPixelPerMetre * FVector::Dist(Context.RayOriginCm, Preview.CursorCm) / 100.0;
	}
	Preview.MetresPerPixel = LastMetresPerPixel;
	Feedback.bHasPreview = Preview.bHasPick || Preview.Handles.Num() > 0 || Preview.EditLines.Num() > 0;   // the selected road's handles show with the pointer off the ground
	Feedback.bSnapOff = Context.bSnapOff;
	Feedback.Preview = MoveTemp(Preview);
}

void UCPEditTool::OnClick(const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!S || !Context.bHasRay)
	{
		return;
	}
	Feedback.RefusalText.Reset();
	S->Click(MakePointer(Context));
	Touch();
}

bool UCPEditTool::OnPrimaryDown(const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!S || !Context.bHasRay || !S->HasSelection())
	{
		return false;
	}
	if (S->BeginDrag(MakePointer(Context)))
	{
		Feedback.RefusalText.Reset();
		Touch();
		return true;
	}
	return false;
}

void UCPEditTool::OnPrimaryUp(const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!S || !S->Dragging())
	{
		return;
	}
	if (!Context.bHasRay)
	{
		S->CancelDrag();
		Touch();
		return;
	}
	FCPToolFinishResult R = S->EndDrag(MakePointer(Context));
	Touch();
	Submit(MoveTemp(R), Context);
}

void UCPEditTool::OnCancel(const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!S)
	{
		return;
	}
	if (S->Dragging())
	{
		S->CancelDrag();
	}
	else
	{
		S->ClearSelection();
	}
	Feedback.RefusalText.Reset();
	Touch();
}

void UCPEditTool::OnKey(const FKey& Key, const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!S)
	{
		return;
	}
	if (Key == EKeys::Delete)
	{
		if (S->HasSelection())
		{
			Feedback.RefusalText.Reset();
			Submit(S->DeleteSelected(), Context);
		}
	}
	else if (Key == EKeys::PageUp || Key == EKeys::RightBracket)
	{
		Submit(S->AdjustHoveredHeight(Context.bSnapOff ? HeightStepShiftM : HeightStepM), Context);
	}
	else if (Key == EKeys::PageDown || Key == EKeys::LeftBracket)
	{
		Submit(S->AdjustHoveredHeight(-(Context.bSnapOff ? HeightStepShiftM : HeightStepM)), Context);
	}
}

void UCPEditTool::Submit(FCPToolFinishResult&& Result, const FCPToolContext& Context)
{
	FCPEditSession* S = Session(Context);
	if (!Result.bOk)
	{
		if (!Result.Error.empty())
		{
			Refuse(CPToolBridge::ToFString(Result.Error), Context);   // a refused edit changes nothing: the road stays where it was
		}
		return;
	}
	const bool bJunction = Result.bMadeJunction;
	const CPFrame::FD3 Anchor = Result.Anchor;
	const FCPEditResult Res = Context.World->Submit(MoveTemp(Result.Command));
	if (!Res.bOk)
	{
		Refuse(CPToolBridge::ToFString(Res.Error), Context);
		return;
	}
	if (bJunction && S)
	{
		S->ReselectAt(Anchor);   // the edited edge was replaced by the edges of the new junction
	}
	Touch();
}

void UCPEditTool::Refuse(const FString& Text, const FCPToolContext& Context)
{
	Feedback.RefusalText = Text;
	RefusalExpires = Context.TimeSeconds + RefusalSeconds;
	Touch();
	UE_LOG(LogCPGame, Display, TEXT("Edit tool: %s"), *Text);
}
