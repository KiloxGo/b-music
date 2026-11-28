#include "ui/imgui/screens/comments/CommentSection.h"
#include "app/music/Account.h"
#include "ui/imgui/panel/Icon.h"
#include "ui/imgui/panel/NewUi.h"
#include "ui/imgui/panel/UiCommon.h"
#include "ui/imgui/panel/UiCursor.h"
#include "ui/imgui/panel/UiFont.h"
#include "ui/imgui/panel/UiInput.h"
#include "ui/imgui/panel/UiRender.h"
#include "ui/imgui/panel/UiSound.h"
#include "ui/imgui/panel/UiState.h"
#include "ui/imgui/panel/UiTheme.h"
#include "ui/imgui/panel/UiWidgets.h"
#include "ui/imgui/screens/account/LoginDialog.h"
#include "ui/imgui/screens/music/MusicRows.h"
#include "ui/imgui/screens/shell/MainWindow.h"
#include "ui/imgui/screens/shell/Page.h"
#include "ui/imgui/widget/InputWidget.h"

#include "imgui.h"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace CommentSection {

    namespace {
        constexpr float AVATAR = 36.0f;
        constexpr float INDENT = 50.0f;
        constexpr float RIGHT = 16.0f;
        constexpr float TOP = 16.0f;
        constexpr float BOTTOM = 16.0f;
        constexpr float NAME_H = 20.0f;
        constexpr float TEXT_GAP = 6.0f;
        constexpr float LINE = 22.0f;
        constexpr float META_GAP = 6.0f;
        constexpr float META_H = 18.0f;
        constexpr float META_SPACE = 14.0f;
        constexpr float REPLY_AVATAR = 28.0f;
        constexpr float REPLY_INDENT = 38.0f;
        constexpr float REPLY_TOP = 12.0f;
        constexpr float REPLY_BOTTOM = 12.0f;
        constexpr float FLOOR_GAP = 12.0f;
        constexpr float FLOOR_PAD = 14.0f;
        constexpr float FLOOR_EDGE = 4.0f;
        constexpr float FLOOR_RADIUS = 10.0f;
        constexpr float FLOOR_FOOT = 36.0f;
        constexpr float FIELD_H = 40.0f;
        constexpr float REPLY_FIELD_H = 36.0f;
        constexpr float FIELD_RADIUS = 9.0f;
        constexpr float FIELD_GAP = 10.0f;
        constexpr float COMPOSER_TOP = 4.0f;
        constexpr float COMPOSER_BOTTOM = 12.0f;
        constexpr float SEND_H = 28.0f;
        constexpr float SEND_INSET = 6.0f;
        constexpr float ACTION_GAP = 4.0f;
        constexpr float STATUS_H = 56.0f;
        constexpr float END_GAP = 16.0f;
        constexpr size_t WRAP_CACHE = 4000;
        const std::string REPLY_INPUT = "comments#reply";

        struct Wrapped {
            float width = 0.0f;
            std::string text;
            std::vector<std::string> lines;
        };

        struct Reply {
            Comments::Kind kind = Comments::Kind::Song;
            std::int64_t thread = 0;
            std::int64_t target = 0;
            std::int64_t parent = 0;
            std::string name;
            bool armed = false;
        };

        struct Scope {
            Comments::Kind kind;
            std::int64_t id;
            bool blocked;
        };

        std::unordered_map<std::int64_t, Wrapped> wraps;
        std::unordered_set<std::string> focusedLast;
        Reply reply;

        std::string inputOf(const Scope& scope) {
            return "comments#" + std::to_string((int) scope.kind) + "#" + std::to_string(scope.id);
        }

        bool replying(const Scope& scope, std::int64_t comment) {
            return reply.target == comment && reply.thread == scope.id && reply.kind == scope.kind;
        }

        void settle() {
            if (wraps.size() > WRAP_CACHE) {
                wraps.clear();
            }
            if (reply.target == 0) {
                return;
            }
            if (UiInput::isFocused(REPLY_INPUT)) {
                reply.armed = true;
            } else if (reply.armed && Ui::trim(UiInput::get(REPLY_INPUT)).empty()) {
                reply = Reply();
            }
        }

        std::vector<std::string> wrapped(const std::string& text, float width) {
            std::string clean;
            for (char c : text) {
                if (c != '\r') {
                    clean += c;
                }
            }
            std::vector<std::string> out;
            bool gap = false;
            for (const std::string& line : UiFont::wrap(clean, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL, width)) {
                if (Ui::trim(line).empty()) {
                    gap = !out.empty();
                    continue;
                }
                if (gap) {
                    out.push_back(std::string());
                    gap = false;
                }
                out.push_back(line);
            }
            return out;
        }

        std::string prefixOf(const Comments::Comment& comment) {
            return comment.replyTo.empty() ? std::string() : "回复 " + comment.replyTo + "：";
        }

        const std::vector<std::string>& linesOf(const Comments::Comment& comment, float width) {
            Wrapped& entry = wraps[comment.id];
            std::string text = prefixOf(comment) + comment.content;
            if (entry.width != width || entry.text != text) {
                entry.width = width;
                entry.text = text;
                entry.lines = wrapped(text, width);
            }
            return entry.lines;
        }

        bool link(const std::string& id, const std::string& label, float x, float y, float h, bool blocked) {
            float w = UiFont::width(label, UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
            bool hovered = !blocked && NewUi::hit(x - 4.0f, y, w + 8.0f, h);
            float lit = UiState::motion(id + "#hover", hovered ? 1.0f : 0.0f, 20.0f);
            UiRender::textLine(label, x, y, h, UiRender::mix(UiTheme::accentText(), UiTheme::textPrimary(), lit),
                               UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
            if (hovered) {
                UiCursor::hand();
            }
            if (!blocked && NewUi::click(x - 4.0f, y, w + 8.0f, h)) {
                UiSound::request(UiSound::TICK);
                return true;
            }
            return false;
        }

        float linkWidth(const std::string& label) {
            return UiFont::width(label, UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
        }

        void submit(const Scope& scope, const std::string& input, std::int64_t replyTo, std::int64_t parent) {
            std::string content = Ui::trim(UiInput::get(input));
            if (content.empty()) {
                return;
            }
            if (!Account::signedIn()) {
                LoginDialog::open();
                return;
            }
            if (UiInput::isFocused(input)) {
                UiInput::blur();
            }
            Comments::Kind kind = scope.kind;
            std::int64_t id = scope.id;
            Comments::post(kind, id, content, replyTo, parent, [input, kind, id, replyTo](bool ok) {
                if (!ok) {
                    return;
                }
                UiInput::set(input, "");
                if (input == REPLY_INPUT && reply.target == replyTo && reply.thread == id && reply.kind == kind) {
                    reply = Reply();
                }
            });
        }

        void composer(const Scope& scope, const std::string& input, const std::string& hint, float x, float y, float w,
                      float h, std::int64_t replyTo, std::int64_t parent) {
            bool signedIn = Account::signedIn();
            bool posting = Comments::thread(scope.kind, scope.id).posting;
            bool focused = UiInput::isFocused(input);
            bool hovered = !scope.blocked && NewUi::hit(x, y, w, h);
            UiRender::roundRect(x, y, w, h, FIELD_RADIUS, UiTheme::surfaceRaised());
            if (focused) {
                UiRender::outline(x, y, w, h, FIELD_RADIUS, UiTheme::accent());
            } else if (hovered) {
                UiRender::outline(x, y, w, h, FIELD_RADIUS, UiTheme::border(UiTheme::outlineSoft()));
            }
            std::string text = UiInput::get(input);
            bool ready = signedIn && !posting && !Ui::trim(text).empty();
            const std::string label = posting ? "发布中" : "发布";
            float buttonW = std::max(Page::buttonWidth("发布中"), 64.0f);
            float buttonX = x + w - SEND_INSET - buttonW;
            float buttonY = y + (h - SEND_H) * 0.5f;
            int count = UiInput::utf8Length(text);
            std::string counter =
                    count > 0 ? std::to_string(count) + "/" + std::to_string(Comments::MAX_LENGTH) : std::string();
            float counterW = counter.empty() ? 0.0f : UiFont::width(counter, UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
            float textX = x + 12.0f;
            float room = std::max(20.0f, buttonX - (counterW > 0.0f ? counterW + 12.0f : 0.0f) - 8.0f - textX);
            InputWidget field(input);
            field.area(textX, room, UiWidgets::TEXT_CONTROL, 14.0f)
                    .limit(Comments::MAX_LENGTH)
                    .hint(signedIn ? hint : std::string("登录后才能发表评论"))
                    .bounds(x, y, buttonX - x - 4.0f, h)
                    .block(scope.blocked || !signedIn);
            field.paint();
            if (!signedIn && hovered && NewUi::hit(x, y, buttonX - x, h)) {
                UiCursor::hand();
            }
            if (!signedIn && !scope.blocked && NewUi::click(x, y, buttonX - x, h)) {
                LoginDialog::open();
            }
            if (!counter.empty()) {
                uint32_t ink = count >= Comments::MAX_LENGTH ? UiTheme::danger() : UiTheme::textFaint();
                UiRender::textLine(counter, buttonX - 10.0f - counterW, y, h, ink, UiFont::MEDIUM,
                                   UiWidgets::TEXT_SMALL);
            }
            float savedAlpha = UiRender::alphaMul;
            if (!ready) {
                UiRender::alphaMul = savedAlpha * 0.45f;
            }
            bool pressed = Page::button("comments#send#" + input, label, buttonX, buttonY, buttonW, true,
                                        scope.blocked || !ready, 0, SEND_H);
            UiRender::alphaMul = savedAlpha;
            bool entered = focusedLast.count(input) > 0 &&
                    (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
            if ((pressed || entered) && ready) {
                submit(scope, input, replyTo, parent);
            }
            if (UiInput::isFocused(input)) {
                focusedLast.insert(input);
            } else {
                focusedLast.erase(input);
            }
        }

        void openReply(const Scope& scope, const Comments::Comment& comment, std::int64_t parent) {
            if (!Account::signedIn()) {
                LoginDialog::open();
                return;
            }
            if (replying(scope, comment.id)) {
                if (UiInput::isFocused(REPLY_INPUT)) {
                    UiInput::blur();
                }
                reply = Reply();
                return;
            }
            reply.kind = scope.kind;
            reply.thread = scope.id;
            reply.target = comment.id;
            reply.parent = parent > 0 ? parent : comment.id;
            reply.name = comment.nickname;
            reply.armed = false;
            UiInput::set(REPLY_INPUT, "");
            UiInput::focus(REPLY_INPUT, Comments::MAX_LENGTH);
        }

        float item(const Scope& scope, const Comments::Comment& comment, std::int64_t parent, float x, float y, float w,
                   bool paint);

        float floorHeight(const Scope& scope, const Comments::Floor& floor, std::int64_t parent, float w) {
            float h = FLOOR_EDGE * 2.0f;
            for (const Comments::Comment& entry : floor.items) {
                h += item(scope, entry, parent, 0.0f, 0.0f, w - FLOOR_PAD * 2.0f, false);
            }
            return h + FLOOR_FOOT;
        }

        void floorPanel(const Scope& scope, const Comments::Floor& floor, std::int64_t parent, float x, float y,
                        float w, float h) {
            UiRender::roundRect(x, y, w, h, FLOOR_RADIUS, UiTheme::overlay(10));
            float innerX = x + FLOOR_PAD;
            float innerW = w - FLOOR_PAD * 2.0f;
            float cursor = y + FLOOR_EDGE;
            for (size_t i = 0; i < floor.items.size(); i++) {
                if (i > 0) {
                    UiRender::hLine(innerX + REPLY_INDENT, innerX + innerW, cursor,
                                    UiTheme::rowDivider(UiTheme::outlineSoft()));
                }
                cursor += item(scope, floor.items[i], parent, innerX, cursor, innerW, true);
            }
            float footY = cursor;
            float textX = innerX + (floor.items.empty() ? 0.0f : REPLY_INDENT);
            std::string base = "comments#floor#" + std::to_string(parent);
            if (floor.loading) {
                Page::spinner(x + w * 0.5f, footY + FLOOR_FOOT * 0.5f, 6.0f, UiTheme::accent());
                return;
            }
            if (!floor.problem.empty()) {
                std::string problem = UiFont::fitEnd(floor.problem, UiFont::MEDIUM, UiWidgets::TEXT_SMALL,
                                                     std::max(0.0f, innerW - 60.0f));
                UiRender::textLine(problem, textX, footY, FLOOR_FOOT, UiTheme::danger(), UiFont::MEDIUM,
                                   UiWidgets::TEXT_SMALL);
                float retryX = textX + UiFont::width(problem, UiFont::MEDIUM, UiWidgets::TEXT_SMALL) + 12.0f;
                if (link(base + "#retry", "重试", retryX, footY, FLOOR_FOOT, scope.blocked)) {
                    Comments::moreFloor(scope.kind, scope.id, parent);
                }
                return;
            }
            float linkX = textX;
            if (floor.more) {
                const std::string more = "加载更多回复";
                if (link(base + "#more", more, linkX, footY, FLOOR_FOOT, scope.blocked)) {
                    Comments::moreFloor(scope.kind, scope.id, parent);
                }
                linkX += linkWidth(more) + 20.0f;
            } else if (floor.items.empty()) {
                const std::string none = "还没有回复";
                UiRender::textLine(none, linkX, footY, FLOOR_FOOT, UiTheme::textFaint(), UiFont::MEDIUM,
                                   UiWidgets::TEXT_SMALL);
                linkX += linkWidth(none) + 20.0f;
            }
            if (link(base + "#fold", "收起回复", linkX, footY, FLOOR_FOOT, scope.blocked)) {
                Comments::toggleFloor(scope.kind, scope.id, parent);
            }
        }

        float item(const Scope& scope, const Comments::Comment& comment, std::int64_t parent, float x, float y, float w,
                   bool paint) {
            bool nested = parent > 0;
            float avatar = nested ? REPLY_AVATAR : AVATAR;
            float indent = nested ? REPLY_INDENT : INDENT;
            float right = x + w - (nested ? 0.0f : RIGHT);
            float textX = x + indent;
            float textW = std::max(40.0f, right - textX);
            const std::vector<std::string>& lines = linesOf(comment, textW);
            float top = nested ? REPLY_TOP : TOP;
            float nameY = y + top;
            float textY = nameY + NAME_H + TEXT_GAP;
            float metaY = textY + (float) std::max<size_t>(1, lines.size()) * LINE + META_GAP;
            float cursor = metaY + META_H;
            bool composing = replying(scope, comment.id);
            float fieldY = cursor + FIELD_GAP;
            if (composing) {
                cursor = fieldY + REPLY_FIELD_H;
            }
            const Comments::Floor* floor = nullptr;
            if (!nested) {
                const Comments::Thread& thread = Comments::thread(scope.kind, scope.id);
                auto found = thread.floors.find(comment.id);
                if (found != thread.floors.end() && found->second.open) {
                    floor = &found->second;
                }
            }
            float floorY = cursor + FLOOR_GAP;
            float floorH = 0.0f;
            if (floor != nullptr) {
                floorH = floorHeight(scope, *floor, comment.id, right - textX);
                cursor = floorY + floorH;
            }
            float height = cursor + (nested ? REPLY_BOTTOM : BOTTOM) - y;
            if (!paint) {
                return height;
            }
            MusicRows::cover(comment.avatar, x, nameY + (nested ? -2.0f : 0.0f), avatar, avatar * 0.5f, Icon::USER);
            std::string key = std::to_string(comment.id);
            std::string likes = MusicRows::amount(comment.likes);
            float likesW = likes.empty() ? 0.0f : UiFont::width(likes, UiFont::MEDIUM, UiWidgets::TEXT_SMALL) + 2.0f;
            float likeX = right - likesW - MusicRows::GLYPH_HIT * 0.5f;
            float rowCy = nameY + NAME_H * 0.5f;
            uint32_t likeInk = comment.liked ? UiTheme::accentText() : UiTheme::textFaint();
            uint32_t likeHover = comment.liked ? UiTheme::accentText() : UiTheme::textPrimary();
            if (MusicRows::glyphButton("comments#like#" + key, Icon::THUMBS_UP, comment.liked ? "取消点赞" : "点赞",
                                       likeX, rowCy, 12.0f, likeInk, likeHover, true, scope.blocked)) {
                if (!Account::signedIn()) {
                    LoginDialog::open();
                } else {
                    Comments::like(scope.kind, scope.id, comment.id, !comment.liked);
                }
            }
            if (!likes.empty()) {
                UiRender::textLine(likes, right - likesW + 2.0f, nameY, NAME_H, likeInk, UiFont::MEDIUM,
                                   UiWidgets::TEXT_SMALL, UiWidgets::TEXT_CONTROL);
            }
            float replyX = likeX - MusicRows::GLYPH_HIT - ACTION_GAP;
            uint32_t replyInk = composing ? UiTheme::accentText() : UiTheme::textFaint();
            if (MusicRows::glyphButton("comments#reply#" + key, Icon::REPLY, composing ? "取消回复" : "回复", replyX,
                                       rowCy, 12.0f, replyInk, composing ? replyInk : UiTheme::textPrimary(), true,
                                       scope.blocked)) {
                openReply(scope, comment, parent);
            }
            float limit = replyX - MusicRows::GLYPH_HIT * 0.5f - 8.0f;
            std::string name = UiFont::fitEnd(comment.nickname, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL,
                                              std::max(0.0f, limit - textX));
            uint32_t nameInk = UiRender::mix(UiTheme::textMuted(), UiTheme::textSecondary(), 0.35f);
            if (comment.userId > 0) {
                float avatarY = nameY + (nested ? -2.0f : 0.0f);
                bool overAvatar = !scope.blocked && NewUi::hit(x, avatarY, avatar, avatar);
                if (overAvatar) {
                    UiCursor::hand();
                }
                bool avatarClick = !scope.blocked && NewUi::click(x, avatarY, avatar, avatar);
                if (MusicRows::textLink("comments#user#" + key, name, textX, nameY, NAME_H, limit - textX,
                                        UiWidgets::TEXT_CONTROL, nameInk, UiTheme::textPrimary(), scope.blocked) ||
                    avatarClick) {
                    MainWindow::showUser(comment.userId);
                }
            } else {
                UiRender::textLine(name, textX, nameY, NAME_H, nameInk, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
            }
            std::string prefix = prefixOf(comment);
            for (size_t i = 0; i < lines.size(); i++) {
                float lineY = textY + (float) i * LINE;
                const std::string& line = lines[i];
                if (i == 0 && !prefix.empty() && line.size() >= prefix.size() &&
                    line.compare(0, prefix.size(), prefix) == 0) {
                    UiRender::textLine(prefix, textX, lineY, LINE, UiTheme::textMuted(), UiFont::MEDIUM,
                                       UiWidgets::TEXT_CONTROL);
                    float restX = textX + UiFont::width(prefix, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
                    UiRender::textLine(line.substr(prefix.size()), restX, lineY, LINE, UiTheme::textPrimary(),
                                       UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
                    continue;
                }
                UiRender::textLine(line, textX, lineY, LINE, UiTheme::textPrimary(), UiFont::MEDIUM,
                                   UiWidgets::TEXT_CONTROL);
            }
            std::string when = comment.time > 0 ? MusicRows::moment(comment.time) : comment.when;
            float metaX = textX;
            if (!when.empty()) {
                UiRender::textLine(when, metaX, metaY, META_H, UiTheme::textFaint(), UiFont::MEDIUM,
                                   UiWidgets::TEXT_SMALL);
                metaX += UiFont::width(when, UiFont::MEDIUM, UiWidgets::TEXT_SMALL) + META_SPACE;
            }
            std::string toggle;
            if (!nested && comment.replies > 0) {
                toggle = floor != nullptr ? std::string("收起回复") : std::to_string(comment.replies) + "条回复";
            }
            float toggleW = toggle.empty() ? 0.0f : linkWidth(toggle) + META_SPACE;
            if (!comment.location.empty()) {
                std::string place = "IP属地：" + comment.location;
                float placeW = UiFont::width(place, UiFont::MEDIUM, UiWidgets::TEXT_SMALL);
                if (metaX + placeW + toggleW <= right) {
                    UiRender::textLine(place, metaX, metaY, META_H, UiTheme::textFaint(), UiFont::MEDIUM,
                                       UiWidgets::TEXT_SMALL);
                    metaX += placeW + META_SPACE;
                }
            }
            if (!toggle.empty() && link("comments#toggle#" + key, toggle, metaX, metaY, META_H, scope.blocked)) {
                Comments::toggleFloor(scope.kind, scope.id, comment.id);
            }
            if (composing) {
                composer(scope, REPLY_INPUT, "回复 " + reply.name, textX, fieldY, right - textX, REPLY_FIELD_H,
                         comment.id, reply.parent);
            }
            if (floor != nullptr) {
                floorPanel(scope, *floor, comment.id, textX, floorY, right - textX, floorH);
            }
            return height;
        }

        float composerHeight() {
            return COMPOSER_TOP + FIELD_H + COMPOSER_BOTTOM;
        }

        void message(const std::string& text, float left, float right, float y, float h) {
            float w = UiFont::width(text, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
            UiRender::textLine(text, (left + right - w) * 0.5f, y, h, UiTheme::textMuted(), UiFont::MEDIUM,
                               UiWidgets::TEXT_CONTROL);
        }

        bool failure(const std::string& problem, float left, float right, float y, float h, bool blocked) {
            const std::string retry = "重试";
            float textW = UiFont::width(problem, UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
            float buttonW = Page::buttonWidth(retry, Icon::REFRESH);
            float x = (left + right - textW - 12.0f - buttonW) * 0.5f;
            UiRender::textLine(problem, x, y, h, UiTheme::danger(), UiFont::MEDIUM, UiWidgets::TEXT_CONTROL);
            return Page::button("comments#retry", retry, x + textW + 12.0f, y + (h - 28.0f) * 0.5f, buttonW, false,
                                blocked, Icon::REFRESH, 28.0f);
        }
    }

    float height(Comments::Kind kind, std::int64_t id, float width) {
        settle();
        Scope scope{kind, id, true};
        const Comments::Thread& thread = Comments::thread(kind, id);
        float total = composerHeight();
        for (const Comments::Comment& comment : thread.items) {
            total += item(scope, comment, 0, 0.0f, 0.0f, width, false);
        }
        bool footer = thread.loading || !thread.problem.empty() || thread.items.empty() || thread.more;
        return total + (footer ? STATUS_H : END_GAP);
    }

    void draw(Comments::Kind kind, std::int64_t id, float left, float right, float y, float top, float bottom,
              bool blocked) {
        settle();
        Scope scope{kind, id, blocked};
        const Comments::Thread& thread = Comments::thread(kind, id);
        float width = right - left;
        float fieldY = y + COMPOSER_TOP;
        if (fieldY + FIELD_H >= top && fieldY <= bottom) {
            const Account::Profile& self = Account::profile();
            MusicRows::cover(Account::signedIn() ? self.avatar : std::string(), left,
                             fieldY + (FIELD_H - AVATAR) * 0.5f, AVATAR, AVATAR * 0.5f, Icon::USER);
            composer(scope, inputOf(scope), "写下你的评论", left + INDENT, fieldY, width - INDENT - RIGHT, FIELD_H, 0,
                     0);
        }
        float cursor = y + composerHeight();
        for (size_t i = 0; i < thread.items.size(); i++) {
            const Comments::Comment& comment = thread.items[i];
            float h = item(scope, comment, 0, left, cursor, width, false);
            if (cursor + h >= top && cursor <= bottom) {
                UiRender::hLine(left + INDENT, right - RIGHT, cursor, UiTheme::rowDivider(UiTheme::outlineSoft()));
                item(scope, comment, 0, left, cursor, width, true);
            }
            cursor += h;
        }
        if (!thread.problem.empty()) {
            if (failure(thread.problem, left, right, cursor, STATUS_H, blocked)) {
                Comments::more(kind, id);
            }
        } else if (thread.loading || thread.more) {
            Page::spinner((left + right) * 0.5f, cursor + STATUS_H * 0.5f, 7.0f, UiTheme::accent());
        } else if (thread.items.empty()) {
            message("还没有评论", left, right, cursor, STATUS_H);
        }
    }

    void loadMore(Comments::Kind kind, std::int64_t id) {
        const Comments::Thread& thread = Comments::thread(kind, id);
        if (thread.more && !thread.loading && thread.problem.empty()) {
            Comments::more(kind, id);
        }
    }
}
