#include "app/system/Config.h"
#include "app/system/Files.h"
#include "app/system/Paths.h"

#include <optional>
#include <string>

namespace Config {

    namespace {
        nlohmann::json doc;
        bool loaded = false;
        bool empty = false;
    }

    nlohmann::json& data() {
        if (!loaded) {
            loaded = true;
            std::optional<std::string> stored = Files::read(Paths::configFile());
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
        return Files::write(Paths::configFile(), data().dump(2));
    }
}
