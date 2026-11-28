#pragma once

#include "app/music/MusicSearch.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace NcmFile {

    struct Header {
        std::array<std::uint8_t, 256> stream{};
        std::int64_t audio = 0;
        std::string meta;
    };

    std::optional<Header> read(const std::filesystem::path& path);
    void decrypt(const Header& header, std::int64_t offset, std::uint8_t* data, size_t size);
    std::string meta(std::string_view tag);
    std::string describe(const MusicSearch::Song& song, const std::string& format, std::int64_t bitrate);
}
