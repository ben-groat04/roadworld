#include "Tools/CPToolHudWidget.h"

#include "Tools/SCPProfilePanel.h"

#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
FLinearColor Hex(uint32 Rgb, float Alpha = 1.f)
{
	return FLinearColor::FromSRGBColor(FColor((Rgb >> 16) & 0xff, (Rgb >> 8) & 0xff, Rgb & 0xff, 255)).CopyWithNewOpacity(Alpha);
}
FString Utf8(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

FLinearColor ToneColour(ECPHudTone Tone)
{
	const FCPUiTheme& T = CPToolUi::Theme();
	switch (Tone)
	{
	case ECPHudTone::Error: return Hex(T.Error);
	case ECPHudTone::Warning: return Hex(T.Warning);
	case ECPHudTone::Muted: return Hex(T.Muted);
	default: return Hex(T.Text);
	}
}

bool HasGlyphs(const FString& S)
{
	for (TCHAR C : S)
	{
		if (C == 0x221E || C == 0x26A0 || C == 0x2715 || C == 0x2713 || C == 0x2699 || C == 0x2717)
		{
			return true;
		}
	}
	return false;
}

const FSlateBrush* HudBrush()      // rgba(13,17,23,.82), 1 px #30363d, radius 6
{
	static const FSlateRoundedBoxBrush B(Hex(0x0d1117, 0.82f), 6.f, Hex(0x30363d), 1.f);
	return &B;
}
const FSlateBrush* TuneBrush()     // rgba(13,17,23,.88)
{
	static const FSlateRoundedBoxBrush B(Hex(0x0d1117, 0.88f), 6.f, Hex(0x30363d), 1.f);
	return &B;
}
const FSlateBrush* HelpBrush()     // --panel #161b22, 1 px #30363d, radius 10
{
	static const FSlateRoundedBoxBrush B(Hex(0x161b22), 10.f, Hex(0x30363d), 1.f);
	return &B;
}
const FSlateBrush* NoBrush()
{
	static const FSlateNoResource B;   // draws nothing (a default FSlateBrush draws white)
	return &B;
}
const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
}  // namespace

/** A bordered panel that takes the mouse: a click on it is handled here and never reaches the viewport. */
class SCPBlocker : public SBorder
{
public:
	SLATE_BEGIN_ARGS(SCPBlocker) : _Padding(FMargin(0.f)), _Brush(nullptr) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_ARGUMENT(FMargin, Padding)
		SLATE_ARGUMENT(const FSlateBrush*, Brush)
		SLATE_EVENT(FSimpleDelegate, OnClick)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Click = InArgs._OnClick;
		SBorder::Construct(SBorder::FArguments().BorderImage(InArgs._Brush ? InArgs._Brush : NoBrush()).Padding(InArgs._Padding)[InArgs._Content.Widget]);
	}
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
	virtual FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override
	{
		Click.ExecuteIfBound();
		return FReply::Handled();
	}

private:
	FSimpleDelegate Click;
};

FSlateFontInfo UCPToolHudWidget::MakeFont(bool bBold, int32 Size, bool bGlyphs) const
{
	if (bGlyphs && GlyphFont)
	{
		return FSlateFontInfo(GlyphFont, Size);
	}
	return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
}

