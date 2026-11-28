#pragma once

#include <nlohmann/json.hpp>

#include <string>

namespace Json {

    inline bool boolean(const nlohmann::json& doc, const char* key, bool fallback = false) {
        if (!doc.is_object()) {
            return fallback;
        }
        auto it = doc.find(key);
        return it != doc.end() && it->is_boolean() ? it->get<bool>() : fallback;
    }

    inline int integer(const nlohmann::json& doc, const char* key, int fallback = 0) {
        if (!doc.is_object()) {
            return fallback;
        }
        auto it = doc.find(key);
        return it != doc.end() && it->is_number_integer() ? it->get<int>() : fallback;
    }

    inline std::string text(const nlohmann::json& doc, const char* key, const std::string& fallback = {}) {
        if (!doc.is_object()) {
            return fallback;
        }
        auto it = doc.find(key);
        return it != doc.end() && it->is_string() ? it->get<std::string>() : fallback;
    }
}
