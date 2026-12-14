#pragma once

#include <string_view>

#define OPENAL_SOUND

namespace Config
{

// Default data directory
inline constexpr std::string_view DATA_DIR = "/sys/games/lib/colobot";
// Default language directory (no translations on Plan 9)
inline constexpr std::string_view LANG_DIR = "/sys/games/lib/colobot/lang";

}
