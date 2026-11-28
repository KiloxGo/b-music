#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct ImFont;

namespace UiFont {

    constexpr int MEDIUM = 0;
    constexpr int BOLD = 1;
    constexpr int ICON = 2;
    constexpr int DISPLAY = 3;
    constexpr int MONO = 4;
    constexpr int CODE = 5;
    constexpr int DIGITS = 6;
    constexpr int STRONG = 7;
    constexpr int FALLBACK = 8;
    constexpr int MAX_FALLBACKS = 12;
    constexpr int STRONG_FALLBACK = FALLBACK + MAX_FALLBACKS;
    constexpr int MAX_STRONG_FALLBACKS = 6;
    constexpr int FAMILY_COUNT = STRONG_FALLBACK + MAX_STRONG_FALLBACKS;

    extern ImFont* baseFonts[FAMILY_COUNT];
    extern std::unordered_map<long long, int> fallbackCache;
    extern bool loaded;
    extern bool raw;
    extern bool shadow;
    extern bool shadowPass;
    extern std::vector<std::string> fallbackFonts;
    extern unsigned int loaderFlags;
    extern unsigned int fallbackLoaderFlags;
    constexpr int SUBPIXEL_AUTO = -1;
    constexpr int SUBPIXEL_OFF = 0;
    constexpr int SUBPIXEL_RGB = 1;
    constexpr int SUBPIXEL_BGR = 2;
    extern int subpixel;
    extern float gamma;
    extern float textScale;

    struct Mask {
        float edge = 0.0f;
        float feather = 1.0f;
        float lit = 1.0f;
        float dim = 1.0f;
    };

    struct Raster {
        int width = 0;
        int height = 0;
        std::vector<unsigned char> alpha;
    };

    struct Slot {
        ImFont* font;
        float size;
    };

    constexpr int ROLE_COUNT = 5;

    struct FontChoice {
        std::string key;
        std::string spec;
        std::shared_ptr<const std::string> data;
        int face = 0;
        int weight = 0;
    };

    struct FontSet {
        FontChoice roles[ROLE_COUNT];
        float scale = 1.0f;

        bool same(const FontSet& other) const;
    };

    int roleFamily(int role);
    void request(const FontSet& set);
    bool applyPending();
    unsigned generation();
    std::string systemFontSpec(const std::string& family);
    const std::vector<std::string>& problems();

    void init();
    void ensureBaseFonts();
    void compact();
    Slot slot(int family, float size);
    Slot drawSlot(int family, float size);
    float width(const std::string& text, int family, float size);
    Raster raster(const std::string& text, int family, float size);
    std::string fitEnd(const std::string& text, int family, float size, float available);
    float baselineOffset(const std::string& text, int family, float size);
    float lineBaseline(float y, float h, int family, float size);
    void setShift(float logical);
    void drawOnBaseline(const std::string& text, float x, float base, uint32_t rgba, int family, float size);
    void drawOnBaselineMasked(const std::string& text, float x, float base, uint32_t rgba, int family, float size,
                              const Mask& mask);
    std::string fitStart(const std::string& text, int family, float size, float available);
    std::vector<std::string> wrap(const std::string& text, int family, float size, float maxWidth);
    int familyFor(char32_t c, int family);
    bool supported(char32_t c, int family);
    bool needsFallback(const std::u32string& text, int family);
    float drawRuns(const std::u32string& text, float cursor, float top, uint32_t color, int family, float size,
                   float extra);
    std::string strip(const std::string& text);
    float ascent(int family, float size);
    float height(int family, float size);
    void draw(const std::string& text, float x, float y, uint32_t rgba, int family, float size);
    float centreY(const std::string& text, int family, float size, float y);

    float slotAscent(const Slot& slot);
    float slotHeight(const Slot& slot);
    float slotWidth(const std::u32string& text, const Slot& slot);
    void drawSlotStringScaled(const std::u32string& text, float x, float y, uint32_t color, const Slot& slot,
                              float extraScale);
    uint32_t colorOf(char32_t code);
}
