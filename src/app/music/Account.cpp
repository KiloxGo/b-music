#include "app/music/Account.h"
#include "app/music/Library.h"
#include "app/music/MusicApi.h"
#include "app/system/Config.h"
#include "app/system/Json.h"

namespace Account {

    namespace {
        const char* const IMPORTED = "sessionImported";

        Profile current;
        bool checking = false;

        Profile profileOf(const b_music_base_ncm::LoginProfile& login) {
            Profile out;
            out.userId = login.user_id();
            out.nickname = login.nickname();
            out.avatar = login.avatar_url();
            return out;
        }
    }

    bool signedIn() {
        return current.userId > 0;
    }

    bool restoring() {
        return checking;
    }

    const Profile& profile() {
        return current;
    }

    void start() {
        if (!MusicApi::ready() || !MusicApi::hasSession()) {
            return;
        }
        checking = true;
        MusicApi::request<b_music_base_ncm::LoginProfile>(
                [](MusicApi::Client& client) { return client.get_login_status(); },
                [](MusicApi::Result<b_music_base_ncm::LoginProfile> result) {
                    checking = false;
                    if (result && result->is_login && result->user_id() > 0) {
                        current = profileOf(*result);
                        Library::refresh();
                    }
                });
    }

    void stop() {
        if (signedIn()) {
            MusicApi::saveSession();
        }
    }

    void signIn(const b_music_base_ncm::LoginProfile& login, bool imported) {
        current = profileOf(login);
        Config::data()[IMPORTED] = imported;
        Config::save();
        MusicApi::saveSession();
        Library::refresh();
    }

    void signOut() {
        if (!signedIn()) {
            return;
        }
        bool imported = Json::boolean(Config::data(), IMPORTED);
        current = {};
        Library::clear();
        Config::data().erase(IMPORTED);
        Config::save();
        MusicApi::endSession(!imported);
    }
}
