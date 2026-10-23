#include "Tools/SCPProfilePanel.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
FLinearColor Rgb(uint32 Hex, float Alpha = 1.f)
{
	return FLinearColor::FromSRGBColor(FColor((Hex >> 16) & 0xff, (Hex >> 8) & 0xff, Hex & 0xff, 255)).CopyWithNewOpacity(Alpha);
}
FLinearColor Rgba(int32 R, int32 G, int32 B, float A)
{
	return FLinearColor::FromSRGBColor(FColor(R, G, B, 255)).CopyWithNewOpacity(A);
}
}  // namespace

int32 SCPProfilePanel::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	static const FSlateRoundedBoxBrush Round(FLinearColor::White, 50.f);
	const FVector2f Size = FVector2f(G.GetLocalSize());
	const float PW = Size.X, PH = Size.Y;
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 12);
	auto Box = [&](int32 L, float X, float Y, float W, float H, const FLinearColor& C, const FSlateBrush* B)
	{
		if (W > 0.f && H > 0.f)
		{
			FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), B, ESlateDrawEffect::None, C);
		}
	};
	auto Text = [&](int32 L, const FString& S, float X, float BaselineY, const FLinearColor& C)
	{
		FSlateDrawElement::MakeText(Out, L, G.ToPaintGeometry(FVector2f(PW, 18.f), FSlateLayoutTransform(FVector2f(X, BaselineY - 12.f))), S, Font, ESlateDrawEffect::None, C);
	};
	auto Lines = [&](int32 L, const TArray<FVector2f>& P, const FLinearColor& C, float Thick)
	{
		FSlateDrawElement::MakeLines(Out, L, G.ToPaintGeometry(), P, ESlateDrawEffect::None, C, true, Thick);
	};

	// panel background #161b22 and the 1 px top border #30363d
	Box(Layer, 0.f, 0.f, PW, PH, Rgb(0x161b22), White);
	Box(Layer + 1, 0.f, 0.f, PW, 1.f, Rgb(0x30363d), White);
	const FLinearColor Muted = Rgb(0x8b949e);
	int32 L = Layer + 2;
	if (!Data.bValid || Data.Stations.empty() || Data.Length <= 0.0)
	{
		Text(L, FString(UTF8_TO_TCHAR(Data.EmptyText.c_str())), 16.f, 22.f, Muted);
		return L + 1;
	}
	const float Ml = 52.f, Mr = 16.f, Mt = 22.f, Mb = 24.f;
	const float W = PW - Ml - Mr, H = PH - Mt - Mb;
	const double Len = Data.Length, Lo = Data.Axes.ZLo, Hi = Data.Axes.ZHi;
	auto X = [&](double S) { return static_cast<float>(Ml + S / Len * W); };
	auto Y = [&](double Z) { return static_cast<float>(Mt + (Hi - Z) / (Hi - Lo) * H); };

	// grid lines and labels
	for (size_t I = 0; I < Data.Axes.ZTicks.size(); ++I)
	{
		const float Y0 = Y(Data.Axes.ZTicks[I]);
		Box(L, Ml, Y0, W, 1.f, FLinearColor(1.f, 1.f, 1.f, 0.07f * 0.5f), White);   // rgba(255,255,255,0.07) drawn on the dark panel
		Text(L + 1, FString(UTF8_TO_TCHAR(Data.Axes.ZLabels[I].c_str())), 8.f, Y0 + 4.f, Muted);
	}
	for (size_t I = 0; I < Data.Axes.XTicks.size(); ++I)
	{
		Text(L + 1, FString(UTF8_TO_TCHAR(Data.Axes.XLabels[I].c_str())), X(Data.Axes.XTicks[I]) - 6.f, PH - 6.f, Muted);
	}

	// columns: one 1 px box per pixel column, between the road line and the ground (bands) and from the ground to the bottom (fill)
	const int32 N = static_cast<int32>(Data.Stations.size());
	const float X0 = X(Data.Stations.front().S), X1 = X(Data.Stations.back().S);
	const float Floor = Mt + H;
	int32 Seg = 0;
	for (float Px = FMath::FloorToFloat(X0); Px < X1; Px += 1.f)
	{
		const float Xc = FMath::Clamp(Px + 0.5f, X0, X1);
		while (Seg + 2 < N && X(Data.Stations[Seg + 1].S) < Xc)
		{
			++Seg;
		}
		const FCPProfileStation& A = Data.Stations[Seg];
		const FCPProfileStation& B = Data.Stations[Seg + 1];
		const float Xa = X(A.S), Xb = X(B.S);
		const double T = Xb > Xa ? FMath::Clamp((Xc - Xa) / (Xb - Xa), 0.f, 1.f) : 0.0;
		const float Ground = Y(A.GroundZ + (B.GroundZ - A.GroundZ) * T);
		const float Road = Y(A.RoadZ + (B.RoadZ - A.RoadZ) * T);
		Box(L + 2, Px, Ground, 1.f, Floor - Ground, Rgb(0x3a3f2e), White);
		FLinearColor C;
		switch (Data.Bands[Seg])
		{
		case ECPProfileBand::OverCap: C = Rgba(229, 72, 77, 0.55f); break;
		case ECPProfileBand::Fill: C = Rgba(126, 224, 255, 0.35f); break;
		default: C = Rgba(245, 166, 35, 0.4f); break;
		}
		Box(L + 3, Px, FMath::Min(Ground, Road), 1.f, FMath::Abs(Ground - Road), C, White);
	}
	// original ground line, road line
	TArray<FVector2f> GroundLine, RoadLine;
	for (const FCPProfileStation& S : Data.Stations)
	{
		GroundLine.Add(FVector2f(X(S.S), Y(S.GroundZ)));
		RoadLine.Add(FVector2f(X(S.S), Y(S.RoadZ)));
	}
	Lines(L + 4, GroundLine, Rgb(0x9aa57a), 1.5f);
	Lines(L + 5, RoadLine, FLinearColor::White, 2.5f);
	// vertical curves: band, dot
	for (const FCPProfileCurve& C : Data.Curves)
	{
		if (C.Length > 0.0)
		{
			Box(L + 4, X(C.S - C.Length * 0.5), Mt, X(C.S + C.Length * 0.5) - X(C.S - C.Length * 0.5), H, Rgba(255, 216, 102, 0.18f), White);
		}
	}
	for (const FCPProfileCurve& C : Data.Curves)
	{
		const float Cx = X(C.S), Cy = Y(C.Z);
		Box(L + 6, Cx - 3.5f, Cy - 3.5f, 7.f, 7.f, Rgb(0xffd866), &Round);
	}
	for (const FCPProfileGrade& Gr : Data.Grades)
	{
		Text(L + 7, FString(UTF8_TO_TCHAR(Gr.Label.c_str())), X(Gr.SMid) - 16.f, Y((Gr.Z0 + Gr.Z1) * 0.5) - 8.f, Gr.bOverLimit ? Rgb(0xf5a623) : Rgb(0xe6edf3));
	}
	Text(L + 7, FString(UTF8_TO_TCHAR(Data.Title.c_str())), Ml, 15.f, Muted);
	return L + 8;
}
