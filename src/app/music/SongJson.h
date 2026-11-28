#pragma once

#include "app/music/MusicSearch.h"

#include <nlohmann/json.hpp>

namespace SongJson {

    nlohmann::json write(const MusicSearch::Song& song);
    MusicSearch::Song read(const nlohmann::json& data);
}
