#pragma once

#include "CoreMinimal.h"

#include "CPPlaytestTypes.h"

/** Edits made while the ground worker is still busy, and what the engine mesh holds afterwards (CPPlaytestConcurrency.cpp). Starts and leaves the world empty. */
void AppendCPPlaytestConcurrency(TArray<FCPPlaytestStep>& Out);
/** -CPPlaytestScale[=K]: a connected network of >= 225 roads (K = 11) in the engine and 5 measured edits (CPPlaytestConcurrency.cpp). Leaves the world empty. */
void AppendCPPlaytestScale(TArray<FCPPlaytestStep>& Out);
