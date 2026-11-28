#pragma once

#include <filesystem>

namespace Paths {

    std::filesystem::path dataDirectory();
    std::filesystem::path cacheDirectory();
    std::filesystem::path themesDirectory();
    std::filesystem::path configFile();
}
