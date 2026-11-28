#include "app/music/NcmFile.h"

#include <core/crypto/crypto.hpp>
#include <nlohmann/json.hpp>

#include <fstream>
#include <span>
#include <vector>

namespace NcmFile {

    namespace {
        namespace crypto = b_music_base_ncm::crypto;

        constexpr std::uint8_t CORE_KEY[16] = {0x68, 0x7A, 0x48, 0x52, 0x41, 0x6D, 0x73, 0x6F,
                                               0x35, 0x6B, 0x49, 0x6E, 0x62, 0x61, 0x78, 0x57};
        constexpr std::uint8_t META_KEY[16] = {0x23, 0x31, 0x34, 0x6C, 0x6A, 0x6B, 0x5F, 0x21,
                                               0x5C, 0x5D, 0x26, 0x30, 0x55, 0x3C, 0x27, 0x28};
        constexpr std::string_view MAGIC = "CTENFDAM";
        constexpr std::string_view KEY_PREFIX = "neteasecloudmusic";
        constexpr std::string_view TAG_PREFIX = "163 key(Don't modify):";
        constexpr std::uint32_t LIMIT = 16u * 1024u * 1024u;

        std::uint32_t little(const std::uint8_t* bytes) {
            return (std::uint32_t) bytes[0] | ((std::uint32_t) bytes[1] << 8) | ((std::uint32_t) bytes[2] << 16) |
                    ((std::uint32_t) bytes[3] << 24);
        }

        bool readWord(std::ifstream& in, std::uint32_t& value) {
            std::uint8_t bytes[4];
            if (!in.read((char*) bytes, 4)) {
                return false;
            }
            value = little(bytes);
            return true;
        }

        std::array<std::uint8_t, 256> streamOf(const std::vector<std::uint8_t>& key) {
            std::array<std::uint8_t, 256> box{};
            for (int i = 0; i < 256; i++) {
                box[(size_t) i] = (std::uint8_t) i;
            }
            std::uint8_t last = 0;
            size_t offset = 0;
            for (int i = 0; i < 256; i++) {
                std::uint8_t swap = box[(size_t) i];
                std::uint8_t c = (std::uint8_t) (swap + last + key[offset]);
                offset = (offset + 1) % key.size();
                box[(size_t) i] = box[c];
                box[c] = swap;
                last = c;
            }
            std::array<std::uint8_t, 256> stream{};
            for (int i = 0; i < 256; i++) {
                std::uint8_t j = (std::uint8_t) i;
                stream[(size_t) i] = box[(std::uint8_t) (box[j] + box[(std::uint8_t) (box[j] + j)])];
            }
            return stream;
        }

        bool audible(const std::uint8_t* bytes) {
            bool id3 = bytes[0] == 'I' && bytes[1] == 'D' && bytes[2] == '3';
            bool flac = bytes[0] == 'f' && bytes[1] == 'L' && bytes[2] == 'a' && bytes[3] == 'C';
            bool mpeg = bytes[0] == 0xFF && (bytes[1] & 0xE0) == 0xE0;
            return id3 || flac || mpeg;
        }
    }

    std::string meta(std::string_view tag) {
        size_t found = tag.find(TAG_PREFIX);
        if (found == std::string_view::npos) {
            return std::string();
        }
        std::string_view encoded = tag.substr(found + TAG_PREFIX.size());
        size_t end = encoded.find_first_of(std::string_view("\0\r\n", 3));
        if (end != std::string_view::npos) {
            encoded = encoded.substr(0, end);
        }
        auto cipher = crypto::base64_decode(encoded);
        if (!cipher) {
            return std::string();
        }
        auto plain = crypto::aes_ecb_decrypt(std::span<const std::uint8_t>(META_KEY, 16), *cipher);
        if (!plain) {
            return std::string();
        }
        std::string text(plain->begin(), plain->end());
        size_t colon = text.find(':');
        if (colon == std::string::npos || colon > 16) {
            return std::string();
        }
        return text.substr(colon + 1);
    }

