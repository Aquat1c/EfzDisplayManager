#include "compat.h"
#include "overlay_reset_api.h"
#include "logging.h"

#include <tlhelp32.h>

namespace dm {
namespace {
constexpr unsigned kMaxParticipants = 16;
struct Participant {
    HMODULE module;
    EfzOverlayResetApiV1 api;
    bool prepared;
    bool resumed;
};
Participant g_participants[kMaxParticipants] = {};
bool g_enabled = true;
bool g_active = false;
bool g_inCallback = false;
IDirect3DDevice9* g_device = nullptr;
uint32_t g_epoch = 0;

bool query(HMODULE module, EfzOverlayResetApiV1* out) {
    auto fn = reinterpret_cast<EfzQueryOverlayResetApiV1>(
        GetProcAddress(module, "EFZ_QueryOverlayResetApiV1"));
    if (!fn) return false;
    const EfzOverlayResetApiV1* api = fn();
    if (!api || api->size < sizeof(*out) || api->version != 1 ||
        !api->beforeReset || !api->afterReset) return false;
    *out = *api;
    return true;
}

// Holds a normal reference while visiting (a mod may unload); visit returns
// true to keep it. Loader-lock work: call on an actual request, never per frame.
template <class Visit>
void forEachContractModule(Visit visit) {
    HANDLE snapshot = INVALID_HANDLE_VALUE;
    // The module snapshot can fail transiently with ERROR_BAD_LENGTH while the
    // loader is busy.
    for (int attempt = 0; attempt < 3 && snapshot == INVALID_HANDLE_VALUE; ++attempt)
        snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return;
    MODULEENTRY32 entry = {};
    entry.dwSize = sizeof(entry);
    for (BOOL more = Module32First(snapshot, &entry); more; more = Module32Next(snapshot, &entry)) {
        HMODULE module = nullptr;
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                                reinterpret_cast<LPCSTR>(entry.hModule), &module)) continue;
        EfzOverlayResetApiV1 api = {};
        if (!query(module, &api) || !visit(module, api)) FreeLibrary(module);
    }
    CloseHandle(snapshot);
}

void clear() {
    for (auto& p : g_participants) {
        if (p.module) FreeLibrary(p.module);
        p = Participant{};
    }
    g_device = nullptr;
    g_active = false;
}
}
void compatConfigure(bool enabled) { g_enabled = enabled; }
bool compatPending() { return g_active; }
bool compatAnyLoaded() {
    bool any = false;
    forEachContractModule([&](HMODULE, const EfzOverlayResetApiV1&) { any = true; return false; });
    return any;
}

bool compatCanReset() {
    if (g_inCallback || g_active) return false;
    if (!g_enabled && compatAnyLoaded()) {
        static bool warned = false;
        if (!warned) {
            DM_LOG("coexist: reset-contract mods loaded but the compat layer is disabled; voluntary resets blocked");
            warned = true;
        }
        return false;
    }
    return true;
}

bool compatBegin(IDirect3DDevice9* device, uint32_t epoch, bool mandatory) {
    if (!device || !epoch || g_inCallback) return false;
    if (!g_active) {
        if (!mandatory && !compatCanReset()) return false;
        g_device = device;
        g_epoch = epoch;
        g_active = true;
    } else if (g_device != device) {
        return false;
    }
    // Refresh at EVERY actual attempt, including retries after a failed Reset,
    // so a newly loaded owner cannot bypass the contract.
    if (g_enabled) {
        forEachContractModule([&](HMODULE module, const EfzOverlayResetApiV1& api) {
            Participant* slot = nullptr;
            for (auto& p : g_participants) {
                if (p.module == module) return false;
                if (!p.module && !slot) slot = &p;
            }
            if (!slot) {
                DM_LOG("coexist: more than %u reset-contract mods loaded; extra ones not quiesced", kMaxParticipants);
                return false;
            }
            slot->module = module;
            slot->api = api;
            return true;
        });
    }
    bool ok = true;
    g_inCallback = true;
    for (auto& p : g_participants) {
        if (!p.module || (p.prepared && !p.resumed)) continue;
        const HRESULT hr = p.api.beforeReset(device, g_epoch);
        if (hr != S_OK) { ok = false; break; }
        p.prepared = true;
        p.resumed = false;
    }
    g_inCallback = false;
    if (!ok) {
        DM_LOG("coexist: participant refused Reset; keeping prepared owners quiesced");
    }
    return ok;
}

bool compatEnd(bool ready) {
    if (!g_active) return true;
    if (g_inCallback) return false;
    g_inCallback = true;
    bool complete = ready;
    for (auto& p : g_participants) {
        if (!p.module || !p.prepared || p.resumed) continue;
        const HRESULT hr = p.api.afterReset(g_device, g_epoch, ready ? 1u : 0u);
        if (ready && hr == S_OK) p.resumed = true;
        else if (ready) complete = false;
    }
    g_inCallback = false;
    if (complete) clear();
    return complete;
}
}
