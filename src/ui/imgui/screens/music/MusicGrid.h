#pragma once

#include "app/music/MusicSearch.h"
#include "ui/imgui/panel/Icon.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace MusicGrid {

    struct Card {
        std::string key;
        std::string cover;
        bool round = false;
        int glyph = Icon::MUSIC;
        std::string title;
        std::string detail;
        std::string badge;
        std::function<void(float x, float y, float size, float radius)> paint;
        std::function<void(float x, float y)> menu;
    };

    constexpr float STATUS_H = 56.0f;
    constexpr float END_GAP = 16.0f;

    float height(size_t count, float width, bool wide);
    int draw(const std::string& id, const std::vector<Card>& cards, float x, float y, float w, float top, float bottom,
             bool wide, bool blocked);
    float peopleHeight(size_t count, float width);
    int people(const std::string& id, const std::vector<MusicSearch::User>& users, float x, float y, float w, float top,
               float bottom, bool blocked);
    float footerHeight(bool shown);
    bool footer(const std::string& id, const std::string& problem, bool busy, bool empty, const std::string& none,
                float left, float right, float y, bool blocked);
    void message(const std::string& text, float left, float right, float y, float h);
}
