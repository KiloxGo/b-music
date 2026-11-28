#pragma once

#include "app/music/NcmFile.h"
#include "app/player/ByteSource.h"

#include <cstdio>
#include <filesystem>
#include <optional>

class FileStream : public ByteSource {
public:
    explicit FileStream(const std::filesystem::path& path);
    ~FileStream() override;
    FileStream(const FileStream&) = delete;
    FileStream& operator=(const FileStream&) = delete;

    int read(std::uint8_t* buffer, int size) override;
    std::int64_t seek(std::int64_t offset, int whence) override;
    std::int64_t size() override;
    float buffered() override;
    bool failed() override;
    void abort() override;

private:
    std::FILE* file = nullptr;
    std::optional<NcmFile::Header> ncm;
    std::int64_t base = 0;
    std::int64_t length = 0;
    std::int64_t position = 0;
    bool failure = false;
};
