#pragma once

#include "CoreMinimal.h"

#include "CPPlaytestTypes.h"

/**
 * Appends the milestone 2 road scenarios to the playtest: a straight 2-point road, an S-curve of 4 points, a T onto the
 * first road, undo three times, redo twice, then the right-click versus right-drag distinction. Everything goes through
 * real mouse and key events; at each step the graph's node and edge counts are checked and logged and a screenshot is taken.
 */
void AppendCPPlaytestRoadScenarios(TArray<FCPPlaytestStep>& Out);

/** Every road tool state of the prototype screenshots 02..28, one picture each (CPPlaytestRoadStates.cpp). Leaves the world empty. */
void AppendCPPlaytestRoadStates(TArray<FCPPlaytestStep>& Out);

/** Case 1 of the street lights (round m6lights1): three residential streets drawn through the tool, photographed at the photo framings (CPPlaytestLights.cpp). */
void AppendCPPlaytestLights(TArray<FCPPlaytestStep>& Out);
