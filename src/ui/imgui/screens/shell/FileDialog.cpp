#include "ui/imgui/screens/shell/FileDialog.h"

#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>
#else
#include <SDL3/SDL_dialog.h>
#endif

namespace FileDialog {

    namespace {
        std::mutex lock;
        std::vector<std::function<void()>> ready;
        bool showing = false;

        void deliver(Picked done, std::vector<std::filesystem::path> paths) {
            std::lock_guard<std::mutex> guard(lock);
            showing = false;
            ready.push_back([done = std::move(done), paths = std::move(paths)] {
                if (done && !paths.empty()) {
                    done(paths);
                }
            });
        }

        bool claim() {
            std::lock_guard<std::mutex> guard(lock);
            if (showing) {
                return false;
            }
            showing = true;
            return true;
        }

#ifdef _WIN32
        std::wstring wide(const std::string& text) {
            if (text.empty()) {
                return std::wstring();
            }
            int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int) text.size(), nullptr, 0);
            std::wstring out((size_t) length, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), (int) text.size(), out.data(), length);
            return out;
        }

        void show(HWND owner, std::string title, std::vector<Filter> filters, bool multiple, bool folder, Picked done) {
            std::vector<std::filesystem::path> picked;
            HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
            IFileOpenDialog* dialog = nullptr;
            if (SUCCEEDED(
                        CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
                DWORD options = 0;
                dialog->GetOptions(&options);
                options |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
                if (folder) {
                    options |= FOS_PICKFOLDERS;
                } else {
                    options |= FOS_FILEMUSTEXIST;
                }
                if (multiple) {
                    options |= FOS_ALLOWMULTISELECT;
                }
                dialog->SetOptions(options);
                std::wstring caption = wide(title);
                dialog->SetTitle(caption.c_str());
                std::vector<std::wstring> names;
                std::vector<std::wstring> patterns;
                for (const Filter& filter : filters) {
                    std::string pattern;
                    for (const std::string& extension : filter.extensions) {
                        pattern += (pattern.empty() ? "*." : ";*.") + extension;
                    }
                    names.push_back(wide(filter.name));
                    patterns.push_back(wide(pattern));
                }
                std::vector<COMDLG_FILTERSPEC> specs;
                for (size_t i = 0; i < names.size(); i++) {
                    specs.push_back({names[i].c_str(), patterns[i].c_str()});
                }
                if (!specs.empty() && !folder) {
                    dialog->SetFileTypes((UINT) specs.size(), specs.data());
                }
                if (SUCCEEDED(dialog->Show(owner))) {
                    IShellItemArray* items = nullptr;
                    if (SUCCEEDED(dialog->GetResults(&items)) && items != nullptr) {
                        DWORD count = 0;
                        items->GetCount(&count);
                        for (DWORD i = 0; i < count; i++) {
                            IShellItem* item = nullptr;
                            if (SUCCEEDED(items->GetItemAt(i, &item)) && item != nullptr) {
                                PWSTR path = nullptr;
                                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path != nullptr) {
                                    picked.emplace_back(path);
                                    CoTaskMemFree(path);
                                }
                                item->Release();
                            }
                        }
                        items->Release();
                    }
                }
                dialog->Release();
            }
            if (SUCCEEDED(init)) {
                CoUninitialize();
            }
            deliver(std::move(done), std::move(picked));
        }

        void start(const std::string& title, const std::vector<Filter>& filters, bool multiple, bool folder,
                   Picked done) {
            if (!claim()) {
                return;
            }
            HWND owner = GetActiveWindow();
            std::thread(show, owner, title, filters, multiple, folder, std::move(done)).detach();
        }
#else
        struct Request {
            Picked done;
            std::vector<std::string> names;
            std::vector<std::string> patterns;
            std::vector<SDL_DialogFileFilter> filters;
        };

        void SDLCALL finished(void* user, const char* const* list, int) {
            std::unique_ptr<Request> request((Request*) user);
            std::vector<std::filesystem::path> picked;
            if (list != nullptr) {
                for (const char* const* entry = list; *entry != nullptr; entry++) {
                    std::string text = *entry;
                    picked.emplace_back(std::u8string(text.begin(), text.end()));
                }
            }
            deliver(std::move(request->done), std::move(picked));
        }

        void start(const std::string& title, const std::vector<Filter>& filters, bool multiple, bool folder,
                   Picked done) {
            (void) title;
            if (!claim()) {
                return;
            }
            auto request = std::make_unique<Request>();
            request->done = std::move(done);
            for (const Filter& filter : filters) {
                std::string pattern;
                for (const std::string& extension : filter.extensions) {
                    pattern += (pattern.empty() ? "" : ";") + extension;
                }
                request->names.push_back(filter.name);
                request->patterns.push_back(pattern);
            }
            for (size_t i = 0; i < request->names.size(); i++) {
                request->filters.push_back({request->names[i].c_str(), request->patterns[i].c_str()});
            }
            Request* raw = request.release();
            if (folder) {
                SDL_ShowOpenFolderDialog(finished, raw, nullptr, nullptr, multiple);
            } else {
                SDL_ShowOpenFileDialog(finished, raw, nullptr, raw->filters.empty() ? nullptr : raw->filters.data(),
                                       (int) raw->filters.size(), nullptr, multiple);
            }
        }
#endif
    }

    void openFiles(const std::string& title, const std::vector<Filter>& filters, bool multiple, Picked done) {
        start(title, filters, multiple, false, std::move(done));
    }

    void openFolder(const std::string& title, Picked done) {
        start(title, {}, false, true, std::move(done));
    }

    void poll() {
        std::vector<std::function<void()>> due;
        {
            std::lock_guard<std::mutex> guard(lock);
            due.swap(ready);
        }
        for (const std::function<void()>& task : due) {
            task();
        }
    }
}
