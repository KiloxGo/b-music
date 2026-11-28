#pragma once

#include <string>

namespace TextArea {

    void draw(const std::string& id, float x, float y, float w, float h, const std::string& hint, int limit,
              bool blocked, bool framed = true);
}
