#include "app/music/MusicApi.h"
#include "app/system/Store.h"

#include <optional>

namespace MusicApi {

    namespace {
        const char* const SESSION = "Session";

        std::unique_ptr<Client> instance;
        std::unique_ptr<AsyncTasks> tasks;

        void restoreSession() {
            std::optional<std::string> sealed = Store::load(SESSION);
            if (!sealed) {
                return;
            }
            std::optional<std::string> json = Store::unprotect(*sealed);
            if (!json || !instance->cookies().import_session_json(*json)) {
                Store::remove(SESSION);
            }
        }
    }

    void start() {
        if (instance) {
            return;
        }
        instance = std::make_unique<Client>(b_music_base_ncm::ClientConfig{});
        tasks = std::make_unique<AsyncTasks>();
        restoreSession();
    }

    void poll() {
        if (tasks) {
            tasks->poll();
        }
    }

    void stop() {
        if (tasks) {
            tasks->stop();
            tasks.reset();
        }
        instance.reset();
    }

    bool ready() {
        return instance != nullptr;
    }

    Client& client() {
        return *instance;
    }

    void post(Work work, AsyncTasks::Failure fail) {
        if (!instance || !tasks || !work) {
            return;
        }
        Client* target = instance.get();
        tasks->run([target, work = std::move(work)](std::stop_token stop) { return work(*target, stop); },
                   std::move(fail));
    }

    bool hasSession() {
        return instance && instance->cookies().cookie_value("MUSIC_U").has_value();
    }

    std::string describe(const b_music_base_ncm::Error& error) {
        switch (error.code) {
            case b_music_base_ncm::Errc::NetworkFailure: return "网络连接失败，请检查网络后重试";
            case b_music_base_ncm::Errc::HttpStatusError: return "服务器暂时无法访问，请稍后重试";
            default: return "请求失败，请稍后重试";
        }
    }

    void saveSession() {
        if (!hasSession()) {
            return;
        }
        if (std::optional<std::string> sealed = Store::protect(instance->cookies().export_session_json())) {
            Store::save(SESSION, *sealed, false);
        }
    }

    void endSession(bool logout) {
        Store::remove(SESSION);
        post(
                [logout](Client& client, std::stop_token) -> AsyncTasks::Continuation {
                    if (logout) {
                        (void) client.logout();
                    }
                    client.cookies().clear();
                    client.cookies().init_defaults();
                    return nullptr;
                },
                nullptr);
    }
}
