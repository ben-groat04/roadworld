#include "CPInstanceModules.h"

#include "CityPainterRender.h"

#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"

FCPInstanceModules::FCPInstanceModules()
{
	// Street light styles (data/regions/uk/road_types.json street_lights.style) -> the kit column meshes of
	// tools/blender_kit (lights.py names them SM_LC_H<height>_O<outreach dm>_<S|T>), imported by import_kit_meshes.py.
	const auto Light = [this](const TCHAR* Id, const TCHAR* Mesh)
	{
		FCPInstanceModule M;
		M.AssetPath = FString::Printf(TEXT("/Game/Meshes/Kit/Lighting/%s.%s"), Mesh, Mesh);
		Add(FName(Id), M);
	};
	Light(TEXT("residential_column_6m"), TEXT("SM_LC_H06_O06_S"));
	Light(TEXT("column_8m"), TEXT("SM_LC_H08_O10_S"));
	Light(TEXT("column_10m"), TEXT("SM_LC_H10_O15_S"));
	Light(TEXT("column_12m_twin"), TEXT("SM_LC_H12_O18_T"));
}

void FCPInstanceModules::Add(FName ModuleId, const FCPInstanceModule& Module)
{
	Entries.Add(ModuleId, Module);
	Loaded.Remove(ModuleId);
}

const FCPInstanceModule* FCPInstanceModules::Find(FName ModuleId) const
{
	return Entries.Find(ModuleId);
}

UObject* FCPInstanceModules::LoadAsset(FName ModuleId)
{
	if (const TStrongObjectPtr<UObject>* Have = Loaded.Find(ModuleId))
	{
		return Have->Get();
	}
	const FCPInstanceModule* M = Find(ModuleId);
	UObject* Asset = nullptr;
	if (M)
	{
		Asset = M->Kind == ECPInstanceKind::StaticMesh ? static_cast<UObject*>(LoadObject<UStaticMesh>(nullptr, *M->AssetPath))
													   : static_cast<UObject*>(LoadObject<USkinnedAsset>(nullptr, *M->AssetPath));
	}
	if (!Asset && !Reported.Contains(ModuleId))
	{
		Reported.Add(ModuleId);
		UE_LOG(LogCPRender, Error, TEXT("Instance module '%s': %s; its instances are not drawn"), *ModuleId.ToString(),
			M ? *FString::Printf(TEXT("mesh asset '%s' did not load"), *M->AssetPath) : TEXT("no entry in the module table"));
	}
	Loaded.Add(ModuleId, TStrongObjectPtr<UObject>(Asset));
	return Asset;
}
