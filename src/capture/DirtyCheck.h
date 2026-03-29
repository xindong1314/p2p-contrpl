#pragma once
#include <cstdint>

// Port of Java dirty-rect detection:
// Samples every 8 pixels, compares BGRA channels, threshold=30.
// Returns true if the two frames differ enough to warrant sending.
bool isDirty(const uint8_t* prev, const uint8_t* curr,
             int width, int height, int threshold = 30);
