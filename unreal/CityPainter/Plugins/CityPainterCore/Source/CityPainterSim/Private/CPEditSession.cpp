// FCPEditSession: converts between the plain structs of CPToolTypes.h and cp::EditSession. No rules live here.
#include "CPEditSession.h"

#include "CPCommandImpl.h"
#include "CPEditSessionImpl.h"
#include "CPToolUiImpl.h"

#include <cmath>
#include <utility>

namespace
{
CPFrame::FD3 ToD3(const cp::Vec3& V)
{
	return {V.x, V.y, V.z};
}

std::vector<CPFrame::FD3> ToD3(const std::vector<cp::Vec3>& V)
{
	std::vector<CPFrame::FD3> Out;
	Out.reserve(V.size());
	for (const cp::Vec3& P : V)
	{
		Out.push_back(ToD3(P));
	}
	return Out;
}

ECPIssueCode ToCode(cp::IssueCode C)
{
	switch (C)
	{
	case cp::IssueCode::MinSpan: return ECPIssueCode::MinSpan;
	case cp::IssueCode::Fold: return ECPIssueCode::Fold;
	case cp::IssueCode::CannotFit: return ECPIssueCode::CannotFit;
	case cp::IssueCode::Crossing: return ECPIssueCode::Crossing;
	case cp::IssueCode::NoRegion: return ECPIssueCode::NoRegion;
	case cp::IssueCode::RadiusBelowMinimum: return ECPIssueCode::RadiusBelowMinimum;
	case cp::IssueCode::GradeAboveAdvisory: return ECPIssueCode::GradeAboveAdvisory;
	case cp::IssueCode::BridgeNeeded: return ECPIssueCode::BridgeNeeded;
	case cp::IssueCode::TunnelNeeded: return ECPIssueCode::TunnelNeeded;
	case cp::IssueCode::G1Fallback: return ECPIssueCode::G1Fallback;
	}
	return ECPIssueCode::CannotFit;
}

std::vector<FCPPreviewIssue> ToIssues(const std::vector<cp::Issue>& In)
{
	std::vector<FCPPreviewIssue> Out;
	for (const cp::Issue& I : In)
	{
		Out.push_back({ToCode(I.code), I.text});
	}
	return Out;
}

cp::PointerInput ToPointer(const FCPPointerInput& P)
{
	cp::PointerInput In;
	In.ray.origin = {P.OriginSim.X, P.OriginSim.Y, P.OriginSim.Z};
	In.ray.dir = {P.DirSim.X, P.DirSim.Y, P.DirSim.Z};
	In.metres_per_pixel_per_metre = P.MetresPerPixelPerMetre;
	In.metres_per_pixel = P.MetresPerPixel;
	if (P.bHasSurfaceHit)
	{
		In.surface_hit = cp::Vec3{P.SurfaceHitSim.X, P.SurfaceHitSim.Y, P.SurfaceHitSim.Z};
	}
	return In;
}

FCPToolFinishResult ToFinish(cp::EditResult&& R)
{
	FCPToolFinishResult Out;
	Out.bOk = R.ok();
	Out.Error = std::move(R.error);
	Out.bMadeJunction = R.made_junction;
	Out.Anchor = ToD3(R.anchor);
	if (R.command)
	{
		Out.Command.reset(new FCPCommand{std::move(R.command), std::string()});
		Out.Command->Name = Out.Command->Command->name();
	}
	return Out;
}
}  // namespace

FCPEditSession::FCPEditSession(std::unique_ptr<FImpl> InImpl) : Impl(std::move(InImpl)) {}
FCPEditSession::~FCPEditSession() = default;

