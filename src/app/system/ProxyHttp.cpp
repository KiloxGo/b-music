#include "app/system/ProxyHttp.h"
#include "app/system/Config.h"
#include "app/system/Platform.h"

#include <curl/curl.h>

#include <atomic>

namespace ProxyHttp {

    namespace {
        constexpr const char* CONFIG_KEY = "systemProxy";
        constexpr long CONNECT_SECONDS = 10;
        constexpr long TOTAL_SECONDS = 30;

        std::atomic<bool> routed{true};

        size_t collect(char* data, size_t size, size_t count, void* user) {
            static_cast<std::string*>(user)->append(data, size * count);
            return size * count;
        }
    }

    void start() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
        routed = Config::data().value(CONFIG_KEY, true);
    }

    bool enabled() {
        return routed;
    }

    void setEnabled(bool on) {
        routed = on;
        Config::data()[CONFIG_KEY] = on;
        Config::save();
    }

    Response get(const std::string& url) {
        Response out;
        CURL* curl = curl_easy_init();
        if (curl == nullptr) {
            return out;
        }
        std::string proxy = routed ? Platform::systemProxy() : std::string();
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_PROXY, proxy.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, CONNECT_SECONDS);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, TOTAL_SECONDS);
        curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &collect);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &out.body);
        CURLcode code = curl_easy_perform(curl);
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &out.status);
        curl_easy_cleanup(curl);
        out.reached = code == CURLE_OK;
        if (!out.reached) {
            out.body.clear();
        }
        return out;
    }
}
