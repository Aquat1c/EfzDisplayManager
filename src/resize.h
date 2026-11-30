#pragma once

namespace dm {

struct ResizeState {
    bool initialized = false;
    long origClientW = 0, origClientH = 0;
    long origBbW = 0, origBbH = 0;
    long setClientW = 0, setClientH = 0;
    long candidateW = 0, candidateH = 0;
    int candidateCount = 0;
    int cooldown = 0;
};

struct ResizeInput {
    long clientW, clientH;
    long bbW, bbH;
    int borderless;
};

enum class ResizeAction { None, Reset };

enum { kResizeMinClientW = 320, kResizeMinClientH = 240, kResizeStableFlips = 8 };
inline int resizeCooldownFlips() { return 30; }

ResizeAction evaluateResize(ResizeState* st, const ResizeInput& in,
                            long* outBbW, long* outBbH);

}
