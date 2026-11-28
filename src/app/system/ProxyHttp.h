#pragma once

#include <string>

namespace ProxyHttp {

    struct Response {
        bool reached = false;
        long status = 0;
        std::string body;
    };

    void start();
    bool enabled();
    void setEnabled(bool on);
    Response get(const std::string& url);
}