FCPToolPreview FCPEditSession::Hover(const FCPPointerInput& Pointer, const FCPToolModifiers& Modifiers)
{
	const cp::EditPreview Pv = Impl->Session.hover(ToPointer(Pointer));
	Impl->LastHover = Pv.hover;
	FCPToolPreview Out;
	Out.bEditMode = true;
	Out.bHasPick = Pv.has_pick;
	Out.bDragging = Pv.dragging;
	Out.bHasSelection = Pv.selection.valid;
	{
		cp::HudContext Ctx;
		Ctx.snap_off = Modifiers.bSnapOff;
		std::string TypeName;
		if (Impl->Region && Impl->Draw)
		{
			if (const cp::RoadType* T = Impl->Region->road_type(Impl->Draw->RoadType()))
			{
				TypeName = T->hud_name();
			}
		}
		Out.HudLines = CPToolUiImpl::ToHud(cp::edit_hud(Pv, Ctx, TypeName));
	}
	if (Pv.profile_edge.valid())
	{
		Out.Profile = CPToolUiImpl::ToProfile(Pv.profile);
	}
	// The selected road (every edge of its chain) and the hovered road as centrelines; the selected road's handles.
	const cp::UiTheme& Theme = cp::ui_theme();
	if (Pv.selection.valid)
	{
		for (const cp::EdgeId E : Pv.selection.chain.edges)
		{
			Out.EditLines.push_back({ToD3(Impl->Session.centreline(E)), Theme.edit_selected_line, true});
		}
		for (const cp::Handle& H : Impl->Session.handles())
		{
			FCPPreviewHandle Hd;
			Hd.Pos = ToD3(H.pos);
			Hd.bNode = H.is_node();
			if (Pv.hover.kind == cp::EditHoverKind::Handle)
			{
				const double Dx = Pv.hover.point.x - H.pos.x, Dy = Pv.hover.point.y - H.pos.y, Dz = Pv.hover.point.z - H.pos.z;
				Hd.bHover = Dx * Dx + Dy * Dy + Dz * Dz < 1e-4;
			}
			Out.Handles.push_back(Hd);
		}
	}
	if (!Pv.dragging)
	{
		for (const cp::EdgeId E : Pv.hover_chain)
		{
			bool bSelectedEdge = false;
			for (const cp::EdgeId S : Pv.selection.chain.edges)
			{
				bSelectedEdge = bSelectedEdge || S == E;
			}
			if (!bSelectedEdge)
			{
				Out.EditLines.push_back({ToD3(Impl->Session.centreline(E)), Theme.edit_hover_line, false});
			}
		}
	}
	if (!Pv.has_pick)
	{
		return Out;
	}
	Out.Cursor = ToD3(Pv.cursor);
	for (const cp::Ribbon& R : Pv.ribbons)
	{
		Out.Ribbons.push_back({ToD3(R.committed), ToD3(R.hover), R.width});
	}
	Out.Errors = ToIssues(Pv.errors);
	Out.Advisories = ToIssues(Pv.advisories);
	const cp::Readouts& R = Pv.readouts;
	Out.Readouts = {R.length, R.span_length, R.min_radius, R.end_radius, R.max_grade_pct, R.grade_pct, R.height, R.heading_deg, R.g2};
	return Out;
}

bool FCPEditSession::Click(const FCPPointerInput& Pointer)
{
	Impl->Session.click(ToPointer(Pointer));
	return Impl->Session.selected().valid();
}

bool FCPEditSession::BeginDrag(const FCPPointerInput& Pointer)
{
	return Impl->Session.begin_drag(ToPointer(Pointer));
}

bool FCPEditSession::Dragging() const { return Impl->Session.dragging(); }

FCPToolFinishResult FCPEditSession::EndDrag(const FCPPointerInput& Pointer)
{
	return ToFinish(Impl->Session.end_drag(ToPointer(Pointer)));
}

void FCPEditSession::CancelDrag() { Impl->Session.cancel_drag(); }

FCPToolFinishResult FCPEditSession::DeleteSelected()
{
	return ToFinish(Impl->Session.delete_selected());
}

FCPToolFinishResult FCPEditSession::AdjustHoveredHeight(double DeltaM)
{
	const cp::EditHover& H = Impl->LastHover;
	if (H.kind != cp::EditHoverKind::Handle)
	{
		FCPToolFinishResult None;
		None.Error = "hover a handle of the selected road first";
		return None;
	}
	return ToFinish(Impl->Session.adjust_point_height(H.edge, H.handle, DeltaM));
}

bool FCPEditSession::HasSelection() const { return Impl->Session.selected().valid(); }
void FCPEditSession::ClearSelection() { Impl->Session.clear_selection(); }
bool FCPEditSession::ReselectAt(const CPFrame::FD3& P) { return Impl->Session.select_at({P.X, P.Y, P.Z}); }
void FCPEditSession::Invalidate() { Impl->Session.invalidate(); }
