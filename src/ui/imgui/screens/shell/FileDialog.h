#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace FileDialog {

    struct Filter {
        std::string name;
        std::vector<std::string> extensions;
    };

    using Picked = std::function<void(const std::vector<std::filesystem::path>& paths)>;

    void openFiles(const std::string& title, const std::vector<Filter>& filters, bool multiple, Picked done);
    void openFolder(const std::string& title, Picked done);
    void poll();
}
