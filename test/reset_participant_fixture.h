#pragma once

#include <windows.h>
#include <cstdint>

struct DmResetFixtureState {
    HRESULT beforeResult;
    HRESULT afterReadyResult;
    unsigned beforeCalls;
    unsigned afterReadyCalls;
    unsigned afterNotReadyCalls;
    unsigned quiesced;
    unsigned violations;
    void* lastDevice;
    uint32_t epoch;
    DWORD beforeThread;
    DWORD afterThread;
};

using DmResetFixtureControlFn = DmResetFixtureState* (__cdecl*)(void);
