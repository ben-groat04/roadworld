#pragma once

// FCPInstanceModules: the ONE table from a sim module id ("residential_column_6m") to what the renderer draws for it: the
// mesh asset and whether it is a static or a skinned mesh. This is content, so it lives in Render and not in the sim.
// A module without an entry is logged once (never silent) and not drawn. It must not know about tiles or components.

#include "CoreMinimal.h"
#include "ICPInstancePool.h"
#include "UObject/StrongObjectPtr.h"

struct FCPInstanceModule
{
	ECPInstanceKind Kind = ECPInstanceKind::StaticMesh;
	FString AssetPath;           // /Game/... object path
	float YawOffsetDeg = 0;      // added to the sim yaw: fixes an import axis flip without touching the sim data
};

class CITYPAINTERRENDER_API FCPInstanceModules
{
public:
	FCPInstanceModules();
	/** Adds or replaces a module (tests, later content packs). */
	void Add(FName ModuleId, const FCPInstanceModule& Module);
	/** The entry, or null. */
	const FCPInstanceModule* Find(FName ModuleId) const;
	/** The loaded asset of a module (UStaticMesh or USkinnedAsset), or null when missing (logged once). */
	UObject* LoadAsset(FName ModuleId);

private:
	TMap<FName, FCPInstanceModule> Entries;
	TMap<FName, TStrongObjectPtr<UObject>> Loaded;
	TSet<FName> Reported;
};
