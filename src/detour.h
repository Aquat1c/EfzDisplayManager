#pragma once

#include <cstddef>
#include <cstdint>

namespace dm {

inline void encodeRel32(unsigned char* out, unsigned char opcode, uint32_t at, uint32_t target) {
    const uint32_t displacement = target - (at + 5);
    out[0] = opcode;
    for (int i = 0; i < 4; ++i) out[1 + i] = static_cast<unsigned char>(displacement >> (8 * i));
}

bool installPatch(unsigned char* site, const unsigned char* expectedBytes, size_t length,
                  const unsigned char* replacement, size_t guardedLength = 0);

// If guardedLength exceeds byteCount, expectedBytes must span that whole range;
// only byteCount bytes are written.
bool installDetour(unsigned char* site, const unsigned char* expectedBytes,
                   size_t byteCount, const void* target, bool useCall,
                   size_t guardedLength = 0);

// byteCount must cover complete instructions. The target must tail-jump into
// the trampoline (see hook_flip.cpp's naked shim).
bool installEntryDetour(unsigned char* site, const unsigned char* expectedBytes,
                        size_t byteCount, const void* target,
                        unsigned char* trampolineBuf, size_t trampolineCap);

}
