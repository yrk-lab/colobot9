#pragma once

#include <string_view>

namespace Version
{
    inline constexpr bool OFFICIAL_BUILD = false;
    inline constexpr bool DEVELOPMENT_BUILD = true;
    inline constexpr bool PORTABLE_SAVES = false;
    inline constexpr bool RELATIVE_PATHS = false;

    inline constexpr int BUILD_NUMBER = 0;

    inline constexpr std::string_view FULL_NAME = "Colobot: Gold Edition 0.3.0-alpha (Plan 9)";
    inline constexpr std::string_view VERSION = "0.3.0";
    inline constexpr int MAJOR = 0;
    inline constexpr int MINOR = 3;
    inline constexpr int PATCH = 0;
    inline constexpr std::string_view VERSION_DISPLAY = "plan9";
}
