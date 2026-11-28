#pragma once

#include "app/music/Comments.h"

#include <cstdint>

namespace CommentSection {

    float height(Comments::Kind kind, std::int64_t id, float width);
    void draw(Comments::Kind kind, std::int64_t id, float left, float right, float y, float top, float bottom,
              bool blocked);
    void loadMore(Comments::Kind kind, std::int64_t id);
}
