#pragma once

#include "app/music/MusicSearch.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Albums {

    struct Detail {
        std::int64_t id = 0;
        std::string name;
        std::string cover;
        std::string description;
        std::string company;
        std::string kind;
        std::string artists;
        std::vector<std::int64_t> artistIds;
        std::vector<std::string> artistNames;
        std::int64_t published = 0;
        int size = 0;
        int comments = 0;
        bool subscribed = false;
        std::int64_t subscribers = 0;
        std::vector<MusicSearch::Song> tracks;
        bool loading = false;
        bool loaded = false;
        std::string problem;
    };

    const Detail& get(std::int64_t id);
    void open(std::int64_t id);
    void subscribe(std::int64_t id, bool on);
    void clear();
}
