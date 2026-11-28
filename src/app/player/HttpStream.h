#pragma once

#include "app/player/ByteSource.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class HttpStream : public ByteSource {
public:
    HttpStream(std::string url, std::int64_t expected);
    ~HttpStream() override;
    HttpStream(const HttpStream&) = delete;
    HttpStream& operator=(const HttpStream&) = delete;

    static void purge();

    int read(std::uint8_t* buffer, int size) override;
    std::int64_t seek(std::int64_t offset, int whence) override;
    std::int64_t size() override;
    float buffered() override;
    bool failed() override;
    void abort() override;

private:
    struct Transfer;

    void run();
    bool transfer(std::int64_t start, long& status);
    void resize(std::int64_t length);
    std::int64_t chunkLength(size_t chunk) const;
    std::int64_t nextMissing(std::int64_t from) const;
    bool available(std::int64_t offset) const;
    bool farAway() const;
    void mark(std::int64_t offset, std::int64_t length);

    static size_t onHeader(char* data, size_t size, size_t count, void* user);
    static size_t onWrite(char* data, size_t size, size_t count, void* user);
    static int onProgress(void* user, long long total, long long now, long long upTotal, long long upNow);

    std::string url;
    std::filesystem::path path;
    std::FILE* file = nullptr;
    mutable std::mutex lock;
    std::condition_variable changed;
    std::vector<std::int64_t> filled;
    std::int64_t total = -1;
    std::int64_t position = 0;
    std::int64_t cursor = -1;
    bool failure = false;
    std::atomic<bool> stopping{false};
    std::atomic<bool> restart{false};
    std::thread worker;
};
