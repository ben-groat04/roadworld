#pragma once

// UCPEditTool: the road-editing tool (Tab). Click selects a road (the whole drawn road), a press on one of its handles starts
// a drag (the changed road shows as a ghost, a refused drag says why), release commits the move as one command, Delete removes
// the road, PgUp / PgDn change the height of the hovered handle. It forwards to the sim's edit session (FCPEditSession) and
// submits the command it returns; selection, picking, handles, checks and the HUD text all come from the sim. It must not
// contain road rules, input bindings or drawing code.

#include "Tools/CPTool.h"

#include "CPEditTool.generated.h"

class FCPEditSession;
struct FCPToolFinishResult;

UCLASS()
class UCPEditTool : public UCPTool
{
	GENERATED_BODY()

public:
	virtual FName GetToolName() const override { return FName(TEXT("Edit")); }
	virtual void OnDeactivated(const FCPToolContext& Context) override;
	virtual void OnHover(const FCPToolContext& Context) override;
	virtual void OnClick(const FCPToolContext& Context) override;
	virtual bool OnPrimaryDown(const FCPToolContext& Context) override;
	virtual void OnPrimaryUp(const FCPToolContext& Context) override;
	virtual void OnCancel(const FCPToolContext& Context) override;
	virtual void OnKey(const FKey& Key, const FCPToolContext& Context) override;

	/** For tests: whether a road is selected / a handle is being dragged. */
	bool HasSelection(const FCPToolContext& Context) const;
	bool IsDragging(const FCPToolContext& Context) const;

private:
	FCPEditSession* Session(const FCPToolContext& Context) const;
	FCPPointerInput MakePointer(const FCPToolContext& Context) const;
	void Submit(FCPToolFinishResult&& Result, const FCPToolContext& Context);
	void Refuse(const FString& Text, const FCPToolContext& Context);
	void Touch() { ++Revision; }

	double RefusalExpires = 0.0;
	double LastMetresPerPixel = 0.0;
};
