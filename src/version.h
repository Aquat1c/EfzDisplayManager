#pragma once

#define DM_VERSION_MAJOR 1
#define DM_VERSION_MINOR 1
#define DM_VERSION_PATCH 4

#define DM_VERSION_STRING "1.1.4"

#define DM_STAGE_STRING "upload-preview"

namespace dm {

inline constexpr const char* kVersionString = DM_VERSION_STRING;
inline constexpr const char* kStageString = DM_STAGE_STRING;

}
