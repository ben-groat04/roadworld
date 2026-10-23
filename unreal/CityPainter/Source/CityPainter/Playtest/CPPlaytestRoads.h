#pragma once

#include "CoreMinimal.h"

#include "CPPlaytestTypes.h"

/**
 * Appends the milestone 2 road scenarios to the playtest: a straight 2-point road, an S-curve of 4 points, a T onto the
 * first road, undo three times, redo twice, then the right-click versus right-drag distinction. Everything goes through
 * real mouse and key events; at each step the graph's node and edge counts are checked and logged and a screenshot is taken.
 */
void AppendCPPlaytestRoadScenarios(TArray<FCPPlaytestStep>& Out);

/** Milestone 3 DRAW tool screen furniture (CPPlaytestM3Ui.cpp): the panels on for every road tool state, then help, tuning, frame stats, profile, colour modes, stroke profiles and the inspect scene. Leaves the world empty and the panels put away. */
void AppendCPPlaytestM3Ui(TArray<FCPPlaytestStep>& Out);

/** Every road tool state of the prototype screenshots 02..28, one picture each (CPPlaytestRoadStates.cpp). Leaves the world empty. */
void AppendCPPlaytestRoadStates(TArray<FCPPlaytestStep>& Out);
