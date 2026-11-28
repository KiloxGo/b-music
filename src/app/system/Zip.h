#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class ZipReader {
public:
    struct Entry {
        std::string name;
        std::uint64_t size = 0;
        std::uint64_t compressedSize = 0;
        std::uint32_t crc = 0;
        bool directory = false;
    };

    static std::optional<ZipReader> open(const std::filesystem::path& path);

    std::optional<std::vector<Entry>> entries() const;
    bool contains(std::string_view name) const;
    std::optional<std::string> read(std::string_view name,
                                    std::size_t limit = std::numeric_limits<std::size_t>::max()) const;
    bool extract(std::string_view name, const std::filesystem::path& target) const;

private:
    struct Item {
        Entry entry;
        std::uint64_t offset = 0;
        std::uint16_t method = 0;
        std::uint16_t flags = 0;
    };

    const Item* find(std::string_view name) const;

    std::filesystem::path file;
    std::vector<Item> items;
};
