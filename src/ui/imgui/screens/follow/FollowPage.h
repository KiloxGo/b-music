#pragma once

#include "app/music/MusicSearch.h"

#include <cstdint>
#include <string>

namespace FollowPage {

    void draw();
    void openEvent(std::int64_t id);
    void drawEvent(std::int64_t id);
    void shareSong(const MusicSearch::Song& song);
    void sharePlaylist(std::int64_t id, const std::string& name, const std::string& creator);
}
