#include "app/music/Downloads.h"
#include "app/music/AudioTags.h"
#include "app/music/MusicApi.h"
#include "app/player/Player.h"
#include "app/system/Config.h"
#include "app/system/Files.h"
#include "app/system/Notices.h"
#include "app/system/Paths.h"
#include "app/system/Platform.h"
#include "app/system/TaskThreads.h"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <utility>

namespace Downloads {

    namespace {
        constexpr int PARALLEL = 3;
        constexpr double SAMPLE_SECONDS = 1.0;
        constexpr size_t NAME_LIMIT = 120;
        const char* const LEVELS[] = {"standard", "higher",   "exhigh", "lossless",
                                      "hires",    "jyeffect", "sky",    "jymaster"};

        enum Phase { PHASE_RUNNING, PHASE_TAGGING, PHASE_DONE, PHASE_FAILED, PHASE_CANCELLED };

        struct Progress {
            std::atomic<std::int64_t> done{0};
            std::atomic<std::int64_t> total{0};
            std::atomic<bool> cancel{false};
            std::atomic<int> phase{PHASE_RUNNING};
            std::mutex lock;
            std::string error;
            std::string path;
        };

        std::vector<Task> list;
        std::unordered_map<std::uint64_t, std::shared_ptr<Progress>> active;
        std::unordered_map<std::uint64_t, std::int64_t> lastBytes;
        std::vector<float> samples;
        std::unique_ptr<TaskThreads> threads;
        std::uint64_t nextId = 1;
        int generation = 0;
        double currentSpeed = 0.0;
        std::int64_t windowBytes = 0;
        std::chrono::steady_clock::time_point windowStart = std::chrono::steady_clock::now();
        bool loaded = false;

        std::int64_t now() {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                    .count();
        }

        std::filesystem::path fromUtf8(const std::string& text) {
            return std::filesystem::path(std::u8string(text.begin(), text.end()));
        }

        std::string toUtf8(const std::filesystem::path& path) {
            std::u8string text = path.u8string();
            return std::string(text.begin(), text.end());
        }

        std::filesystem::path record() {
            return Paths::dataDirectory() / "downloads.json";
        }

        Task* find(std::uint64_t id) {
            auto found = std::find_if(list.begin(), list.end(), [id](const Task& task) { return task.id == id; });
            return found == list.end() ? nullptr : &*found;
        }

        nlohmann::json songJson(const MusicSearch::Song& song) {
            return {{"id", song.id},
                    {"name", song.name},
                    {"artists", song.artists},
                    {"artistIds", song.artistIds},
                    {"artistNames", song.artistNames},
                    {"translation", song.translation},
                    {"album", song.album},
                    {"albumId", song.albumId},
                    {"mvId", song.mvId},
                    {"cover", song.cover},
                    {"durationMs", song.durationMs}};
        }

        MusicSearch::Song songOf(const nlohmann::json& data) {
            MusicSearch::Song song;
            song.id = data.value("id", (std::int64_t) 0);
            song.name = data.value("name", std::string());
            song.artists = data.value("artists", std::string());
            if (data.contains("artistIds") && data["artistIds"].is_array()) {
                song.artistIds = data["artistIds"].get<std::vector<std::int64_t>>();
            }
            if (data.contains("artistNames") && data["artistNames"].is_array()) {
                song.artistNames = data["artistNames"].get<std::vector<std::string>>();
            }
            song.translation = data.value("translation", std::string());
            song.album = data.value("album", std::string());
            song.albumId = data.value("albumId", (std::int64_t) 0);
            song.mvId = data.value("mvId", (std::int64_t) 0);
            song.cover = data.value("cover", std::string());
            song.durationMs = data.value("durationMs", (std::int64_t) 0);
            return song;
        }

        void save() {
            nlohmann::json items = nlohmann::json::array();
            for (const Task& task : list) {
                if (task.state != State::Done) {
                    continue;
                }
                items.push_back({{"song", songJson(task.song)},
                                 {"path", task.path},
                                 {"size", task.total},
                                 {"quality", task.quality},
                                 {"finished", task.finished}});
            }
            Files::write(record(), items.dump());
        }

