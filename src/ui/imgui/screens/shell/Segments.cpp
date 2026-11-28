#include "ui/imgui/screens/shell/Segments.h"
#include "ui/imgui/screens/shell/Page.h"

#include "ui/imgui/panel/NewUi.h"
#include "ui/imgui/panel/UiCommon.h"
#include "ui/imgui/panel/UiFont.h"
#include "ui/imgui/panel/UiRender.h"
#include "ui/imgui/panel/UiSound.h"
#include "ui/imgui/panel/UiState.h"
#include "ui/imgui/panel/UiTheme.h"
#include "ui/imgui/panel/UiWidgets.h"

#include <algorithm>
#include <cmath>

namespace Segments {

    namespace {
        constexpr float ICON_ONLY_W = 40.0f;

        std::string extraOf(const Item& item) {
            if (!item.detail.empty()) {
                return item.detail;
            }
            return item.count > 0 ? std::to_string(item.count) : std::string();
        }

        float itemWidth(const Item& item, bool iconOnly = false) {
            if (iconOnly && item.glyph != 0) {
                return ICON_ONLY_W;
            }
            float w = 24.0f + UiFont::width(item.label, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
            if (item.glyph != 0) {
                w += 20.0f;
            }
            std::string extra = extraOf(item);
            if (!extra.empty()) {
                w += 5.0f + UiFont::width(extra, UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
            }
            return w;
        }

        void icon(const Item& item, float cx, float cy, uint32_t rest, float focus) {
            UiWidgets::icon(Ui::glyph(item.glyph), cx, cy, UiRender::mix(rest, UiTheme::accentText(), focus), 11.0f);
        }
    }

    float width(const std::vector<Item>& items) {
        float total = 4.0f;
        for (const Item& item : items) {
            total += itemWidth(item);
        }
        return total;
    }

    int draw(const std::string& owner, int current, const std::vector<Item>& items, float x, float y, bool covered,
             float maxWidth) {
        if (items.empty()) {
            return current;
        }
        bool compact = maxWidth > 0.0f && width(items) > maxWidth;
        std::vector<float> starts;
        std::vector<float> widths;
        float cursor = x + 2.0f;
        int index = 0;
        for (size_t i = 0; i < items.size(); i++) {
            float w = itemWidth(items[i], compact && items[i].id != current);
            starts.push_back(cursor);
            widths.push_back(w);
            cursor += w;
            if (items[i].id == current) {
                index = (int) i;
            }
        }
        std::string base = "segments#" + owner;
        int count = (int) items.size();
        UiRender::roundRect(x, y, cursor + 2.0f - x, HEIGHT, 8.0f, UiTheme::surfaceRaised());
        float slide = std::clamp(UiState::motion(base + "#slide", (float) index, 16.0f), 0.0f, (float) (count - 1));
        int lower = std::min((int) slide, count - 1);
        int upper = std::min(lower + 1, count - 1);
        float blend = slide - (float) lower;
        float pillX = UiRender::lerp(starts[(size_t) lower], starts[(size_t) upper], blend);
        float pillW = UiRender::lerp(widths[(size_t) lower], widths[(size_t) upper], blend);
        UiRender::roundRect(pillX, y + 2.0f, pillW, HEIGHT - 4.0f, 6.0f, UiTheme::surface());
        UiRender::outline(pillX, y + 2.0f, pillW, HEIGHT - 4.0f, 6.0f, UiTheme::border(UiTheme::outlineSoft()));
        int next = current;
        for (size_t i = 0; i < items.size(); i++) {
            const Item& item = items[i];
            float sx = starts[i];
            float w = widths[i];
            bool hovered = !covered && NewUi::hit(sx, y, w, HEIGHT);
            float focus = 1.0f - std::clamp(std::fabs(slide - (float) i), 0.0f, 1.0f);
            uint32_t rest = hovered ? UiTheme::textSecondary() : UiTheme::textMuted();
            bool iconOnly = compact && item.id != current && item.glyph != 0;
            if (iconOnly) {
                icon(item, sx + w * 0.5f, y + HEIGHT * 0.5f, rest, focus);
                if (hovered) {
                    Page::tooltip(item.label, sx, y, w, HEIGHT);
                }
            } else {
                float tx = sx + 12.0f;
                if (item.glyph != 0) {
                    icon(item, tx + 7.0f, y + HEIGHT * 0.5f, rest, focus);
                    tx += 20.0f;
                }
                UiRender::textLine(item.label, tx, y, HEIGHT, UiRender::mix(rest, UiTheme::textPrimary(), focus),
                                   UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
                std::string extra = extraOf(item);
                if (!extra.empty()) {
                    float cx = tx + UiFont::width(item.label, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL) + 5.0f;
                    UiRender::textLine(extra, cx, y, HEIGHT, UiTheme::textFaint(), UiFont::MEDIUM,
                                       UiWidgets::TEXT_SMALL, UiWidgets::TEXT_CONTROL);
                }
            }
            if (!covered && item.id != current && NewUi::click(sx, y, w, HEIGHT)) {
                UiSound::request(UiSound::TICK);
                next = item.id;
            }
        }
        return next;
    }
}
