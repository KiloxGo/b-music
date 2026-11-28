#include "app/system/Files.h"

#include <fstream>
#include <system_error>

namespace Files {

    std::optional<std::string> read(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            return std::nullopt;
        }
        in.seekg(0, std::ios::end);
        std::streamoff size = in.tellg();
        if (size < 0) {
            return std::nullopt;
        }
        std::string data((size_t) size, '\0');
        in.seekg(0, std::ios::beg);
        in.read(data.data(), (std::streamsize) data.size());
        data.resize((size_t) in.gcount());
        return data;
    }

    bool write(const std::filesystem::path& path, std::string_view data) {
        std::error_code ec;
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path(), ec);
        }
        std::filesystem::path temporary = path;
        temporary += ".tmp";
        {
            std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
            if (!out) {
                return false;
            }
            out.write(data.data(), (std::streamsize) data.size());
            if (!out.flush()) {
                out.close();
                std::filesystem::remove(temporary, ec);
                return false;
            }
        }
        std::filesystem::rename(temporary, path, ec);
        if (ec) {
            std::filesystem::remove(temporary, ec);
            return false;
        }
        return true;
    }

    bool safeRelative(std::string_view relative) {
        if (relative.empty() || relative.front() == '/' || relative.front() == '\\' ||
            relative.find(':') != std::string_view::npos || relative.find('\0') != std::string_view::npos) {
            return false;
        }
        size_t start = 0;
        while (start <= relative.size()) {
            size_t end = relative.find_first_of("/\\", start);
            if (end == std::string_view::npos) {
                end = relative.size();
            }
            if (relative.substr(start, end - start) == "..") {
                return false;
            }
            start = end + 1;
        }
        return true;
    }

    bool inside(const std::filesystem::path& root, const std::filesystem::path& target) {
        std::error_code ec;
        std::filesystem::path base = std::filesystem::absolute(root, ec);
        if (ec) {
            return false;
        }
        std::filesystem::path full = std::filesystem::absolute(target, ec);
        if (ec) {
            return false;
        }
        std::filesystem::path relative = full.lexically_relative(base);
        if (relative.empty() || relative.is_absolute()) {
            return false;
        }
        const std::filesystem::path first = *relative.begin();
        return first != std::filesystem::path("..") && first != std::filesystem::path(".");
    }
}
