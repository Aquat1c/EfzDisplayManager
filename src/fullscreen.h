#pragma once

#include <cstdint>

namespace dm {

struct DisplayMode {
    long w = 0;
    long h = 0;
    long refresh = 0;
    unsigned long format = 0;
};

// D3DPRESENT_PARAMETERS field offsets (x86, 0x38-byte struct) - the wrapper's
// parameters live at renderer+0x0C and are passed straight to Reset.
enum : uint32_t {
    kPp_BackBufferWidth = 0x00,
    kPp_BackBufferHeight = 0x04,
    kPp_BackBufferFormat = 0x08,
    kPp_BackBufferCount = 0x0C,
    kPp_MultiSampleType = 0x10,
    kPp_MultiSampleQuality = 0x14,
    kPp_SwapEffect = 0x18,
    kPp_DeviceWindow = 0x1C,
    kPp_Windowed = 0x20,
    kPp_Flags = 0x2C,
    kPp_RefreshRate = 0x30,
    kPp_PresentationInterval = 0x34,
    kPp_Size = 0x38,
};

constexpr uint32_t kSwapEffectDiscard = 1;
constexpr uint32_t kSwapEffectFlipEx = 5;
constexpr uint32_t kPresentFlagLockableBackBuffer = 1;

// FLIPEX needs a D3D9Ex device, 2+ back buffers, no MSAA and no lockable back
// buffer. Exclusive parameters keep (or get back) DISCARD.
void ppUseFlipModel(unsigned char* pp);

void ppSave(unsigned char* dst, const unsigned char* src);

void ppEnterExclusive(unsigned char* pp, const DisplayMode& mode, uintptr_t hwnd);

void ppRestoreWindowed(unsigned char* pp, const unsigned char* saved);

void ppApplyVSync(unsigned char* pp, long vsync);

long ppWidth(const unsigned char* pp);
long ppHeight(const unsigned char* pp);

// A full-screen refresh must be one EnumAdapterModes lists for the exact size,
// or Reset fails.
unsigned long nearestRefresh(const unsigned long* rates, unsigned count,
                             unsigned long wanted, unsigned long fallback);

enum { kGameFps = 64 };
unsigned long pickExclusiveRefresh(const unsigned long* rates, unsigned count,
                                   unsigned long wanted, unsigned long desktop, bool immediate = false);

}
