#pragma once

#include <windows.h>

namespace dm {

// Must run before the wrapper creates its device (DllMain).
bool flipModelRedirect(HMODULE ddraw);

bool flipModelActive();

}
