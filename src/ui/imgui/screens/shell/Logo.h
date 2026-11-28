#pragma once

#include <vector>

namespace Logo {

    std::vector<unsigned char> pixels(int size);
    void draw(float x, float y, float size, float alpha = 1.0f);
    void shutdown();
}
