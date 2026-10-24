#include "CPInstanceLayer.h"

#include "CityPainterRender.h"

#include "GameFramework/Actor.h"

FCPInstanceLayer::FCPInstanceLayer(FName InLayerName, const char* InSimLayer) : Name(InLayerName), SimLayer(UTF8_TO_TCHAR(InSimLayer)) {}

void FCPInstanceLayer::Build(const FCPRenderContext& Context)
{
	Teardown();
	Root = Context.Root;  // instances appear later, as change sets arrive
}

void FCPInstanceLayer::Teardown()
{
	for (TPair<FIntPoint, FTilePools>& Tile : Tiles)
	{
		for (TPair<FName, TUniquePtr<ICPInstancePool>>& P : Tile.Value.Pools)
		{
			P.Value->Clear();
		}
	}
	Tiles.Reset();
}

int32 FCPInstanceLayer::NumInstances() const
{
	int32 N = 0;
	for (const TPair<FIntPoint, FTilePools>& Tile : Tiles)
	{
		for (const TPair<FName, TUniquePtr<ICPInstancePool>>& P : Tile.Value.Pools)
		{
			N += P.Value->Num();
		}
	}
	return N;
}

void FCPInstanceLayer::OnTilesChanged(const FCPChangeSet& Changes)
{
	AActor* Owner = Root.Get();
	if (!Owner)
	{
		return;
	}
	int32 Added = 0, Replaced = 0, Removed = 0, Instances = 0;
	for (const FCPLayerTile& Tile : Changes.Tiles)
	{
		if (SimLayer != UTF8_TO_TCHAR(Tile.Layer.c_str()))
		{
			continue;
		}
		if (Tile.TileX < MIN_int32 || Tile.TileX > MAX_int32 || Tile.TileY < MIN_int32 || Tile.TileY > MAX_int32)
		{
			UE_LOG(LogCPRender, Error, TEXT("Layer '%s': tile %lld,%lld is outside the supported range"), *SimLayer, Tile.TileX, Tile.TileY);
			continue;
		}
		const FIntPoint Key(static_cast<int32>(Tile.TileX), static_cast<int32>(Tile.TileY));
		FTilePools Fresh;
		if (Tile.Change != ECPTileChange::Removed && !Tile.Instances.empty())
		{
			// Group by module id, then one pool per module (first-seen order keeps it deterministic).
			TMap<FName, TArray<FTransform>> ByModule;
			TArray<FName> Order;
			for (const FCPInstance& I : Tile.Instances)
			{
				const FName Module(UTF8_TO_TCHAR(I.Module.c_str()));
				const FCPInstanceModule* Entry = ModuleTable.Find(Module);
				if (!Entry)
				{
					ModuleTable.LoadAsset(Module);  // logs the missing entry once
					continue;
				}
				if (!ByModule.Contains(Module))
				{
					Order.Add(Module);
				}
				const FRotator Rot(0.0, static_cast<double>(I.YawDeg + Entry->YawOffsetDeg), 0.0);
				ByModule.FindOrAdd(Module).Add(FTransform(Rot, FVector(I.Location[0], I.Location[1], I.Location[2]), FVector(I.Scale[0], I.Scale[1], I.Scale[2])));
			}
			const FVector Origin(Tile.InstanceOriginUeCm[0], Tile.InstanceOriginUeCm[1], Tile.InstanceOriginUeCm[2]);
			for (const FName& Module : Order)
			{
				const FCPInstanceModule* Entry = ModuleTable.Find(Module);
				UObject* Asset = ModuleTable.LoadAsset(Module);
				TUniquePtr<ICPInstancePool> Pool = ICPInstancePool::Create(
					*Owner, FName(*FString::Printf(TEXT("%s_%d_%d_%s_v%llu"), *SimLayer, Key.X, Key.Y, *Module.ToString(), static_cast<unsigned long long>(Tile.Version))),
					Entry->Kind, Asset, Origin);
				Pool->Set(ByModule[Module]);
				Instances += Pool->Num();
				Fresh.Pools.Emplace(Module, MoveTemp(Pool));
			}
		}
		// The replacement exists before the old pools go.
		if (FTilePools* Old = Tiles.Find(Key))
		{
			for (TPair<FName, TUniquePtr<ICPInstancePool>>& P : Old->Pools)
			{
				P.Value->Clear();
			}
			Tiles.Remove(Key);
			if (Fresh.Pools.Num() > 0)
			{
				++Replaced;
			}
			else
			{
				++Removed;
			}
		}
		else if (Fresh.Pools.Num() > 0)
		{
			++Added;
		}
		if (Fresh.Pools.Num() > 0)
		{
			Tiles.Add(Key, MoveTemp(Fresh));
		}
	}
	if (Added + Replaced + Removed > 0)
	{
		UE_LOG(LogCPRender, Log, TEXT("Layer '%s': tiles +%d ~%d -%d (%d instances), %d shown, world v%llu"), *SimLayer, Added, Replaced, Removed, Instances, Tiles.Num(), static_cast<unsigned long long>(Changes.WorldVersion));
	}
}
