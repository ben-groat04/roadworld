#pragma once

// FCPEditSession: the road-editing tool (the prototype's EDIT mode, Tab) as the engine sees it. A thin wrapper over
// cp::EditSession: a pointer ray goes in, the same plain preview struct the draw session uses comes out (FCPToolPreview with
// bEditMode, EditLines and Handles set), and every change leaves as an opaque command handle for the sim world to execute (one
// undo step per gesture; a whole drag is one). It never changes the graph and holds no rules: picking, selection (the whole road,
// not one engine edge), handles, drag checks, deletion and the HUD text all come from sim_core. Plain C++, sim frame.
// Created and owned by FCPSimWorld (FCPSimWorld::EditSession()). It must not know about Unreal types, input or drawing.

#include "CPToolTypes.h"

#include <memory>
#include <string>

class CITYPAINTERSIM_API FCPEditSession
{
public:
	friend class FCPSimWorld;
	struct FImpl;
	explicit FCPEditSession(std::unique_ptr<FImpl> InImpl);  // built by FCPSimWorld only
	~FCPEditSession();
	FCPEditSession(const FCPEditSession&) = delete;
	FCPEditSession& operator=(const FCPEditSession&) = delete;

	/** Everything to show for a pointer ray (hover line, selected road, handles, a drag's ghost, HUD, profile); changes nothing. */
	FCPToolPreview Hover(const FCPPointerInput& Pointer, const FCPToolModifiers& Modifiers);
	/** A click (press and release without travel): selects the road under the pointer, or clears the selection over nothing. Returns true when a road is selected afterwards. */
	bool Click(const FCPPointerInput& Pointer);
	/** Press on a handle of the selected road starts a drag; false when the pointer is not on one. */
	bool BeginDrag(const FCPPointerInput& Pointer);
	bool Dragging() const;
	/** Release: the one command that moves the handle to the pointer, or the reason it is refused (the drag ends either way). */
	FCPToolFinishResult EndDrag(const FCPPointerInput& Pointer);
	void CancelDrag();
	/** Delete key: removes the selected road (the whole drawn road). */
	FCPToolFinishResult DeleteSelected();
	/** PgUp / PgDn: raises or lowers the hovered handle of the selected road. */
	FCPToolFinishResult AdjustHoveredHeight(double DeltaM);
	bool HasSelection() const;
	void ClearSelection();
	/** After a command replaced the selected road (a drag that made a junction): select the road at this point again. */
	bool ReselectAt(const CPFrame::FD3& Point);
	/** The sim world changed the graph (the road index is a snapshot). */
	void Invalidate();

private:
	std::unique_ptr<FImpl> Impl;
};
