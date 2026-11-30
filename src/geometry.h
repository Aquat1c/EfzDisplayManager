#pragma once

namespace dm {

enum class ScaleMode { Fit = 0, Integer = 1, Custom = 2 };

bool computeOutputSize(int srcW, int srcH, int bbW, int bbH, ScaleMode mode,
                       int intScale, int customW, int customH, long* outW,
                       long* outH);

void centerRect(long bbW, long bbH, long outW, long outH, long* left,
                long* top);

// Same member layout as a Win32 RECT.
struct Box {
    long left, top, right, bottom;
};

int letterboxBars(long bbW, long bbH, const Box& image, Box out[4]);

}
