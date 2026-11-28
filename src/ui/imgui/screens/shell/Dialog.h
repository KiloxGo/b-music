#pragma once

#include <functional>
#include <string>

namespace Dialog {

    using Body = std::function<void(float x, float y, float w, float h)>;

    constexpr float PAD = 24.0f;
    constexpr float HEADER = 60.0f;
    constexpr float BUTTON_H = 32.0f;
    constexpr float FOOTER = BUTTON_H + PAD;

    bool header(const std::string& id, const std::string& title, float x, float y, float w);
    float buttonWidth(const std::string& text, int glyph = 0);

    void open(const std::string& id, float width, float height, Body body,
              std::function<void()> closed = std::function<void()>());
    void close();
    void resize(const std::string& id, float width, float height);
    bool isOpen(const std::string& id);
    bool active();
    void closeAbove();
}
