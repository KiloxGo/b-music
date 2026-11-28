#pragma once

#include <cstdint>

namespace MusicSearch {
    struct Song;
}

namespace SongPage {

    void open(const MusicSearch::Song& song);
    void draw(std::int64_t id);
}
