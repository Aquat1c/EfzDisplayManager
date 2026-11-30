#pragma once

#include <windows.h>

namespace dm {
namespace log {

bool init(HMODULE module);

void shutdown();

void write(const char* format, ...);

bool enabled();

}
}

#define DM_LOG(...) ::dm::log::write(__VA_ARGS__)