    std::string describe(const MusicSearch::Song& song, const std::string& format, std::int64_t bitrate) {
        nlohmann::json artists = nlohmann::json::array();
        for (size_t i = 0; i < song.artistNames.size(); i++) {
            artists.push_back(nlohmann::json::array(
                    {song.artistNames[i], i < song.artistIds.size() ? song.artistIds[i] : (std::int64_t) 0}));
        }
        nlohmann::json names = nlohmann::json::array();
        if (!song.translation.empty()) {
            names.push_back(song.translation);
        }
        nlohmann::json data = {
                {"musicId", song.id},          {"musicName", song.name}, {"artist", artists},
                {"albumId", song.albumId},     {"album", song.album},    {"albumPicDocId", ""},
                {"albumPic", song.cover},      {"bitrate", bitrate},     {"mp3DocId", ""},
                {"duration", song.durationMs}, {"mvId", song.mvId},      {"alias", nlohmann::json::array()},
                {"transNames", names},         {"format", format}};
        std::string plain = "music:" + data.dump();
        auto cipher = crypto::aes_ecb_encrypt(
                std::span<const std::uint8_t>(META_KEY, 16),
                std::span<const std::uint8_t>((const std::uint8_t*) plain.data(), plain.size()));
        if (!cipher) {
            return std::string();
        }
        return std::string(TAG_PREFIX) + crypto::base64_encode(*cipher);
    }

    std::optional<Header> read(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);
        char magic[8] = {};
        if (!in.read(magic, 8) || std::string_view(magic, 8) != MAGIC) {
            return std::nullopt;
        }
        in.seekg(2, std::ios::cur);
        std::uint32_t keyLength = 0;
        if (!readWord(in, keyLength) || keyLength == 0 || keyLength > LIMIT) {
            return std::nullopt;
        }
        std::vector<std::uint8_t> key(keyLength);
        if (!in.read((char*) key.data(), keyLength)) {
            return std::nullopt;
        }
        for (std::uint8_t& value : key) {
            value ^= 0x64;
        }
        auto plain = crypto::aes_ecb_decrypt(std::span<const std::uint8_t>(CORE_KEY, 16), key);
        if (!plain || plain->size() <= KEY_PREFIX.size()) {
            return std::nullopt;
        }
        Header header;
        header.stream =
                streamOf(std::vector<std::uint8_t>(plain->begin() + (std::ptrdiff_t) KEY_PREFIX.size(), plain->end()));
        std::uint32_t metaLength = 0;
        if (!readWord(in, metaLength) || metaLength > LIMIT) {
            return std::nullopt;
        }
        if (metaLength > 0) {
            std::string text(metaLength, '\0');
            if (!in.read(text.data(), metaLength)) {
                return std::nullopt;
            }
            for (char& value : text) {
                value = (char) (value ^ 0x63);
            }
            header.meta = meta(text);
        }
        std::uint8_t gap[9] = {};
        std::uint32_t image = 0;
        if (!in.read((char*) gap, 9) || !readWord(in, image) || image > LIMIT) {
            return std::nullopt;
        }
        std::int64_t start = (std::int64_t) in.tellg();
        std::uint32_t frame = little(gap + 5);
        std::int64_t candidates[2] = {start + image, start + frame};
        header.audio = candidates[0];
        for (std::int64_t candidate : candidates) {
            std::uint8_t probe[4] = {};
            in.clear();
            in.seekg(candidate);
            if (!in.read((char*) probe, 4)) {
                continue;
            }
            decrypt(header, 0, probe, 4);
            if (audible(probe)) {
                header.audio = candidate;
                break;
            }
        }
        return header;
    }

    void decrypt(const Header& header, std::int64_t offset, std::uint8_t* data, size_t size) {
        for (size_t i = 0; i < size; i++) {
            data[i] ^= header.stream[(size_t) ((offset + (std::int64_t) i + 1) & 0xFF)];
        }
    }
}
