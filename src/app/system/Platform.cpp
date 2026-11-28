#include "app/system/Platform.h"

#include <cstdlib>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace Platform {

    namespace {
#ifndef _WIN32
        void spawn(const char* program, const std::string& argument, const char* flag) {
            std::string programText = program;
            std::string flagText = flag != nullptr ? flag : "";
            std::string argumentText = argument;
            char* argv[4] = {programText.data(), nullptr, nullptr, nullptr};
            if (flag != nullptr) {
                argv[1] = flagText.data();
                argv[2] = argumentText.data();
            } else {
                argv[1] = argumentText.data();
            }
            pid_t pid = 0;
            if (posix_spawnp(&pid, program, nullptr, nullptr, argv, environ) == 0) {
                int status = 0;
                waitpid(pid, &status, WNOHANG);
            }
        }
#endif
    }

    std::filesystem::path musicFolder() {
#ifdef _WIN32
        PWSTR raw = nullptr;
        std::filesystem::path out;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Music, 0, nullptr, &raw)) && raw != nullptr) {
            out = std::filesystem::path(raw);
        }
        if (raw != nullptr) {
            CoTaskMemFree(raw);
        }
        if (out.empty()) {
            const wchar_t* profile = _wgetenv(L"USERPROFILE");
            out = profile != nullptr ? std::filesystem::path(profile) / L"Music" : std::filesystem::current_path();
        }
        return out;
#else
        const char* home = std::getenv("HOME");
        return home != nullptr ? std::filesystem::path(home) / "Music" : std::filesystem::current_path();
#endif
    }

    void open(const std::filesystem::path& path) {
#ifdef _WIN32
        ShellExecuteW(nullptr, L"open", path.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
        spawn("/usr/bin/open", path.string(), nullptr);
#else
        spawn("xdg-open", path.string(), nullptr);
#endif
    }

    void reveal(const std::filesystem::path& path) {
#ifdef _WIN32
        HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        PIDLIST_ABSOLUTE item = ILCreateFromPathW(path.wstring().c_str());
        if (item != nullptr) {
            SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
            ILFree(item);
        } else {
            open(path.parent_path());
        }
        if (SUCCEEDED(com)) {
            CoUninitialize();
        }
#elif defined(__APPLE__)
        spawn("/usr/bin/open", path.string(), "-R");
#else
        open(path.parent_path());
#endif
    }
}
