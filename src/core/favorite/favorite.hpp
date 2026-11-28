#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>
#include <vector>

namespace b_music_base_ncm {

class FavoriteSongsManager {
public:
  FavoriteSongsManager() = default;
  FavoriteSongsManager(const FavoriteSongsManager &other);
  FavoriteSongsManager &operator=(const FavoriteSongsManager &other);

  void add(std::int64_t id);
  void remove(std::int64_t id);
  void update(std::span<const std::int64_t> ids);
  void clear();

  [[nodiscard]] bool is_favorite(std::int64_t id) const;
  [[nodiscard]] std::vector<std::int64_t> all() const;
  [[nodiscard]] std::size_t size() const;

private:
  mutable std::mutex mutex_;
  std::vector<std::int64_t> favorite_songs_;
};

}
