#pragma once

#include <core/base/types.hpp>

#include <cstdint>
#include <string>

namespace Account {

    struct Profile {
        std::int64_t userId = 0;
        std::string nickname;
        std::string avatar;
        std::string detail;
    };

    bool signedIn();
    bool restoring();
    const Profile& profile();
    void start();
    void stop();
    void signIn(const b_music_base_ncm::LoginProfile& login, bool imported);
    void signOut();
}
