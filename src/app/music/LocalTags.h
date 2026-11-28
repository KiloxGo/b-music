#pragma once

#include "app/music/MusicSearch.h"

#include <filesystem>

namespace LocalTags {

    MusicSearch::Song read(const std::filesystem::path& path);
}