TSharedRef<SWidget> UCPToolHudWidget::RebuildWidget()
{
	if (!GlyphFont)
	{
		GlyphFont = LoadObject<UFont>(nullptr, TEXT("/Game/CityPainter/Fonts/DejaVuSans_Font.DejaVuSans_Font"));
	}
	const FCPUiTheme& T = CPToolUi::Theme();

	ProfilePanel = SNew(SCPProfilePanel);
	ProfileBlocker = SNew(SCPBlocker)[ProfilePanel.ToSharedRef()];
	Root = SNew(SOverlay);
	Root->SetVisibility(EVisibility::SelfHitTestInvisible);

	// HUD: top left, never takes the mouse.
	HudBox = SNew(SVerticalBox);
	HudPanel = SNew(SBorder).BorderImage(HudBrush()).Padding(FMargin(10.f, 8.f)).Visibility(EVisibility::HitTestInvisible)[HudBox.ToSharedRef()];
	Root->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(12.f, 12.f, 0.f, 0.f))[HudPanel.ToSharedRef()];

	// Inspect bar: top centre.
	InspectLabel = SNew(STextBlock).Text_Lambda([this] { return FText::FromString(InspectText); }).ColorAndOpacity(Hex(T.Muted)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).AutoWrapText(true);
	InspectBlocker = SNew(SCPBlocker).Brush(HudBrush()).Padding(FMargin(10.f, 6.f))
	[
		SNew(SBox).WidthOverride_Lambda([this] { return InspectText.Len() > 60 ? FOptionalSize(500.f) : FOptionalSize(); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 6.f, 0.f))
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Hex(0xefefef)).Padding(FMargin(7.f, 2.f))
				[
					SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(FMargin(0.f))
					.OnClicked_Lambda([this] { if (OnLoadScene) { OnLoadScene(); } return FReply::Handled(); })
					[SNew(STextBlock).Text(FText::FromString(TEXT("Load scene JSON..."))).ColorAndOpacity(Hex(0x000000)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[InspectLabel.ToSharedRef()]
		]
	];
	Root->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 12.f, 0.f, 0.f))[InspectBlocker.ToSharedRef()];

	// Tuning panel: top right, 230 wide, collapsed to its header.
	TuneBody = SNew(SVerticalBox);
	TuneBodyHolder = SNew(SBox).Padding(FMargin(10.f, 0.f, 10.f, 10.f)).Visibility_Lambda([this] { return bTuningOpen ? EVisibility::Visible : EVisibility::Collapsed; })[TuneBody.ToSharedRef()];
	TuneBlocker = SNew(SCPBlocker).Brush(TuneBrush())
	[
		SNew(SBox).WidthOverride(230.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(FMargin(10.f, 7.f)).OnClicked_Lambda([this] { ToggleTuning(); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(FString(TEXT("⚙ Tuning")))).Font(MakeFont(false, 13, true)).ColorAndOpacity(Hex(T.Text))]
			]
			+ SVerticalBox::Slot().AutoHeight()[TuneBodyHolder.ToSharedRef()]
		]
	];
	Root->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 12.f, 12.f, 0.f))[TuneBlocker.ToSharedRef()];

	// Frame stats (F): top right, left of the tuning panel so the Tuning button stays clear (m3ui-r2 audit).
	PerfLabel = SNew(STextBlock).Text_Lambda([this] { return FText::FromString(PerfText); }).ColorAndOpacity(Hex(0x99ffdd)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12));
	PerfHolder = SNew(SBorder).BorderImage(HudBrush()).Padding(FMargin(9.f, 6.f)).Visibility_Lambda([this] { return bPerfShown ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[PerfLabel.ToSharedRef()];
	Root->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 12.f, 12.f + 230.f + 8.f, 0.f))[PerfHolder.ToSharedRef()];

	// Profile: bottom, 220 of 900 of the window height.
	TWeakPtr<SOverlay> WeakRoot = Root;
	ProfileHolder = SNew(SBox).HeightOverride_Lambda([WeakRoot]
	{
		const TSharedPtr<SOverlay> R = WeakRoot.Pin();
		return FOptionalSize(R ? FMath::Max(60.f, static_cast<float>(R->GetTickSpaceGeometry().GetLocalSize().Y) * (220.f / 900.f)) : 200.f);
	}).Visibility_Lambda([this] { return bProfileShown ? EVisibility::Visible : EVisibility::Collapsed; })[ProfileBlocker.ToSharedRef()];
	Root->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)[ProfileHolder.ToSharedRef()];

	// Help overlay: a click anywhere closes it.
	HelpBox = SNew(SVerticalBox);
	HelpBlocker = SNew(SCPBlocker).OnClick(FSimpleDelegate::CreateLambda([this] { SetHelpOpen(false); }))
	[
		SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 0.f, 90.f))
		[
			SNew(SBox).WidthOverride(640.f)
			[SNew(SBorder).BorderImage(HelpBrush()).Padding(FMargin(22.f, 18.f))[HelpBox.ToSharedRef()]]
		]
	];
	HelpHolder = SNew(SBox).Visibility_Lambda([this] { return bHelpOpen ? EVisibility::Visible : EVisibility::Collapsed; })[HelpBlocker.ToSharedRef()];
	Root->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[HelpHolder.ToSharedRef()];

	BuildHudWidgets();
	BuildTuningBody();
	BuildHelpBody();
	return Root.ToSharedRef();
}

void UCPToolHudWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Root.Reset(); HudBox.Reset(); HudPanel.Reset(); ProfilePanel.Reset(); ProfileHolder.Reset(); TuneBody.Reset(); TuneBodyHolder.Reset();
	InspectBlocker.Reset(); TuneBlocker.Reset(); ProfileBlocker.Reset(); HelpBlocker.Reset(); PerfHolder.Reset();
	InspectLabel.Reset(); PerfLabel.Reset(); HelpBox.Reset(); HelpHolder.Reset();
}

void UCPToolHudWidget::BuildHudWidgets()
{
	if (!HudBox)
	{
		return;
	}
	HudBox->ClearChildren();
	for (const FCPHudLine& Line : Shown)
	{
		if (bHelpOpen && Line.Text().rfind("cursor z", 0) == 0)
		{
			continue;   // prototype frame 01 shows no cursor line under the help sheet
		}
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const FCPHudRun& Run : Line.Runs)
		{
			// One text size on every line: the glyph characters (infinity, tick, cross) come from the glyph font, which draws larger at the same
			// size, so they are split out into their own segment at 12 while the rest stays at 14.
			const FString Text = Utf8(Run.Text);
			int32 Start = 0;
			while (Start < Text.Len())
			{
				const bool bGlyph = HasGlyphs(Text.Mid(Start, 1));
				int32 End = Start + 1;
				while (End < Text.Len() && HasGlyphs(Text.Mid(End, 1)) == bGlyph)
				{
					++End;
				}
				Row->AddSlot().AutoWidth().VAlign(VAlign_Bottom)[SNew(STextBlock).Text(FText::FromString(Text.Mid(Start, End - Start))).Font(MakeFont(Run.bBold, bGlyph ? 12 : 14, bGlyph)).ColorAndOpacity(ToneColour(Run.Tone))];
				Start = End;
			}
		}
		HudBox->AddSlot().AutoHeight()[Row];
	}
	HudPanel->SetVisibility(Shown.empty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}

void UCPToolHudWidget::SetHud(const std::vector<FCPHudLine>& Lines)
{
	FString Key;
	for (const FCPHudLine& L : Lines)
	{
		for (const FCPHudRun& R : L.Runs)
		{
			Key += FString::Printf(TEXT("%d%d"), static_cast<int32>(R.Tone), R.bBold ? 1 : 0) + Utf8(R.Text);
		}
		Key += TEXT("\n");
	}
	if (Key == ShownKey)
	{
		return;
	}
	ShownKey = Key;
	Shown = Lines;
	BuildHudWidgets();
}

void UCPToolHudWidget::SetProfile(const FCPProfileData& Data)
{
	if (!ProfilePanel)
	{
		return;
	}
	// A cheap change key: the title carries length and wall cap, the stations carry the rest.
	FString Key = Utf8(Data.Title) + FString::Printf(TEXT("|%d|%d"), Data.bValid ? 1 : 0, static_cast<int32>(Data.Stations.size()));
	if (!Data.Stations.empty())
	{
		double Sum = 0;
		for (const FCPProfileStation& S : Data.Stations)
		{
			Sum += S.RoadZ * 1.3 + S.GroundZ * 0.7 + S.S * 0.01;
		}
		Key += FString::Printf(TEXT("|%.4f|%.2f"), Sum, Data.Axes.ZLo);
	}
	if (Key == ProfileKey)
	{
		return;
	}
	ProfileKey = Key;
	ProfilePanel->SetData(Data);
}

void UCPToolHudWidget::SetTuning(const std::vector<FCPTuningField>& InFields)
{
	const bool bRebuild = Fields.size() != InFields.size();
	Fields = InFields;
	if (bRebuild)
	{
		BuildTuningBody();
	}
}

