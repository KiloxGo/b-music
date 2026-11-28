#pragma once

#include <core/base/types.hpp>

#include <string_view>
#include <vector>

namespace TtmlLyrics {

    std::vector<b_music_base_ncm::LyricLine> parse(std::string_view xml);
}
