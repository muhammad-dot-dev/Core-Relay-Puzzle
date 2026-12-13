#pragma once
#include "maze.h"

// Tries up to maxAttempts times to build a winnable mission on map.
// Returns true on success and sets acceptedAttempt (1-based).
// forceReject = true rejects every board, to test the failure branch.
bool generateMission(Map& map, mt19937& rng, int maxAttempts, int& acceptedAttempt, bool forceReject);