#pragma once

#include "app/music/MusicSearch.h"

#include <cstdint>
#include <functional>
#include <string>

namespace MusicMenus {

    void song(const MusicSearch::Song& song, std::int64_t playlist, float x, float y);
    void playlist(std::int64_t id, const std::string& name, const std::string& creator, float x, float y);
    std::function<void(float x, float y)> playlistOpener(std::int64_t id, const std::string& name,
                                                         const std::string& creator);
}
