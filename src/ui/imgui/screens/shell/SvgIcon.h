#pragma once

#include <cstdint>
#include <string>

namespace SvgIcon {

    enum class Shape {
        Heart,
        Play,
        Pause,
        Previous,
        Next,
        Repeat,
        RepeatOne,
        Shuffle,
        ListOrdered,
        ListMusic,
        Search,
        Minus,
        Square,
        Restore,
        Close,
        VolumeHigh,
        VolumeLow,
        VolumeMute,
        Quality,
        ChevronDown,
        ChevronUp,
        Languages,
        Ellipsis,
        Comment,
        ChevronLeft,
        Calendar,
        Settings
    };

    constexpr float STROKE = 1.6f;

    struct Badge {
        std::string text;
        int family;
        float size;
        float left;
        float middle;
        float cutX;
        float cutY;
        float cutRadius;
    };

    struct Cell {
        float x;
        float y;
        float box;
        float icon;
        float cx;
        float cy;
    };

    Cell cell(float x, float y, float box, float icon);
    void draw(Shape shape, float cx, float cy, float size, uint32_t color, bool filled = false, float stroke = STROKE);
    void draw(Shape shape, float cx, float cy, float size, uint32_t color, bool filled, const Badge& badge,
              uint32_t textColor);
    void morph(float t, float cx, float cy, float size, uint32_t color);
    void shutdown();
}
