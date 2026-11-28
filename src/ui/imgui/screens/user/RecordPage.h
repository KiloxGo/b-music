#pragma once

#include <cstdint>

namespace RecordPage {

    void open(std::int64_t id);
    void draw(std::int64_t id);
    void paintCover(float x, float y, float size, float radius);
}