        void load() {
            if (loaded) {
                return;
            }
            loaded = true;
            std::optional<std::string> text = Files::read(record());
            if (!text) {
                return;
            }
            nlohmann::json items = nlohmann::json::parse(*text, nullptr, false);
            if (!items.is_array()) {
                return;
            }
            for (const nlohmann::json& item : items) {
                if (!item.is_object() || !item.contains("song")) {
                    continue;
                }
                Task task;
                task.id = nextId++;
                task.song = songOf(item["song"]);
                task.path = item.value("path", std::string());
                task.total = item.value("size", (std::int64_t) 0);
                task.done = task.total;
                task.quality = item.value("quality", 0);
                task.finished = item.value("finished", (std::int64_t) 0);
                task.state = State::Done;
                std::error_code error;
                if (task.song.id > 0 && !task.path.empty() && std::filesystem::exists(fromUtf8(task.path), error)) {
                    list.push_back(std::move(task));
                }
            }
        }

        std::string clean(const std::string& text) {
            std::string out;
            for (char c : text) {
                unsigned char byte = (unsigned char) c;
                bool bad = byte < 0x20 || c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' ||
                        c == '|' || c == '?' || c == '*';
                out += bad ? '_' : c;
            }
            while (!out.empty() && (out.back() == ' ' || out.back() == '.')) {
                out.pop_back();
            }
            if (out.size() > NAME_LIMIT) {
                size_t cut = NAME_LIMIT;
                while (cut > 0 && ((unsigned char) out[cut] & 0xC0) == 0x80) {
                    cut--;
                }
                out.resize(cut);
            }
            return out.empty() ? std::string("未命名") : out;
        }

        std::filesystem::path target(const MusicSearch::Song& song, const std::string& extension) {
            std::string base = clean(song.artists.empty() ? song.name : song.artists + " - " + song.name);
            std::filesystem::path dir = folder();
            std::filesystem::path path = dir / fromUtf8(base + "." + extension);
            std::error_code error;
            for (int n = 2; std::filesystem::exists(path, error) && n < 1000; n++) {
                path = dir / fromUtf8(base + " (" + std::to_string(n) + ")." + extension);
            }
            return path;
        }

        int qualityOf(const std::string& level, int fallback) {
            for (int i = 0; i < (int) (sizeof(LEVELS) / sizeof(LEVELS[0])); i++) {
                if (level == LEVELS[i]) {
                    return i;
                }
            }
            return fallback;
        }

        std::string extensionOf(const b_music_base_ncm::PlayUrlInfo& info) {
            std::string type = info.type;
            for (char& c : type) {
                c = (char) std::tolower((unsigned char) c);
            }
            if (type == "mp3" || type == "flac" || type == "m4a") {
                return type;
            }
            std::string url = info.url.substr(0, info.url.find('?'));
            size_t dot = url.find_last_of('.');
            std::string guess = dot == std::string::npos ? std::string() : url.substr(dot + 1);
            if (guess == "mp3" || guess == "flac" || guess == "m4a") {
                return guess;
            }
            return "mp3";
        }

        size_t onWrite(char* data, size_t size, size_t count, void* user) {
            std::ofstream* out = (std::ofstream*) user;
            out->write(data, (std::streamsize) (size * count));
            return *out ? size * count : 0;
        }

        size_t onMemory(char* data, size_t size, size_t count, void* user) {
            std::string* out = (std::string*) user;
            if (out->size() > (8u << 20)) {
                return 0;
            }
            out->append(data, size * count);
            return size * count;
        }

        int onProgress(void* user, curl_off_t total, curl_off_t now, curl_off_t, curl_off_t) {
            Progress* progress = (Progress*) user;
            if (total > 0) {
                progress->total.store((std::int64_t) total);
            }
            progress->done.store((std::int64_t) now);
            return progress->cancel.load() ? 1 : 0;
        }

        void configure(CURL* curl, const std::string& url) {
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
            curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 256L);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
            curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");
        }

