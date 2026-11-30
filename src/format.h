#pragma once

#include <cstdarg>
#include <cstddef>

namespace dm {

// Never overload these two: on MSVC x86 va_list is char*, so a call whose
// first variadic argument is a char* would pick the va_list overload.

int formatString(char* out, size_t cap, const char* fmt, ...);
int formatStringV(char* out, size_t cap, const char* fmt, va_list args);

}
