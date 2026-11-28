#pragma once

#include <core/base/error.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace b_music_base_ncm {

struct Cookie {
  std::string name;
  std::string value;
  std::optional<std::int64_t> expiry_epoch_ms;
  std::string domain;
  std::string path;
  bool secure = false;
};

struct ImportedSessionInfo {
  std::int64_t user_id = 0;
  std::size_t cookie_count = 0;
  bool has_music_u = false;
  bool has_csrf = false;
  std::string app_ver;
  std::string device_id;
  std::string client_sign;
  std::string os_ver;
  std::string source_path;
};

class CookieJar {
public:
  CookieJar();
  CookieJar(const CookieJar &other);
  CookieJar &operator=(const CookieJar &other);

  void init_defaults();
  void clear();

  void set_cookie(std::string name, std::string value, std::string path = "/",
                  std::string domain = {}, bool secure = false,
                  std::optional<std::int64_t> expiry_epoch_ms = std::nullopt);
  void add_cookies(std::string_view cookie_string);
  void add_set_cookie_headers(const std::vector<std::string> &headers);
  void remove_cookie(std::string_view name);

  void set_login_session(std::string_view music_u, std::string_view csrf = {},
                         std::string_view music_r_u = {});

  Result<ImportedSessionInfo>
  import_netease_client_cookies(const std::filesystem::path &ncm_data_dir = {});

  [[nodiscard]] std::string export_session_json() const;
  Result<void> import_session_json(std::string_view json_text);

  [[nodiscard]] std::optional<std::string>
  cookie_value(std::string_view name, std::string_view url = {}) const;
  [[nodiscard]] std::string request_cookie_header(std::string_view url = {});
  [[nodiscard]] std::string to_formatted_string() const;
  [[nodiscard]] std::vector<Cookie> cookies() const;

  Result<void>
  save_encrypted_file(const std::filesystem::path &file_path = {}) const;
  Result<void> load_encrypted_file(const std::filesystem::path &file_path = {});

  [[nodiscard]] static std::filesystem::path default_cookie_file_path();
  [[nodiscard]] static std::filesystem::path default_netease_data_dir();

private:
  void init_defaults_unlocked();
  void upsert_unlocked(Cookie cookie);

  mutable std::mutex mutex_;
  std::vector<Cookie> cookies_;
};

}
