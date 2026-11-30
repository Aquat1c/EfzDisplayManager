#pragma once
#include <windows.h>
#include <d3d9.h>
#include "fullscreen.h"
#include "profiles.h"
#include "reset_transaction.h"

namespace dm {
void rendererResetConfigure(unsigned char* base, const DdrawProfile* profile);
bool rendererResetSignature(const unsigned char** bytes, size_t* length);
void rendererResetEnable(bool enabled);
void rendererResetUseFlipModel(bool enabled);
void rendererResetUseDynamicUpload(bool enabled);
bool rendererUploadActive();
HRESULT rendererUploadLock(IDirect3DSurface9* surface, D3DLOCKED_RECT* locked,
                           const RECT* rect, DWORD flags);
HRESULT rendererUploadUnlock(IDirect3DSurface9* surface);
IDirect3DSurface9* rendererUploadSource(IDirect3DSurface9* surface);
// Cheap per-frame gate; the overlay module scan happens inside the request.
bool rendererResetCanRequest();
bool rendererResetFrame(IDirect3DDevice9* device);
bool rendererResetBusy();
ResetOutcome rendererResetRequest(const unsigned char* desired,
                                  const unsigned char* rollback, const char* reason,
                                  bool mandatory = false);
ResetOutcome rendererResetLastOutcome();
unsigned long rendererResetGeneration();

// D3D9 goes exclusive on the device's own adapter; the wrapper always uses the
// default one.
bool rendererResetExclusiveTarget(HWND hwnd, unsigned long wantedRefresh,
                                  unsigned long* ordinal, DisplayMode* mode, bool immediate = false);
unsigned long rendererResetDeviceAdapter();
void rendererResetSwapAdapter(unsigned long ordinal);
extern "C" void __fastcall dmNativeResetHook(void* renderer, void* unusedEdx,
                                            D3DPRESENT_PARAMETERS* parameters);
}
