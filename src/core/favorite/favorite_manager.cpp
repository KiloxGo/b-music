#include <core/favorite/favorite.hpp>

#include <algorithm>

namespace b_music_base_ncm {

FavoriteSongsManager::FavoriteSongsManager(const FavoriteSongsManager &other) {
  std::lock_guard<std::mutex> lock(other.mutex_);
  favorite_songs_ = other.favorite_songs_;
}

FavoriteSongsManager &
FavoriteSongsManager::operator=(const FavoriteSongsManager &other) {
  if (this == &other) {
    return *this;
  }
  std::scoped_lock lock(mutex_, other.mutex_);
  favorite_songs_ = other.favorite_songs_;
  return *this;
}

void FavoriteSongsManager::add(std::int64_t id) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (std::find(favorite_songs_.begin(), favorite_songs_.end(), id) ==
      favorite_songs_.end()) {
    favorite_songs_.push_back(id);
  }
}

void FavoriteSongsManager::remove(std::int64_t id) {
  std::lock_guard<std::mutex> lock(mutex_);
  favorite_songs_.erase(
      std::remove(favorite_songs_.begin(), favorite_songs_.end(), id),
      favorite_songs_.end());
}

void FavoriteSongsManager::update(std::span<const std::int64_t> ids) {
  std::lock_guard<std::mutex> lock(mutex_);
  favorite_songs_.clear();
  favorite_songs_.reserve(ids.size());
  for (std::int64_t id : ids) {
    if (std::find(favorite_songs_.begin(), favorite_songs_.end(), id) ==
        favorite_songs_.end()) {
      favorite_songs_.push_back(id);
    }
  }
}

void FavoriteSongsManager::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  favorite_songs_.clear();
}

bool FavoriteSongsManager::is_favorite(std::int64_t id) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return std::find(favorite_songs_.begin(), favorite_songs_.end(), id) !=
         favorite_songs_.end();
}

std::vector<std::int64_t> FavoriteSongsManager::all() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return favorite_songs_;
}

std::size_t FavoriteSongsManager::size() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return favorite_songs_.size();
}

}
