#pragma once

#include <windows.h>

#include <cstdint>

#include "geometry.h"
#include "profiles.h"

struct IDirect3DDevice9;
struct IDirect3DSurface9;

namespace dm {

struct HookConfig {
    int logFirst;
    int logEvery;
};

void setHookContext(unsigned char* ddrawBase, const DdrawProfile* profile,
                    const HookConfig& config);

void setAdaptConfig(ScaleMode mode, int integerScale, int customWidth,
                    int customHeight, unsigned long filterOverride,
                    unsigned long backgroundColor);

void setResizeConfig(bool enabled);
void setResetLifecycle(bool enabled);
void setAltEnterOwned(bool owned);

void setFullscreenConfig(bool enabled, bool hotkey, long vsync,
                         bool requestEnter, bool useBorderless,
                         unsigned long refresh, bool hideCursor);

// Call after every other patch is in.
void armPresentHook();

unsigned char* entryTrampolineBuffer();
size_t entryTrampolineCapacity();
bool prepareEntryTrampoline();

// Final-blit hook, an E8 call over the wrapper's shared StretchRect site;
// __stdcall with the same 6 stack arguments keeps the original stack effect.
extern "C" void __stdcall dmFinalStretchHook(IDirect3DDevice9* dev,
                                             IDirect3DSurface9* src,
                                             const RECT* srcRect,
                                             IDirect3DSurface9* dst,
                                             const RECT* dstRect,
                                             unsigned long filter);

extern "C" long __stdcall dmPresentPushHook(IDirect3DDevice9* dev, const RECT* dst, HWND window,
                                            const RGNDATA* dirty);
extern "C" long __cdecl dmPresentMovHook(IDirect3DDevice9* dev, const RECT* src, const RECT* dst,
                                         HWND window, const RGNDATA* dirty);

}

extern "C" long dmFlipEntryWork();
extern "C" void dmFlipEntryShim();  // defined __declspec(naked) in hook_flip.cpp
