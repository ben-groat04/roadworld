#pragma once

// The private state of FCPEditSession (shared with FCPSimWorld, which builds it).

#include "CPEditSession.h"
#include "CPSimCore.h"
#include "CPToolSession.h"

struct FCPEditSession::FImpl
{
	FImpl(const cp::RoadGraph& Graph, const cp::Heightfield& Ground) : Session(Graph, Ground) {}

	cp::EditSession Session;
	const cp::RegionPack* Region = nullptr;          // for road type names (owned by the sim world)
	const FCPToolSession* Draw = nullptr;            // the draw tool's current type name heads the edit HUD
	cp::EditHover LastHover;                         // what the last Hover() found (PgUp / PgDn act on its handle)
};
