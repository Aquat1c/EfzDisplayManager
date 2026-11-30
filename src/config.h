#pragma once

#include <windows.h>

#include "geometry.h"

namespace dm {

struct Config {
    int enabled;
    int logFirst;
    int logEvery;
    ScaleMode mode;
    int integerScale;
    int customWidth;
    int customHeight;
    int sharpness;
    unsigned long filter;
    unsigned long backgroundColor;
    int borderlessFullscreen;
    unsigned long fullscreenRefresh;
    int fullscreenDelayMs;
    int fullscreen;
    int fullscreenHotkey;
    int hideCursor;
    long vsync;
    int dynamicUpload;
    int traceFrames;
    int lowLatencyWindow;
    int compatLayer;
    int resizeBackBuffer;
    int windowAdjustStyle;
    int windowDragResize;
};

// Repair is allowed only from the startup worker, never under the loader lock.
// Wide APIs preserve game paths outside the system code page.
Config loadConfig(HMODULE module, bool repair = false);
Config loadConfigFile(const wchar_t* ini, bool repair);

}
