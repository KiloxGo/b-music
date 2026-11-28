#pragma once

#include <filesystem>

namespace Platform {

    std::filesystem::path musicFolder();
    void reveal(const std::filesystem::path& path);
    void open(const std::filesystem::path& path);
}