        std::string fetchCover(const std::string& url) {
            if (url.empty()) {
                return std::string();
            }
            std::string sized = url + (url.find('?') == std::string::npos ? "?" : "&") + "param=800y800";
            CURL* curl = curl_easy_init();
            if (curl == nullptr) {
                return std::string();
            }
            std::string body;
            configure(curl, sized);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &onMemory);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
            CURLcode code = curl_easy_perform(curl);
            long status = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
            curl_easy_cleanup(curl);
            return code == CURLE_OK && status < 400 ? body : std::string();
        }

        void fail(const std::shared_ptr<Progress>& progress, const std::string& error) {
            std::lock_guard<std::mutex> guard(progress->lock);
            progress->error = error;
            progress->phase.store(PHASE_FAILED);
        }

        void transfer(std::shared_ptr<Progress> progress, std::string url, std::filesystem::path path,
                      AudioTags::Info info, std::string cover) {
            std::filesystem::path part = path;
            part += ".part";
            std::error_code error;
            std::filesystem::create_directories(path.parent_path(), error);
            bool ok = false;
            long status = 0;
            {
                std::ofstream out(part, std::ios::binary | std::ios::trunc);
                if (!out) {
                    fail(progress, "无法写入下载文件夹");
                    return;
                }
                CURL* curl = curl_easy_init();
                if (curl == nullptr) {
                    fail(progress, "网络初始化失败");
                    return;
                }
                configure(curl, url);
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &onWrite);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &out);
                curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
                curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, &onProgress);
                curl_easy_setopt(curl, CURLOPT_XFERINFODATA, progress.get());
                CURLcode code = curl_easy_perform(curl);
                curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
                curl_easy_cleanup(curl);
                out.flush();
                ok = code == CURLE_OK && status < 400 && (bool) out;
            }
            if (progress->cancel.load()) {
                std::filesystem::remove(part, error);
                progress->phase.store(PHASE_CANCELLED);
                return;
            }
            if (!ok) {
                std::filesystem::remove(part, error);
                fail(progress, status >= 400 ? "服务器拒绝了下载请求" : "下载中断，请重试");
                return;
            }
            progress->phase.store(PHASE_TAGGING);
            info.cover = fetchCover(cover);
            if (!AudioTags::write(part, path, info)) {
                std::filesystem::rename(part, path, error);
                if (error) {
                    fail(progress, "无法保存文件");
                    return;
                }
            } else {
                std::filesystem::remove(part, error);
            }
            {
                std::lock_guard<std::mutex> guard(progress->lock);
                progress->path = toUtf8(path);
            }
            progress->phase.store(PHASE_DONE);
        }

        int running() {
            int count = 0;
            for (const Task& task : list) {
                if (task.state == State::Resolving || task.state == State::Running || task.state == State::Tagging) {
                    count++;
                }
            }
            return count;
        }

        void begin(Task& task) {
            task.state = State::Resolving;
            task.error.clear();
            task.done = 0;
            task.total = 0;
            std::uint64_t id = task.id;
            std::int64_t song = task.song.id;
            int quality = task.quality;
            int serial = generation;
            MusicApi::request<b_music_base_ncm::PlayUrlInfo>(
                    [song, quality](MusicApi::Client& client) -> MusicApi::Result<b_music_base_ncm::PlayUrlInfo> {
                        auto level = (b_music_base_ncm::AudioLevel) quality;
                        std::string_view encode = quality >= (int) Player::Quality::Lossless ? "flac" : "mp3";
                        auto direct = client.get_song_download_url(song, level, encode);
                        if (direct && !direct->url.empty() && !direct->free_trial) {
                            return direct;
                        }
                        std::int64_t ids[1] = {song};
                        auto played = client.get_songs_play_url(std::span<const std::int64_t>(ids, 1), level, encode);
                        if (played && !played->empty() && !played->front().url.empty()) {
                            return played->front();
                        }
                        if (direct) {
                            return direct;
                        }
                        return direct.error();
                    },
                    [id, serial](MusicApi::Result<b_music_base_ncm::PlayUrlInfo> result) {
                        if (serial != generation) {
                            return;
                        }
                        Task* task = find(id);
                        if (task == nullptr || task->state != State::Resolving) {
                            return;
                        }
                        if (!result || result->url.empty()) {
                            task->state = State::Failed;
                            task->error =
                                    !result ? MusicApi::describe(result.error()) : std::string("没有可下载的音源");
                            return;
                        }
                        if (result->free_trial) {
                            task->state = State::Failed;
                            task->error = "只能试听片段，无法下载";
                            return;
                        }
                        task->quality = qualityOf(result->level, task->quality);
                        task->total = result->size;
                        task->state = State::Running;
                        auto progress = std::make_shared<Progress>();
                        progress->total.store(result->size);
                        active[id] = progress;
                        lastBytes[id] = 0;
                        AudioTags::Info info;
                        info.title = task->song.name;
                        info.artists = task->song.artistNames;
                        if (info.artists.empty() && !task->song.artists.empty()) {
                            info.artists.push_back(task->song.artists);
                        }
                        info.album = task->song.album;
                        std::filesystem::path path = target(task->song, extensionOf(*result));
                        if (!threads) {
                            threads = std::make_unique<TaskThreads>();
                        }
                        threads->start([progress, url = result->url, path, info, cover = task->song.cover]() mutable {
                            transfer(std::move(progress), std::move(url), std::move(path), std::move(info),
                                     std::move(cover));
                        });
                    });
        }

        void queue(const MusicSearch::Song& song) {
            if (song.id <= 0) {
                return;
            }
            for (const Task& task : list) {
                if (task.song.id == song.id && task.state != State::Failed && task.state != State::Cancelled) {
                    return;
                }
            }
            list.erase(std::remove_if(list.begin(), list.end(),
                                      [&song](const Task& task) {
                                          return task.song.id == song.id &&
                                                  (task.state == State::Failed || task.state == State::Cancelled);
                                      }),
                       list.end());
            Task task;
            task.id = nextId++;
            task.song = song;
            int preferred = Config::data().value("downloadQuality", -1);
            task.quality = preferred >= 0 && preferred < Player::QUALITY_COUNT ? preferred : (int) Player::quality();
            list.push_back(std::move(task));
        }
    }

    const std::vector<Task>& tasks() {
        load();
        return list;
    }

    void add(const MusicSearch::Song& song) {
        load();
        size_t before = list.size();
        queue(song);
        if (list.size() > before) {
            Notices::add(Notices::Kind::Info, "已加入下载队列", 2000);
        } else {
            Notices::add(Notices::Kind::Info, downloaded(song.id) ? "这首歌已经下载过了" : "这首歌已在下载队列中",
                         2000);
        }
    }

    void add(const std::vector<MusicSearch::Song>& songs) {
        load();
        size_t before = list.size();
        for (const MusicSearch::Song& song : songs) {
            queue(song);
        }
        size_t added = list.size() - before;
        Notices::add(Notices::Kind::Info,
                     added > 0 ? "已加入下载队列 " + std::to_string(added) + " 首"
                               : std::string("这些歌都已下载或在队列中"),
                     2000);
    }

    void cancel(std::uint64_t id) {
        Task* task = find(id);
        if (task == nullptr) {
            return;
        }
        auto found = active.find(id);
        if (found != active.end()) {
            found->second->cancel.store(true);
        }
        if (task->state == State::Queued || task->state == State::Resolving) {
            task->state = State::Cancelled;
        }
    }

    void retry(std::uint64_t id) {
        Task* task = find(id);
        if (task != nullptr && (task->state == State::Failed || task->state == State::Cancelled)) {
            task->state = State::Queued;
            task->error.clear();
            task->done = 0;
        }
    }

    void remove(std::uint64_t id) {
        cancel(id);
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [id](const Task& task) {
                                      return task.id == id && task.state != State::Running &&
                                              task.state != State::Tagging;
                                  }),
                   list.end());
        save();
    }

    void clearFinished() {
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [](const Task& task) {
                                      return task.state == State::Failed || task.state == State::Cancelled;
                                  }),
                   list.end());
    }

    bool downloaded(std::int64_t song) {
        load();
        return std::any_of(list.begin(), list.end(),
                           [song](const Task& task) { return task.song.id == song && task.state == State::Done; });
    }

    bool pending(std::int64_t song) {
        return std::any_of(list.begin(), list.end(), [song](const Task& task) {
            return task.song.id == song && task.state != State::Done && task.state != State::Failed &&
                    task.state != State::Cancelled;
        });
    }

    const std::vector<float>& history() {
        return samples;
    }

    double speed() {
        return currentSpeed;
    }

    std::filesystem::path folder() {
        nlohmann::json& data = Config::data();
        std::string custom = data.value("downloadFolder", std::string());
        if (!custom.empty()) {
            return fromUtf8(custom);
        }
        return Platform::musicFolder() / "B Music";
    }

    void reveal(std::uint64_t id) {
        Task* task = find(id);
        if (task == nullptr || task->path.empty()) {
            return;
        }
        std::filesystem::path path = fromUtf8(task->path);
        std::error_code error;
        if (!std::filesystem::exists(path, error)) {
            Notices::add(Notices::Kind::Failed, "文件已经不在了", 3000);
            return;
        }
        Platform::reveal(path);
    }

    void openFolder() {
        std::filesystem::path path = folder();
        std::error_code error;
        std::filesystem::create_directories(path, error);
        Platform::open(path);
    }

    void start() {
        load();
    }

    void poll() {
        if (!loaded) {
            return;
        }
        for (auto it = active.begin(); it != active.end();) {
            Task* task = find(it->first);
            std::shared_ptr<Progress> progress = it->second;
            std::int64_t done = progress->done.load();
            std::int64_t previous = lastBytes[it->first];
            if (done > previous) {
                windowBytes += done - previous;
            }
            lastBytes[it->first] = done;
            int phase = progress->phase.load();
            if (task != nullptr) {
                task->done = done;
                std::int64_t total = progress->total.load();
                if (total > 0) {
                    task->total = total;
                }
                if (phase == PHASE_TAGGING) {
                    task->state = State::Tagging;
                }
            }
            if (phase == PHASE_DONE || phase == PHASE_FAILED || phase == PHASE_CANCELLED) {
                if (task != nullptr) {
                    std::lock_guard<std::mutex> guard(progress->lock);
                    if (phase == PHASE_DONE) {
                        task->state = State::Done;
                        task->path = progress->path;
                        task->done = task->total = std::max(task->total, done);
                        task->finished = now();
                        task->speed = 0.0;
                    } else if (phase == PHASE_FAILED) {
                        task->state = State::Failed;
                        task->error = progress->error;
                    } else {
                        task->state = State::Cancelled;
                    }
                }
                lastBytes.erase(it->first);
                it = active.erase(it);
                if (phase == PHASE_DONE) {
                    save();
                }
                continue;
            }
            ++it;
        }
        auto clock = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(clock - windowStart).count();
        if (elapsed >= SAMPLE_SECONDS) {
            currentSpeed = (double) windowBytes / elapsed;
            bool busy = !active.empty();
            if (busy || !samples.empty()) {
                samples.push_back((float) currentSpeed);
                if (samples.size() > HISTORY) {
                    samples.erase(samples.begin());
                }
            }
            if (!busy && std::all_of(samples.begin(), samples.end(), [](float value) { return value <= 0.0f; })) {
                samples.clear();
            }
            std::int64_t share = active.empty() ? 0 : windowBytes / (std::int64_t) active.size();
            for (Task& task : list) {
                if (task.state == State::Running) {
                    task.speed = (double) share / elapsed;
                }
            }
            windowBytes = 0;
            windowStart = clock;
        }
        if (threads) {
            threads->reap();
        }
        if (!MusicApi::ready()) {
            return;
        }
        int slots = PARALLEL - running();
        for (Task& task : list) {
            if (slots <= 0) {
                break;
            }
            if (task.state == State::Queued) {
                begin(task);
                slots--;
            }
        }
    }

    void stop() {
        ++generation;
        for (auto& [id, progress] : active) {
            progress->cancel.store(true);
        }
        if (threads) {
            threads->joinAll();
            threads.reset();
        }
        active.clear();
    }
}
