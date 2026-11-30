#pragma once
#include <d3d9.h>
#include <cstdint>

namespace dm {
void compatConfigure(bool enabled);
// Loader-lock work: call on an actual request, never per frame.
bool compatCanReset();
bool compatBegin(IDirect3DDevice9* device, uint32_t epoch, bool mandatory);
bool compatEnd(bool ready);
bool compatPending();
bool compatAnyLoaded();
}
