#include "app/system/Config.h"
#include "app/system/Store.h"

#include <optional>
#include <string>

namespace Config {

    namespace {
        const char* const STORE_NAME = "Config";

        nlohmann::json doc;
        bool loaded = false;
        bool empty = false;
    }

    nlohmann::json& data() {
        if (!loaded) {
            loaded = true;
            std::optional<std::string> stored = Store::load(STORE_NAME);
            empty = !stored.has_value();
            if (stored) {
                doc = nlohmann::json::parse(*stored, nullptr, false);
            }
            if (!doc.is_object()) {
                doc = nlohmann::json::object();
            }
        }
        return doc;
    }

    bool fresh() {
        data();
        return empty;
    }

    bool save() {
        return Store::save(STORE_NAME, data().dump(), true);
    }
}
