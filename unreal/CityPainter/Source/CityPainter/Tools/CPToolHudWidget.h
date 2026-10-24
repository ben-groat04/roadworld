#pragma once

// UCPToolHudWidget: the road tool's screen furniture, built in Slate inside a UUserWidget: the HUD panel (runs of text with
// their tones from cp::draw_hud), the inspect bar, the tuning panel (sliders), the frame-stats panel (F), the profile panel
// (SCPProfilePanel) and the help overlay. It shows only what it is given (sim_core produced the words and numbers); it
// asks no one. The HUD panel never takes the mouse; the other panels do (they are "blockers": a click on one never
// reaches the viewport and the manager skips the hover while the pointer is over one).

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"

#include "CPToolUi.h"

#include "CPToolHudWidget.generated.h"

class SBorder;
class SCPBlocker;
class SCPProfilePanel;
class SOverlay;
class SSlider;
class STextBlock;
class SVerticalBox;
class SWidget;
class UFont;

UCLASS()
class UCPToolHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The HUD lines (cp::draw_hud). Only rebuilt when text or tone changed. */
	void SetHud(const std::vector<FCPHudLine>& Lines);
	void SetProfile(const FCPProfileData& Data);
	/** The tuning fields with their current values (the sliders show these). */
	void SetTuning(const std::vector<FCPTuningField>& Fields);
	void SetHelp(const FCPHelpData& Data);
	void SetInspectText(const FString& Text);
	void SetPerfText(const FString& Text);

	/** Called with (field index, new value) when a slider moves. */
	TFunction<void(int32, double)> OnTuningChanged;
	/** The inspect bar's "Load scene JSON..." button. */
	TFunction<void()> OnLoadScene;

	void SetHelpOpen(bool bOpen);
	void ToggleHelp() { SetHelpOpen(!bHelpOpen); }
	void SetProfileShown(bool bShown);
	void ToggleProfile() { SetProfileShown(!bProfileShown); }
	void SetPerfShown(bool bShown);
	void TogglePerf() { SetPerfShown(!bPerfShown); }
	void SetTuningOpen(bool bOpen);
	void ToggleTuning() { SetTuningOpen(!bTuningOpen); }
	void SetInspectShown(bool bShown);

	bool IsHelpOpen() const { return bHelpOpen; }
	bool IsProfileShown() const { return bProfileShown; }
	bool IsPerfShown() const { return bPerfShown; }
	bool IsTuningOpen() const { return bTuningOpen; }
	/** True when a viewport pixel (as the controller reports the mouse) is over a panel that takes the mouse, or the help covers the window. */
	bool IsPointOverUi(const FVector2D& ViewportPx) const;
	/** Viewport pixel (as the controller reports the mouse) of a point inside the tuning header, and of a tuning slider at a fraction of its length. For the playtest's real clicks. */
	FVector2D GetTuningHeaderPx() const;
	FVector2D GetTuningSliderPx(int32 Index, float Fraction) const;
	/** Viewport-pixel rectangles of the frame stats panel and of the Tuning button (panel closed: the whole button), for the playtest's no-overlap check. Invalid (not IsValid) before the first layout. */
	FBox2D GetPerfRectPx() const;
	FBox2D GetTuningRectPx() const;
	/** The lines currently shown, joined with newlines (for logs and tests). */
	FString GetShownText() const;
	FString GetProfileText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	FSlateFontInfo MakeFont(bool bBold, int32 Size, bool bGlyphs) const;
	void BuildHudWidgets();
	void BuildTuningBody();
	float TuningFraction(int32 Index, bool bRest) const;   // filled / unfilled share of a slider track (0.0001 minimum: FillWidth must stay positive)
	void BuildHelpBody();

	UPROPERTY(Transient) TObjectPtr<UFont> GlyphFont;

	TSharedPtr<SOverlay> Root;
	TSharedPtr<SVerticalBox> HudBox;
	TSharedPtr<SBorder> HudPanel;
	TSharedPtr<SCPProfilePanel> ProfilePanel;
	TSharedPtr<SWidget> ProfileHolder;
	TSharedPtr<SVerticalBox> TuneBody;
	TArray<TSharedPtr<SSlider>> Sliders;
	TSharedPtr<SWidget> TuneBodyHolder;
	TSharedPtr<SWidget> InspectHolder;
	TSharedPtr<SCPBlocker> InspectBlocker, TuneBlocker, ProfileBlocker, HelpBlocker;
	TSharedPtr<SWidget> PerfHolder;
	TSharedPtr<STextBlock> InspectLabel, PerfLabel;
	TSharedPtr<SVerticalBox> HelpBox;
	TSharedPtr<SWidget> HelpHolder;

	std::vector<FCPHudLine> Shown;
	FString ShownKey;
	FString ProfileKey;
	std::vector<FCPTuningField> Fields;
	FCPHelpData HelpData;
	FString InspectText = TEXT("or drop a file here  .  J = connectors");
	FString PerfText;
	bool bHelpOpen = true, bProfileShown = true, bPerfShown = false, bTuningOpen = false, bInspectShown = true;
};
