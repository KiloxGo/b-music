#include "app/music/AudioTags.h"

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace AudioTags {

    namespace {
        using Bytes = std::string;

        std::u16string utf16(const std::string& text) {
            std::u16string out;
            for (size_t i = 0; i < text.size();) {
                unsigned char lead = (unsigned char) text[i];
                char32_t code = 0;
                int extra = 0;
                if (lead < 0x80) {
                    code = lead;
                } else if ((lead >> 5) == 0x6) {
                    code = lead & 0x1F;
                    extra = 1;
                } else if ((lead >> 4) == 0xE) {
                    code = lead & 0x0F;
                    extra = 2;
                } else if ((lead >> 3) == 0x1E) {
                    code = lead & 0x07;
                    extra = 3;
                } else {
                    i++;
                    continue;
                }
                if (i + (size_t) extra >= text.size()) {
                    break;
                }
                for (int k = 1; k <= extra; k++) {
                    code = (code << 6) | ((unsigned char) text[i + (size_t) k] & 0x3F);
                }
                i += (size_t) extra + 1;
                if (code >= 0x10000) {
                    code -= 0x10000;
                    out.push_back((char16_t) (0xD800 + (code >> 10)));
                    out.push_back((char16_t) (0xDC00 + (code & 0x3FF)));
                } else {
                    out.push_back((char16_t) code);
                }
            }
            return out;
        }

        void bigEndian(Bytes& out, std::uint32_t value, int bytes) {
            for (int i = bytes - 1; i >= 0; i--) {
                out.push_back((char) ((value >> (i * 8)) & 0xFF));
            }
        }

        void littleEndian(Bytes& out, std::uint32_t value) {
            for (int i = 0; i < 4; i++) {
                out.push_back((char) ((value >> (i * 8)) & 0xFF));
            }
        }

        std::string joined(const std::vector<std::string>& names, const std::string& separator) {
            std::string out;
            for (const std::string& name : names) {
                if (name.empty()) {
                    continue;
                }
                if (!out.empty()) {
                    out += separator;
                }
                out += name;
            }
            return out;
        }

        std::string mimeOf(const std::string& image) {
            if (image.size() >= 8 && (unsigned char) image[0] == 0x89 && image[1] == 'P' && image[2] == 'N' &&
                image[3] == 'G') {
                return "image/png";
            }
            return "image/jpeg";
        }

        void textFrame(Bytes& frames, const char* id, const std::string& value) {
            if (value.empty()) {
                return;
            }
            std::u16string wide = utf16(value);
            Bytes body;
            body.push_back((char) 0x01);
            body.push_back((char) 0xFF);
            body.push_back((char) 0xFE);
            for (char16_t unit : wide) {
                body.push_back((char) (unit & 0xFF));
                body.push_back((char) (unit >> 8));
            }
            frames.append(id, 4);
            bigEndian(frames, (std::uint32_t) body.size(), 4);
            frames.push_back(0);
            frames.push_back(0);
            frames += body;
        }

        bool copyRest(std::ifstream& in, std::ofstream& out) {
            char buffer[1 << 16];
            while (in) {
                in.read(buffer, sizeof(buffer));
                std::streamsize got = in.gcount();
                if (got <= 0) {
                    break;
                }
                out.write(buffer, got);
                if (!out) {
                    return false;
                }
            }
            return true;
        }

        bool mp3(std::ifstream& in, std::ofstream& out, const Info& info) {
            char head[10] = {};
            in.seekg(0);
            in.read(head, 10);
            std::streamoff skip = 0;
            if (in.gcount() == 10 && head[0] == 'I' && head[1] == 'D' && head[2] == '3') {
                std::uint32_t size = ((std::uint32_t) (head[6] & 0x7F) << 21) |
                        ((std::uint32_t) (head[7] & 0x7F) << 14) | ((std::uint32_t) (head[8] & 0x7F) << 7) |
                        (std::uint32_t) (head[9] & 0x7F);
                skip = 10 + (std::streamoff) size + ((head[5] & 0x10) != 0 ? 10 : 0);
            }
            Bytes frames;
            textFrame(frames, "TIT2", info.title);
            textFrame(frames, "TPE1", joined(info.artists, "/"));
            textFrame(frames, "TALB", info.album);
            if (!info.comment.empty()) {
                Bytes body;
                body.push_back(0);
                body += "XXX";
                body.push_back(0);
                body += info.comment;
                frames += "COMM";
                bigEndian(frames, (std::uint32_t) body.size(), 4);
                frames.push_back(0);
                frames.push_back(0);
                frames += body;
            }
            if (!info.cover.empty()) {
                Bytes body;
                body.push_back(0);
                body += mimeOf(info.cover);
                body.push_back(0);
                body.push_back((char) 0x03);
                body.push_back(0);
                body += info.cover;
                frames += "APIC";
                bigEndian(frames, (std::uint32_t) body.size(), 4);
                frames.push_back(0);
                frames.push_back(0);
                frames += body;
            }
            std::uint32_t size = (std::uint32_t) frames.size();
            Bytes header = "ID3";
            header.push_back((char) 0x03);
            header.push_back(0);
            header.push_back(0);
            header.push_back((char) ((size >> 21) & 0x7F));
            header.push_back((char) ((size >> 14) & 0x7F));
            header.push_back((char) ((size >> 7) & 0x7F));
            header.push_back((char) (size & 0x7F));
            out.write(header.data(), (std::streamsize) header.size());
            out.write(frames.data(), (std::streamsize) frames.size());
            in.clear();
            in.seekg(skip);
            return copyRest(in, out);
        }

        bool flac(std::ifstream& in, std::ofstream& out, const Info& info) {
            in.seekg(4);
            std::vector<std::pair<int, Bytes>> blocks;
            bool last = false;
            while (!last) {
                unsigned char head[4] = {};
                in.read((char*) head, 4);
                if (in.gcount() != 4) {
                    return false;
                }
                last = (head[0] & 0x80) != 0;
                int type = head[0] & 0x7F;
                std::uint32_t length = ((std::uint32_t) head[1] << 16) | ((std::uint32_t) head[2] << 8) | head[3];
                Bytes data(length, '\0');
                in.read(data.data(), (std::streamsize) length);
                if ((std::uint32_t) in.gcount() != length) {
                    return false;
                }
                if (type != 1 && type != 4 && type != 6) {
                    blocks.emplace_back(type, std::move(data));
                }
            }
            if (blocks.empty() || blocks.front().first != 0) {
                return false;
            }
            Bytes comment;
            const std::string vendor = "B Music";
            littleEndian(comment, (std::uint32_t) vendor.size());
            comment += vendor;
            std::vector<std::string> fields;
            if (!info.title.empty()) {
                fields.push_back("TITLE=" + info.title);
            }
            for (const std::string& artist : info.artists) {
                if (!artist.empty()) {
                    fields.push_back("ARTIST=" + artist);
                }
            }
            if (!info.album.empty()) {
                fields.push_back("ALBUM=" + info.album);
            }
            if (!info.comment.empty()) {
                fields.push_back("DESCRIPTION=" + info.comment);
            }
            littleEndian(comment, (std::uint32_t) fields.size());
            for (const std::string& field : fields) {
                littleEndian(comment, (std::uint32_t) field.size());
                comment += field;
            }
            blocks.emplace_back(4, std::move(comment));
            if (!info.cover.empty() && info.cover.size() < (1u << 24) - 64) {
                Bytes picture;
                std::string mime = mimeOf(info.cover);
                bigEndian(picture, 3, 4);
                bigEndian(picture, (std::uint32_t) mime.size(), 4);
                picture += mime;
                bigEndian(picture, 0, 4);
                for (int i = 0; i < 4; i++) {
                    bigEndian(picture, 0, 4);
                }
                bigEndian(picture, (std::uint32_t) info.cover.size(), 4);
                picture += info.cover;
                blocks.emplace_back(6, std::move(picture));
            }
            out.write("fLaC", 4);
            for (size_t i = 0; i < blocks.size(); i++) {
                Bytes head;
                head.push_back((char) ((i + 1 == blocks.size() ? 0x80 : 0x00) | blocks[i].first));
                bigEndian(head, (std::uint32_t) blocks[i].second.size(), 3);
                out.write(head.data(), 4);
                out.write(blocks[i].second.data(), (std::streamsize) blocks[i].second.size());
            }
            return copyRest(in, out);
        }
    }

    bool write(const std::filesystem::path& source, const std::filesystem::path& target, const Info& info) {
        std::ifstream in(source, std::ios::binary);
        if (!in) {
            return false;
        }
        char magic[4] = {};
        in.read(magic, 4);
        if (in.gcount() != 4) {
            return false;
        }
        bool isFlac = magic[0] == 'f' && magic[1] == 'L' && magic[2] == 'a' && magic[3] == 'C';
        bool isMp3 = (magic[0] == 'I' && magic[1] == 'D' && magic[2] == '3') ||
                ((unsigned char) magic[0] == 0xFF && ((unsigned char) magic[1] & 0xE0) == 0xE0);
        if (!isFlac && !isMp3) {
            return false;
        }
        bool ok = false;
        {
            std::ofstream out(target, std::ios::binary | std::ios::trunc);
            if (!out) {
                return false;
            }
            ok = isFlac ? flac(in, out, info) : mp3(in, out, info);
            out.flush();
            ok = ok && (bool) out;
        }
        if (!ok) {
            std::error_code error;
            std::filesystem::remove(target, error);
        }
        return ok;
    }
}
