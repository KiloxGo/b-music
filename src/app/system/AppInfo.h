#pragma once

namespace AppInfo {

    inline constexpr const char* NAME = "B Music";
    inline constexpr const char* ID = "b-music";
#if defined(B_MUSIC_VERSION)
    inline constexpr const char* VERSION = B_MUSIC_VERSION;
#else
    inline constexpr const char* VERSION = "0.0.0";
#endif
}
