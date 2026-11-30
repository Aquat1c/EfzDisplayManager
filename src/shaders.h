#pragma once

// Ported from SokuDisplayManager (MIT; creator permission granted).

#include <windows.h>
#include <d3d9.h>

namespace dm {

enum class ShaderFilter { None = 0, Sharp = 1, Xbr = 2 };

struct ShaderConfig {
    ShaderFilter filter = ShaderFilter::None;
    float sharpness = 2.0f;
    float xbrStrength = 0.5f;
    float xbrWidth = 1.0f;
};

void shadersConfigure(const ShaderConfig& cfg);

bool shadersCreateResources(IDirect3DDevice9* dev, int srcW, int srcH);

void shadersReleaseResources();

bool shadersDrawUpscaled(IDirect3DDevice9* dev, IDirect3DSurface9* srcSurface,
                         IDirect3DSurface9* backbuffer, const RECT* dstRect);

bool shadersActive();

}
