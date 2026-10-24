#include "CPMaterialTable.h"

#include "CityPainterRender.h"

#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/UObjectGlobals.h"

namespace
{
// Material instances built by unreal/tools/py/mat_defs*.py (same classes as setup_look_test_level.py CP_CLASS_MATERIALS).
struct FSurfaceRow
{
	const TCHAR* SurfaceClass;
	const TCHAR* ObjectPath;
};
constexpr FSurfaceRow SurfaceTable[] = {
	{TEXT("asphalt"), TEXT("/Game/CityPainter/Materials/MI_RoadAsphalt.MI_RoadAsphalt")},
	{TEXT("paving"), TEXT("/Game/CityPainter/Materials/MI_Footway.MI_Footway")},
	{TEXT("kerb"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("grass"), TEXT("/Game/CityPainter/Materials/MI_Ground.MI_Ground")},
	{TEXT("island"), TEXT("/Game/CityPainter/Materials/MI_Ground.MI_Ground")},
	// Structures (sim_core structure_mesh.h surface classes): concrete-like surfaces share the kerb concrete until they get their own materials.
	{TEXT("structural_concrete"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("parapet"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("tunnel_lining"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("wall_facing"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("coping"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
	{TEXT("wall_joint"), TEXT("/Game/CityPainter/Materials/MI_Kerb.MI_Kerb")},
};
// Markings: MI_Marking_<colour id> (white, yellow); a colour without an asset falls back to the default material.
}  // namespace

UMaterialInterface* CPSoftGroundMaterial(UMaterialInterface* Base, bool bVertexTint)
{
	if (!Base)
	{
		return Base;
	}
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, GetTransientPackage());
	if (Mid)
	{
		Mid->SetScalarParameterValue(TEXT("DetailFadeStartM"), 15.f);   // the texture detail is gone by 70 m (it was 120 to 500 m: the lattice showed at the game's 230 m camera)
		Mid->SetScalarParameterValue(TEXT("DetailFadeEndM"), 70.f);
		Mid->SetScalarParameterValue(TEXT("SoilAmount"), 0.1f);          // the dark blotches (was 0.45)
		if (bVertexTint)
		{
			Mid->SetScalarParameterValue(TEXT("VertexTintWeight"), 1.f);
			Mid->SetScalarParameterValue(TEXT("VertexDirtWeight"), 0.f);
			Mid->SetScalarParameterValue(TEXT("SoilAmount"), 0.f);
		}
		return Mid;
	}
	return Base;
}

UMaterialInterface* FCPMaterialTable::Resolve(const FString& CacheKey, const FString& ObjectPath)
{
	if (const TStrongObjectPtr<UMaterialInterface>* Hit = Cache.Find(CacheKey))
	{
		return Hit->Get();
	}
	UMaterialInterface* Material = ObjectPath.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Material)
	{
		if (CacheKey == TEXT("surface:grass") || CacheKey == TEXT("surface:island")) { Material = CPSoftGroundMaterial(Material); }
		UE_LOG(LogCPRender, Log, TEXT("Material '%s' -> %s"), *CacheKey, *ObjectPath);
	}
	else
	{
		Material = UMaterial::GetDefaultMaterial(MD_Surface);
		UE_LOG(LogCPRender, Warning, TEXT("Material '%s': asset '%s' not found, using the engine default material"), *CacheKey, *ObjectPath);
	}
	Cache.Add(CacheKey, TStrongObjectPtr<UMaterialInterface>(Material));
	return Material;
}

UMaterialInterface* FCPMaterialTable::ForSurface(const FString& SurfaceClass)
{
	for (const FSurfaceRow& Row : SurfaceTable)
	{
		if (SurfaceClass == Row.SurfaceClass)
		{
			return Resolve(TEXT("surface:") + SurfaceClass, Row.ObjectPath);
		}
	}
	return Resolve(TEXT("surface:") + SurfaceClass, FString());  // unknown class: default material, the warning names the class
}

UMaterialInterface* FCPMaterialTable::ForMarking(const FString& ColourId)
{
	return Resolve(TEXT("marking:") + ColourId, FString::Printf(TEXT("/Game/CityPainter/Materials/MI_Marking_%s.MI_Marking_%s"), *ColourId, *ColourId));
}
