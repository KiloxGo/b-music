#pragma once

#include <string>

namespace Login {

    enum class QrStage { Idle, Loading, Waiting, Scanned, Expired, Failed };

    struct QrState {
        QrStage stage = QrStage::Idle;
        std::string link;
        std::string nickname;
        std::string avatar;
    };

    const QrState& qr();
    void startQr();
    void stopQr();

    void sendSms(const std::string& phone);
    bool sending();
    int smsCooldown();

    void withPassword(const std::string& phone, const std::string& password);
    void withCaptcha(const std::string& phone, const std::string& captcha);
    void withEmail(const std::string& email, const std::string& password);
    struct LocalAccount {
        bool found = false;
        std::string nickname;
        std::string avatar;
    };

    bool canImport();
    const LocalAccount& localAccount();
    void findLocalAccount();
    void importClient();

    bool busy();
    const std::string& problem();
    void report(const std::string& message);
    void clearProblem();
    void poll();
    void stop();
}
