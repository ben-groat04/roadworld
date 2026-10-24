#include "CPWaterLayer.h"

#include "CPFrame.h"
#include "CPRenderSettings.h"
#include "CPSimWorld.h"
#include "CityPainterRender.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include <algorithm>

namespace
{
using CPFrame::FD3;

FLinearColor Unpack(std::uint32_t Rgb)
{
	// The region colours are sRGB display colours (0xRRGGBB); the material takes linear.
	return FLinearColor::FromSRGBColor(FColor((Rgb >> 16) & 0xFF, (Rgb >> 8) & 0xFF, Rgb & 0xFF, 255));
}
}  // namespace

void FCPWaterLayer::Build(const FCPRenderContext& Context)
{
	Teardown();
	const UCPRenderSettings* Settings = GetDefault<UCPRenderSettings>();
	if (!Context.Sim || !Context.Root)
	{
		return;
	}
	UMaterialInterface* Base = Settings->WaterMaterial.LoadSynchronous();
	if (!Base)
	{
		UE_LOG(LogCPRender, Warning, TEXT("Water layer: no water material (run make_water_material), skipped"));
		return;
	}
	const FCPTerrainGrid& G = Context.Sim->TerrainGrid();
	const double R = std::max(Settings->SkirtDistanceM, 0.0), Z = Context.Sim->WaterLevelM();
	const FD3 OriginSim{G.MinX, G.MinY, Z};
	const FD3 O = CPFrame::SimToUE(OriginSim);
	FCPMeshSection S;
	S.OriginUeCm[0] = O.X;
	S.OriginUeCm[1] = O.Y;
	S.OriginUeCm[2] = O.Z;
	const double Xs[4] = {G.MinX - R, G.MaxX + R, G.MaxX + R, G.MinX - R}, Ys[4] = {G.MinY - R, G.MinY - R, G.MaxY + R, G.MaxY + R};
	for (int I = 0; I < 4; ++I)
	{
		const FD3 P = CPFrame::SimToUE({Xs[I] - OriginSim.X, Ys[I] - OriginSim.Y, 0.0});
		S.Position.push_back({static_cast<float>(P.X), static_cast<float>(P.Y), static_cast<float>(P.Z)});
		const FD3 N = CPFrame::SimDirToUE({0.0, 0.0, 1.0});
		S.Normal.push_back({static_cast<float>(N.X), static_cast<float>(N.Y), static_cast<float>(N.Z)});
		const FD3 T = CPFrame::SimDirToUE({1.0, 0.0, 0.0});
		S.TangentX.push_back({static_cast<float>(T.X), static_cast<float>(T.Y), static_cast<float>(T.Z)});
		S.UV0.push_back({static_cast<float>(Xs[I]), static_cast<float>(Ys[I])});
		S.Colour.push_back({255, 255, 255, 255});
	}
	S.Indices = {0, 1, 2, 0, 2, 3};
	S.bTangentFlipY = true;

	std::uint32_t Shallow = 0, Deep = 0;
	Context.Sim->WaterColours(Shallow, Deep);
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Context.Root);
	Mid->SetVectorParameterValue(TEXT("ShallowColor"), Unpack(Shallow));
	Mid->SetVectorParameterValue(TEXT("DeepColor"), Unpack(Deep));
	Mesh = ICPTileMesh::Create(*Context.Root, FName(TEXT("Water")));
	Mesh->SetSection(0, S, Mid);
	UE_LOG(LogCPRender, Log, TEXT("Water layer: plane at %.2f m"), Z);
}

void FCPWaterLayer::Teardown()
{
	if (Mesh)
	{
		Mesh->Clear();
	}
	Mesh.Reset();
}
