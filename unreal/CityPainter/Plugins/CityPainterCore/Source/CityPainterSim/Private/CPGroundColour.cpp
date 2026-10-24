#include "CPGroundColour.h"

#include <algorithm>
#include <cmath>

namespace CPGroundColour
{
namespace
{
double Clamp01(double V) { return std::clamp(V, 0.0, 1.0); }
double Smooth(double Lo, double Hi, double V)
{
	const double T = Clamp01((V - Lo) / (Hi - Lo));
	return T * T * (3.0 - 2.0 * T);
}
FRgb Disp(std::uint32_t Rgb)   // display colour, 0..1 each (NOT yet squared)
{
	return {((Rgb >> 16) & 255) / 255.f, ((Rgb >> 8) & 255) / 255.f, (Rgb & 255) / 255.f};
}
FRgb Mix(const FRgb& A, const FRgb& B, double T)
{
	const float F = static_cast<float>(T);
	return {A.R + (B.R - A.R) * F, A.G + (B.G - A.G) * F, A.B + (B.B - A.B) * F};
}
// Value noise in -0.5..0.5 (the shader's hsh / vnz).
double Hash(double X, double Y)
{
	const double S = std::sin(X * 127.1 + Y * 311.7) * 43758.5453;
	return (S - std::floor(S)) - 0.5;
}
double ValueNoise(double X, double Y)
{
	const double Ix = std::floor(X), Iy = std::floor(Y);
	double Fx = X - Ix, Fy = Y - Iy;
	Fx = Fx * Fx * (3 - 2 * Fx);
	Fy = Fy * Fy * (3 - 2 * Fy);
	const double A = Hash(Ix, Iy) * (1 - Fx) + Hash(Ix + 1, Iy) * Fx, B = Hash(Ix, Iy + 1) * (1 - Fx) + Hash(Ix + 1, Iy + 1) * Fx;
	return A * (1 - Fy) + B * Fy;
}
}  // namespace

FRgb FromHex(std::uint32_t Rgb)
{
	const FRgb D = Disp(Rgb);
	return {D.R * D.R, D.G * D.G, D.B * D.B};
}

FRgb At(const cp::GroundLookRules& L, double X, double Y, double HBase, double Slope, double Delta, double WaterLevel)
{
	const double Macro = ValueNoise(X / L.macro_wavelength, Y / L.macro_wavelength) + 0.5 * ValueNoise(X / (L.macro_wavelength * 0.3), Y / (L.macro_wavelength * 0.3));
	const double Dry = Smooth(0.1, 0.5, ValueNoise(X / 140.0 + 17.0, Y / 140.0 + 17.0));
	const double Graded = Smooth(0.2, 1.5, std::fabs(Delta));
	FRgb C = Mix(Disp(L.grass_low), Disp(L.grass_high), Clamp01((HBase - L.height_low) / L.height_span));
	C = Mix(C, Disp(L.dry), Dry * 0.35);
	const float Bright = static_cast<float>(1.0 + L.macro_strength * Macro);
	C = {C.R * Bright, C.G * Bright, C.B * Bright};
	C = Mix(C, Disp(L.bank), Clamp01((WaterLevel + L.bank_band - HBase) / L.bank_fade) * 0.8 * (1.0 - Graded));
	C = Mix(C, Disp(L.fresh_fill), Graded * 0.1);
	const double Steep = Smooth(L.steep_slope_lo, L.steep_slope_hi, Slope);
	const double Cut = Smooth(L.cut_depth_lo, L.cut_depth_hi, -Delta);
	const double Ex = std::max(Steep, Cut);
	const double SoilMix = Smooth(-0.4, 0.5, ValueNoise(X / 2.5, Y / 2.5) + Macro);
	const FRgb Soil = Mix(Disp(L.soil), Mix(Disp(L.soil_light), Disp(L.rock), Steep), SoilMix);
	C = Mix(C, Soil, Ex * 0.8);
	return {C.R * C.R, C.G * C.G, C.B * C.B};
}
}  // namespace CPGroundColour
