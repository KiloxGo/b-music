#pragma once

#include "app/music/MusicSearch.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Events {

    constexpr int MAX_LENGTH = 1000;

    struct Picture {
        std::string url;
        std::string square;
        int width = 0;
        int height = 0;
    };

    struct Item {
        std::int64_t id = 0;
        int type = 0;
        std::int64_t time = 0;
        std::int64_t userId = 0;
        std::string nickname;
        std::string avatar;
        std::string action;
        std::string message;
        std::string location;
        std::string thread;
        int likes = 0;
        int comments = 0;
        int shares = 0;
        bool liked = false;
        std::vector<Picture> pictures;
        std::string resource;
        std::int64_t resourceId = 0;
        std::string resourceName;
        std::string resourceCover;
        std::string resourceDetail;
        MusicSearch::Song song;
        std::string forwardUser;
        std::string forwardMessage;
    };

    struct Feed {
        std::vector<Item> items;
        std::int64_t lastTime = -1;
        bool more = true;
        bool loading = false;
        bool posting = false;
        std::string problem;
    };

    const Feed& feed();
    void more();
    void refresh();
    const Item* find(std::int64_t id);
    void like(std::int64_t id, bool on);
    std::string link(const Item& item);
    void publish(const std::string& message, std::int64_t song, std::function<void(bool)> done);
    void share(const std::string& type, std::int64_t id, const std::string& message, std::function<void(bool)> done);
    void clear();
}
