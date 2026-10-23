#pragma once

// The private state of FCPToolSession (shared with FCPSimWorld, which builds it).

#include "CPSimCore.h"
#include "CPToolSession.h"

struct FCPToolSession::FImpl
{
	FImpl(const cp::RoadGraph& Graph, const cp::Heightfield& Ground) : Session(Graph, Ground) {}

	cp::DrawSession Session;
	const cp::RegionPack* Region = nullptr;     // for road type names (owned by the sim world)
	ECPColourMode Colour = ECPColourMode::Plain;  // the C key: plain / curvature / gradient
	cp::ToolTuning Tuning;                      // the tuning panel's values (tool side applied to Session.params(); region side by FCPSimWorld)
};
