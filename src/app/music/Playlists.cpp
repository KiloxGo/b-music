#include "app/music/Playlists.h"
#include "app/music/Comments.h"
#include "app/music/Library.h"
#include "app/music/MusicApi.h"
#include "app/system/Files.h"
#include "app/system/Notices.h"
#include "app/system/Pixels.h"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace Playlists {

    namespace {
        constexpr size_t BATCH = 500;
        constexpr int SUBSCRIBER_PAGE = 30;

        std::unordered_map<std::int64_t, Detail> details;
        std::unordered_map<std::int64_t, Subscribers> subscriberLists;
        std::unordered_set<std::int64_t> savingIds;
        Catalogue tagCatalogue;
        int generation = 0;

        Detail* find(std::int64_t id) {
            auto found = details.find(id);
            return found == details.end() ? nullptr : &found->second;
        }

        void fill(Detail& entry, const b_music_base_ncm::PlaylistDetail& detail) {
            entry.name = detail.name;
            entry.cover = detail.cover_img_url;
            entry.description = detail.description;
            entry.tags = detail.tags;
            entry.secret = detail.privacy == 10;
            entry.creator = detail.creator.nickname;
            entry.creatorAvatar = detail.creator.avatar_url;
            entry.creatorId = detail.creator.user_id;
            entry.plays = detail.play_count;
            entry.created = detail.create_time;
            entry.trackCount = detail.track_count;
            entry.commentCount = detail.comment_count;
            entry.subscribedCount = detail.subscribed_count;
            entry.trackIds = detail.track_ids;
            entry.tracks.clear();
            entry.resolved = 0;
            if (entry.trackIds.empty()) {
                for (const b_music_base_ncm::MusicDetail& track : detail.tracks) {
                    entry.tracks.push_back(MusicSearch::songFrom(track));
                }
                return;
            }
            std::unordered_map<std::int64_t, const b_music_base_ncm::MusicDetail*> byId;
            for (const b_music_base_ncm::MusicDetail& track : detail.tracks) {
                byId.emplace(track.song_id, &track);
            }
            while (entry.resolved < entry.trackIds.size()) {
                auto found = byId.find(entry.trackIds[entry.resolved]);
                if (found == byId.end()) {
                    break;
                }
                entry.tracks.push_back(MusicSearch::songFrom(*found->second));
                entry.resolved++;
            }
        }

        void load(std::int64_t id) {
            Detail* entry = find(id);
            if (entry == nullptr || entry->loading || !MusicApi::ready()) {
                return;
            }
            entry->loading = true;
            if (!entry->loaded) {
                entry->problem.clear();
            }
            int serial = generation;
            MusicApi::request<b_music_base_ncm::PlaylistDetail>(
                    [id](MusicApi::Client& client) { return client.get_playlist_detail(id); },
                    [id, serial](MusicApi::Result<b_music_base_ncm::PlaylistDetail> result) {
                        Detail* entry = serial == generation ? find(id) : nullptr;
                        if (entry == nullptr) {
                            return;
                        }
                        entry->loading = false;
                        if (!result || !result->is_success) {
                            if (!entry->loaded) {
                                entry->problem = !result ? MusicApi::describe(result.error())
                                                         : std::string("歌单加载失败，请稍后重试");
                            }
                            return;
                        }
                        entry->fetching = false;
                        entry->problem.clear();
                        fill(*entry, *result);
                        entry->loaded = true;
                    });
        }
    }

    const Detail& get(std::int64_t id) {
        static const Detail empty;
        if (id <= 0) {
            return empty;
        }
        auto [found, inserted] = details.try_emplace(id);
        if (inserted) {
            found->second.id = id;
        }
        if (!found->second.loaded && !found->second.loading && found->second.problem.empty()) {
            load(id);
        }
        return found->second;
    }

    void open(std::int64_t id) {
        if (id <= 0) {
            return;
        }
        Detail* entry = find(id);
        if (entry == nullptr) {
            get(id);
            return;
        }
        if (!entry->loaded) {
            entry->problem.clear();
        }
        Comments::reset(Comments::Kind::Playlist, id);
        subscriberLists.erase(id);
        load(id);
    }

    void more(std::int64_t id) {
        Detail* entry = find(id);
        if (entry == nullptr || !entry->more() || entry->fetching || entry->loading) {
            return;
        }
        size_t from = entry->resolved;
        size_t to = std::min(entry->trackIds.size(), from + BATCH);
        std::vector<std::int64_t> ids(entry->trackIds.begin() + (std::ptrdiff_t) from,
                                      entry->trackIds.begin() + (std::ptrdiff_t) to);
        entry->fetching = true;
        int serial = generation;
        MusicApi::request<std::vector<b_music_base_ncm::MusicDetail>>(
                [ids](MusicApi::Client& client) { return client.get_songs_detail(ids); },
                [id, serial, from, ids](MusicApi::Result<std::vector<b_music_base_ncm::MusicDetail>> result) {
                    Detail* entry = serial == generation ? find(id) : nullptr;
                    if (entry == nullptr || !entry->fetching || entry->resolved != from) {
                        return;
                    }
                    entry->fetching = false;
                    if (!result) {
                        entry->problem = MusicApi::describe(result.error());
                        return;
                    }
                    std::unordered_map<std::int64_t, const b_music_base_ncm::MusicDetail*> byId;
                    for (const b_music_base_ncm::MusicDetail& track : *result) {
                        byId.emplace(track.song_id, &track);
                    }
                    for (std::int64_t track : ids) {
                        auto found = byId.find(track);
                        if (found != byId.end()) {
                            entry->tracks.push_back(MusicSearch::songFrom(*found->second));
                        }
                    }
                    entry->resolved = from + ids.size();
                    entry->problem.clear();
                });
    }

    const Subscribers& subscribers(std::int64_t id) {
        static const Subscribers empty;
        if (id <= 0) {
            return empty;
        }
        auto [found, inserted] = subscriberLists.try_emplace(id);
        if (inserted) {
            moreSubscribers(id);
        }
        return found->second;
    }

    void moreSubscribers(std::int64_t id) {
        auto found = subscriberLists.find(id);
        if (found == subscriberLists.end() || found->second.loading || !found->second.more || !MusicApi::ready()) {
            return;
        }
        Subscribers& list = found->second;
        list.loading = true;
        list.problem.clear();
        int offset = list.offset;
        int serial = generation;
        MusicApi::request<b_music_base_ncm::PlaylistSubscribersResult>(
                [id, offset](MusicApi::Client& client) {
                    return client.get_playlist_subscribers(id, SUBSCRIBER_PAGE, offset);
                },
                [id, serial, offset](MusicApi::Result<b_music_base_ncm::PlaylistSubscribersResult> result) {
                    auto found = serial == generation ? subscriberLists.find(id) : subscriberLists.end();
                    if (found == subscriberLists.end() || found->second.offset != offset) {
                        return;
                    }
                    Subscribers& list = found->second;
                    list.loading = false;
                    if (!result || !result->is_success) {
                        list.problem = !result ? MusicApi::describe(result.error())
                                               : std::string("收藏者加载失败，请稍后重试");
                        return;
                    }
                    for (const b_music_base_ncm::UserInfo& user : result->subscribers) {
                        list.items.push_back({user.user_id, user.nickname, user.avatar_url, user.signature});
                    }
                    list.offset = offset + (int) result->subscribers.size();
                    list.more = result->more && !result->subscribers.empty();
                });
    }

    const Catalogue& catalogue() {
        if (tagCatalogue.loaded || tagCatalogue.loading || !tagCatalogue.problem.empty() || !MusicApi::ready()) {
            return tagCatalogue;
        }
        tagCatalogue.loading = true;
        MusicApi::request<b_music_base_ncm::PlaylistCatalogueResult>(
                [](MusicApi::Client& client) { return client.get_playlist_categories(); },
                [](MusicApi::Result<b_music_base_ncm::PlaylistCatalogueResult> result) {
                    tagCatalogue.loading = false;
                    if (!result || result->code != 200) {
                        tagCatalogue.problem =
                                !result ? MusicApi::describe(result.error()) : std::string("标签加载失败，请稍后重试");
                        return;
                    }
                    tagCatalogue.groups = result->category_groups;
                    tagCatalogue.tags.clear();
                    for (const b_music_base_ncm::PlaylistCategory& category : result->categories) {
                        tagCatalogue.tags.push_back({category.name, category.category});
                    }
                    tagCatalogue.loaded = true;
                });
        return tagCatalogue;
    }

    bool saving(std::int64_t id) {
        return savingIds.count(id) > 0;
    }

    void update(std::int64_t id, const std::string& name, const std::string& description,
                const std::vector<std::string>& tags, std::function<void(bool)> done) {
        if (savingIds.count(id) > 0 || !MusicApi::ready()) {
            return;
        }
        savingIds.insert(id);
        int serial = generation;
        MusicApi::request<bool>(
                [id, name, description, tags](MusicApi::Client& client) {
                    return client.update_playlist(id, name, description, tags);
                },
                [id, name, description, tags, serial, done = std::move(done)](MusicApi::Result<bool> result) {
                    savingIds.erase(id);
                    bool ok = result && *result;
                    if (ok) {
                        Detail* entry = serial == generation ? find(id) : nullptr;
                        if (entry != nullptr) {
                            entry->name = name;
                            entry->description = description;
                            entry->tags = tags;
                        }
                        Library::refresh();
                        Notices::add(Notices::Kind::Done, "歌单信息已保存", 2000);
                    } else {
                        Notices::add(Notices::Kind::Failed,
                                     !result ? MusicApi::describe(result.error()) : std::string("保存失败，请稍后重试"),
                                     3000);
                    }
                    if (done) {
                        done(ok);
                    }
                });
    }

    void publish(std::int64_t id) {
        if (savingIds.count(id) > 0 || !MusicApi::ready()) {
            return;
        }
        savingIds.insert(id);
        int serial = generation;
        MusicApi::request<bool>([id](MusicApi::Client& client) { return client.make_playlist_public(id); },
                                [id, serial](MusicApi::Result<bool> result) {
                                    savingIds.erase(id);
                                    if (!result || !*result) {
                                        Notices::add(Notices::Kind::Failed,
                                                     !result ? MusicApi::describe(result.error())
                                                             : std::string("操作失败，请稍后重试"),
                                                     3000);
                                        return;
                                    }
                                    Detail* entry = serial == generation ? find(id) : nullptr;
                                    if (entry != nullptr) {
                                        entry->secret = false;
                                    }
                                    Notices::add(Notices::Kind::Done, "歌单已公开", 2000);
                                });
    }

    void changeCover(std::int64_t id, const std::filesystem::path& image) {
        if (savingIds.count(id) > 0 || !MusicApi::ready()) {
            return;
        }
        savingIds.insert(id);
        int serial = generation;
        MusicApi::request<std::string>(
                [id, image](MusicApi::Client& client) -> MusicApi::Result<std::string> {
                    std::optional<std::string> data = Files::read(image);
                    if (!data || data->empty()) {
                        return b_music_base_ncm::make_error(b_music_base_ncm::Errc::NotFound, "读不到这张图片");
                    }
                    std::shared_ptr<const Pixels> decoded = Pixels::decode(data->data(), data->size());
                    if (!decoded || decoded->width <= 0 || decoded->height <= 0) {
                        return b_music_base_ncm::make_error(b_music_base_ncm::Errc::InvalidArgument,
                                                            "这个文件不是可用的图片");
                    }
                    int side = std::min(decoded->width, decoded->height);
                    return client.update_playlist_cover(id, image, side, (decoded->width - side) / 2,
                                                        (decoded->height - side) / 2);
                },
                [id, serial](MusicApi::Result<std::string> result) {
                    savingIds.erase(id);
                    if (!result) {
                        Notices::add(Notices::Kind::Failed, MusicApi::describe(result.error()), 3000);
                        return;
                    }
                    Detail* entry = serial == generation ? find(id) : nullptr;
                    if (entry != nullptr && !result->empty()) {
                        entry->cover = *result;
                    }
                    Library::refresh();
                    Notices::add(Notices::Kind::Done, "封面已更换", 2000);
                });
    }

    void clear() {
        ++generation;
        savingIds.clear();
        details.clear();
        Comments::clear();
        subscriberLists.clear();
    }
}
