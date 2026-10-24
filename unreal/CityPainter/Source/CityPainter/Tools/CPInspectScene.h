#pragma once

// Inspect mode's scene loader (the prototype's inspect.js): reads a scene JSON exported by sim_core
// ({version, region, drivingSide, roads[{id,type,oneWay,samples[{s,x,y,z,h,structure}]}], junctions[{node, connectors[...],
// trims[...]}]}), counts what the status bar reports and turns the roads and lane connectors into coloured strips the overlay
// draws. Roads are clipped at their junction trims and resampled to about 2 m as the prototype does. Pure data in, strips
// out: no actors, no rules. The junction surfaces (carriageway, pavements, islands, gore) are ear-clipped to flat-coloured polygons.

#include "CoreMinimal.h"

#include "CPToolBridge.h"

class UCPWorldSubsystem;

struct FCPInspectScene
{
	FString FileName;
	int32 Roads = 0, Junctions = 0, BridgeSamples = 0, TunnelSamples = 0, Connectors = 0, DisabledConnectors = 0;
	TArray<FCPUEHeatStrip> RoadStrips;       // the roads, grey (bridge and tunnel samples tinted)
	TArray<FCPUEHeatStrip> ConnectorStrips;  // the lane connector paths, one colour per turn kind, grey for disabled
	TArray<FCPUEHeatPoly> JunctionPolys;     // junction carriageway, pavements, islands and gore, flat-coloured
	int32 JunctionRings[4] = {0, 0, 0, 0};   // carriageway, pavement, island, gore rings drawn
	FVector CentreCm = FVector::ZeroVector;  // where the scene was placed (Unreal frame, centimetres)
	double ExtentM = 0;
};

namespace CPInspectScene
{
/** Loads and places the scene at the centre of the world with its median ground height matched to the terrain there. */
bool Load(const FString& Path, const UCPWorldSubsystem& World, FCPInspectScene& Out, FString& Error);
}