void UCPToolHudWidget::BuildTuningBody()
{
	if (!TuneBody)
	{
		return;
	}
	const FCPUiTheme& T = CPToolUi::Theme();
	TuneBody->ClearChildren();
	Sliders.Reset();
	for (int32 I = 0; I < static_cast<int32>(Fields.size()); ++I)
	{
		const FCPTuningField& F = Fields[I];
		TSharedPtr<SSlider> Slider;
		TuneBody->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Text(FText::FromString(Utf8(F.Label))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(Hex(T.Muted))]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this, I] { return FText::FromString(Fields.size() > static_cast<size_t>(I) ? Utf8(Fields[I].ValueText) : FString()); }).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(Hex(T.Text))]
			]
				+ SVerticalBox::Slot().AutoHeight()
				[
					// The track and its filled part are drawn here (the stock slider bar is not visible on the dark panel); the slider on top has a clear
					// bar and supplies only the handle and the input, so the handle sits on the track in the same row.
					SNew(SBox).HeightOverride(18.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().VAlign(VAlign_Center).Padding(FMargin(5.f, 0.f))
						[
							SNew(SBox).HeightOverride(4.f)
							[
								SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Hex(0x484f58)).Padding(0.f)
							]
						]
						+ SOverlay::Slot().VAlign(VAlign_Center).Padding(FMargin(5.f, 0.f))
						[
							SNew(SBox).HeightOverride(4.f)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([this, I] { return TuningFraction(I, false); }))
								[
									SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Hex(T.Accent)).Padding(0.f)
								]
								+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([this, I] { return TuningFraction(I, true); }))
								[
									SNew(SSpacer)
								]
							]
						]
						+ SOverlay::Slot()
						[
							SAssignNew(Slider, SSlider).MinValue(static_cast<float>(F.Min)).MaxValue(static_cast<float>(F.Max)).StepSize(static_cast<float>(F.Step)).MouseUsesStep(true)
							.Value_Lambda([this, I] { return Fields.size() > static_cast<size_t>(I) ? static_cast<float>(Fields[I].Value) : 0.f; })
							.SliderBarColor(FLinearColor::Transparent).SliderHandleColor(Hex(T.Accent))
							.OnValueChanged(FOnFloatValueChanged::CreateLambda([this, I](float V)
							{
								if (OnTuningChanged)
								{
									OnTuningChanged(I, V);
								}
							}))
						]
					]
				]
		];
		Sliders.Add(Slider);
	}
}

void UCPToolHudWidget::SetHelp(const FCPHelpData& Data)
{
	HelpData = Data;
	BuildHelpBody();
}

void UCPToolHudWidget::BuildHelpBody()
{
	if (!HelpBox)
	{
		return;
	}
	const FCPUiTheme& T = CPToolUi::Theme();
	HelpBox->ClearChildren();
	HelpBox->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))[SNew(STextBlock).Text(FText::FromString(Utf8(HelpData.Title))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 17)).ColorAndOpacity(Hex(T.Text))];
	for (const FCPHelpRow& Row : HelpData.Rows)
	{
		HelpBox->AddSlot().AutoHeight()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(6.f, 3.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.42f).Padding(FMargin(0.f, 0.f, 8.f, 0.f))[SNew(STextBlock).Text(FText::FromString(Utf8(Row.Keys))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(Hex(T.Accent)).AutoWrapText(true)]
				+ SHorizontalBox::Slot().FillWidth(0.58f)[SNew(STextBlock).Text(FText::FromString(Utf8(Row.Meaning))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(Hex(T.Text)).AutoWrapText(true)]
			]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Hex(0x30363d))]]
		];
	}
	HelpBox->AddSlot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 0.f))[SNew(STextBlock).Text(FText::FromString(Utf8(HelpData.Paragraph))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(Hex(T.Muted)).AutoWrapText(true)];
}

void UCPToolHudWidget::SetInspectText(const FString& Text) { InspectText = Text; }
void UCPToolHudWidget::SetPerfText(const FString& Text) { PerfText = Text; }
void UCPToolHudWidget::SetHelpOpen(bool bOpen)
{
	if (bHelpOpen != bOpen)
	{
		bHelpOpen = bOpen;
		BuildHudWidgets();   // the cursor line is not shown while help is open (prototype frame 01)
	}
}
void UCPToolHudWidget::SetProfileShown(bool bShown) { bProfileShown = bShown; }
void UCPToolHudWidget::SetPerfShown(bool bShown) { bPerfShown = bShown; }
float UCPToolHudWidget::TuningFraction(int32 Index, bool bRest) const
{
	if (Fields.size() <= static_cast<size_t>(Index))
	{
		return bRest ? 1.f : 0.0001f;
	}
	const FCPTuningField& G = Fields[Index];
	const double Span = G.Max - G.Min;
	const double F = Span > 0 ? FMath::Clamp((G.Value - G.Min) / Span, 0.0, 1.0) : 0.0;
	return static_cast<float>(FMath::Max(0.0001, bRest ? 1.0 - F : F));
}

void UCPToolHudWidget::SetTuningOpen(bool bOpen) { bTuningOpen = bOpen; }
void UCPToolHudWidget::SetInspectShown(bool bShown)
{
	bInspectShown = bShown;
	if (InspectBlocker)
	{
		InspectBlocker->SetVisibility(bShown ? EVisibility::Visible : EVisibility::Collapsed);
	}
}

