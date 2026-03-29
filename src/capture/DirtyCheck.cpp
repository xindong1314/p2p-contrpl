#include "DirtyCheck.h"
#include <cstdlib>

// Sample every 8 pixels in both x and y.
// For each sampled pixel, check if any BGRA channel differs by more than threshold.
// Returns true (dirty) if any such pixel is found.
bool isDirty(const uint8_t* prev, const uint8_t* curr,
             int width, int height, int threshold) {
    for (int y = 0; y < height; y += 8) {
        for (int x = 0; x < width; x += 8) {
            int offset = (y * width + x) * 4;
            for (int c = 0; c < 4; c++) {
                int diff = (int)curr[offset + c] - (int)prev[offset + c];
                if (diff < 0) diff = -diff;
                if (diff > threshold) return true;
            }
        }
    }
    return false;
}
