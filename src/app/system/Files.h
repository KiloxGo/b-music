#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Files {

    std::optional<std::string> read(const std::filesystem::path& path);
    bool write(const std::filesystem::path& path, std::string_view data);
    bool safeRelative(std::string_view relative);
    bool inside(const std::filesystem::path& root, const std::filesystem::path& target);
}