bool UCPToolHudWidget::IsPointOverUi(const FVector2D& ViewportPx) const
{
	if (bHelpOpen)
	{
		return true;   // the help covers the window: a click closes it and is nothing else
	}
	if (!Root)
	{
		return false;
	}
	const float Scale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(const_cast<UCPToolHudWidget*>(this)));
	const FGeometry& RootGeo = Root->GetTickSpaceGeometry();
	const FVector2D Local = ViewportPx / Scale;   // the root fills the viewport: its local units are viewport pixels over the DPI scale
	auto In = [&](const TSharedPtr<SCPBlocker>& W)
	{
		if (!W.IsValid() || !W->GetVisibility().IsVisible())
		{
			return false;
		}
		const FGeometry& G = W->GetTickSpaceGeometry();
		const FVector2D P = FVector2D(RootGeo.AbsoluteToLocal(G.GetAbsolutePosition()));
		const FVector2D S = FVector2D(G.GetLocalSize());
		return Local.X >= P.X && Local.X <= P.X + S.X && Local.Y >= P.Y && Local.Y <= P.Y + S.Y;
	};
	return In(InspectBlocker) || In(TuneBlocker) || (bProfileShown && In(ProfileBlocker));
}

namespace
{
FVector2D ViewportPxOf(const TSharedPtr<SOverlay>& Root, const SWidget& W, const FVector2D& Fraction, float Scale)
{
	const FGeometry& G = W.GetTickSpaceGeometry();
	const FVector2D Local = FVector2D(Root->GetTickSpaceGeometry().AbsoluteToLocal(G.GetAbsolutePosition())) + FVector2D(G.GetLocalSize()) * Fraction;
	return Local * Scale;
}
}  // namespace

FVector2D UCPToolHudWidget::GetTuningHeaderPx() const
{
	if (!Root || !TuneBlocker)
	{
		return FVector2D::ZeroVector;
	}
	const FGeometry& G = TuneBlocker->GetTickSpaceGeometry();
	const float Scale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(const_cast<UCPToolHudWidget*>(this)));
	return ViewportPxOf(Root, *TuneBlocker, FVector2D(0.5, FMath::Min(0.5, 14.0 / FMath::Max(1.0, static_cast<double>(G.GetLocalSize().Y)))), Scale);
}

FVector2D UCPToolHudWidget::GetTuningSliderPx(int32 Index, float Fraction) const
{
	if (!Root || !Sliders.IsValidIndex(Index) || !Sliders[Index])
	{
		return FVector2D::ZeroVector;
	}
	const float Scale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(const_cast<UCPToolHudWidget*>(this)));
	return ViewportPxOf(Root, *Sliders[Index], FVector2D(Fraction, 0.5), Scale);
}

FBox2D UCPToolHudWidget::GetPerfRectPx() const
{
	FBox2D Out(ForceInit);
	if (Root && PerfHolder)
	{
		const float Scale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(const_cast<UCPToolHudWidget*>(this)));
		Out += ViewportPxOf(Root, *PerfHolder, FVector2D(0.0, 0.0), Scale);
		Out += ViewportPxOf(Root, *PerfHolder, FVector2D(1.0, 1.0), Scale);
	}
	return Out;
}

FBox2D UCPToolHudWidget::GetTuningRectPx() const
{
	FBox2D Out(ForceInit);
	if (Root && TuneBlocker)
	{
		const float Scale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(const_cast<UCPToolHudWidget*>(this)));
		Out += ViewportPxOf(Root, *TuneBlocker, FVector2D(0.0, 0.0), Scale);
		Out += ViewportPxOf(Root, *TuneBlocker, FVector2D(1.0, 1.0), Scale);
	}
	return Out;
}

FString UCPToolHudWidget::GetShownText() const
{
	TArray<FString> Parts;
	for (const FCPHudLine& L : Shown)
	{
		Parts.Add(Utf8(L.Text()));
	}
	return FString::Join(Parts, TEXT("\n"));
}

FString UCPToolHudWidget::GetProfileText() const
{
	return ProfilePanel ? (ProfilePanel->GetData().bValid ? Utf8(ProfilePanel->GetData().Title) : Utf8(ProfilePanel->GetData().EmptyText)) : FString();
}
