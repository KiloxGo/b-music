#pragma once

#include <optional>
#include <string>

namespace Store {

    std::optional<std::string> load(const std::string& name);
    bool save(const std::string& name, const std::string& data, bool text);
    bool remove(const std::string& name);
    std::optional<std::string> protect(const std::string& plain);
    std::optional<std::string> unprotect(const std::string& sealed);
}
