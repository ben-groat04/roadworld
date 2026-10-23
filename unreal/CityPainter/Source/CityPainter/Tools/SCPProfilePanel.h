#pragma once

// SCPProfilePanel: the bottom panel that draws a road's long section (the prototype's renderProfile): ground fill, the
// per-interval cut / fill / over-cap bands, the original-ground and road lines, the vertical-curve bands and dots, the grade
// labels, both axes and the title. It paints the numbers the sim produced (FCPProfileData); it computes no road values.

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

#include "CPToolUi.h"

class SCPProfilePanel : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCPProfilePanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) {}
	void SetData(const FCPProfileData& InData) { Data = InData; }
	const FCPProfileData& GetData() const { return Data; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }

private:
	FCPProfileData Data;
};
