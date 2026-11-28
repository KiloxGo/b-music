#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace Links {

    enum class Kind { None, Song, Playlist, Album, Artist, User, Mv };

    struct Target {
        Kind kind = Kind::None;
        std::int64_t id = 0;
    };

    Target parse(const std::string& text);
    bool shortened(const std::string& text);
    void resolve(const std::string& text, std::function<void(Target)> done);
}
