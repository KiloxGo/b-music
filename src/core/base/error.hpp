#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace b_music_base_ncm {

enum class Errc : std::uint32_t {
  Ok = 0,
  InvalidArgument,
  CryptoFailure,
  EncodingFailure,
  CompressionFailure,
  NetworkFailure,
  HttpStatusError,
  JsonParseError,
  ApiError,
  IoFailure,
  NotFound,
  Unsupported,
};

std::string_view errc_name(Errc code) noexcept;

struct Error {
  Errc code = Errc::Ok;
  int status = 0;
  std::string message;
  std::string context;

  constexpr explicit operator bool() const noexcept { return code != Errc::Ok; }
};

Error make_error(Errc code, std::string message = {}, std::string context = {},
                 int status = 0);

template <typename T> class Result {
public:
  using value_type = T;

  Result(const T &val) : storage_(std::in_place_index<0>, val) {}
  Result(T &&val) noexcept(std::is_nothrow_move_constructible_v<T>)
      : storage_(std::in_place_index<0>, std::move(val)) {}
  Result(const Error &err) : storage_(std::in_place_index<1>, err) {}
  Result(Error &&err) noexcept
      : storage_(std::in_place_index<1>, std::move(err)) {}

  template <typename U>
    requires(std::is_constructible_v<T, U> &&
             !std::is_same_v<std::remove_cvref_t<U>, Result> &&
             !std::is_same_v<std::remove_cvref_t<U>, Error>)
  Result(U &&val) : storage_(std::in_place_index<0>, std::forward<U>(val)) {}

  [[nodiscard]] constexpr bool has_value() const noexcept {
    return storage_.index() == 0;
  }
  constexpr explicit operator bool() const noexcept { return has_value(); }

  [[nodiscard]] T &value() & { return std::get<0>(storage_); }
  [[nodiscard]] const T &value() const & { return std::get<0>(storage_); }
  [[nodiscard]] T &&value() && { return std::get<0>(std::move(storage_)); }

  T &operator*() & { return value(); }
  const T &operator*() const & { return value(); }
  T &&operator*() && { return std::move(*this).value(); }

  T *operator->() { return &value(); }
  const T *operator->() const { return &value(); }

  [[nodiscard]] Error &error() & { return std::get<1>(storage_); }
  [[nodiscard]] const Error &error() const & { return std::get<1>(storage_); }
  [[nodiscard]] Error &&error() && { return std::get<1>(std::move(storage_)); }

  template <typename U> [[nodiscard]] T value_or(U &&fallback) const & {
    return has_value() ? value() : static_cast<T>(std::forward<U>(fallback));
  }

private:
  std::variant<T, Error> storage_;
};

template <> class Result<void> {
public:
  using value_type = void;

  constexpr Result() noexcept = default;
  Result(const Error &err) : err_(err) {}
  Result(Error &&err) noexcept : err_(std::move(err)) {}

  static Result ok() noexcept { return Result{}; }

  [[nodiscard]] bool has_value() const noexcept { return !err_; }
  explicit operator bool() const noexcept { return has_value(); }

  void value() const noexcept {}

  [[nodiscard]] Error &error() & noexcept { return err_; }
  [[nodiscard]] const Error &error() const & noexcept { return err_; }
  [[nodiscard]] Error &&error() && noexcept { return std::move(err_); }

private:
  Error err_{};
};

}

#define BMN_CONCAT_INNER(a, b) a##b
#define BMN_CONCAT(a, b) BMN_CONCAT_INNER(a, b)

#define BMN_TRY(expr)                                                          \
  do {                                                                         \
    auto BMN_CONCAT(_bmn_res_, __LINE__) = (expr);                             \
    if (!BMN_CONCAT(_bmn_res_, __LINE__).has_value()) {                        \
      return std::move(BMN_CONCAT(_bmn_res_, __LINE__)).error();               \
    }                                                                          \
  } while (false)

#define BMN_TRY_ASSIGN(lhs, expr)                                              \
  auto BMN_CONCAT(_bmn_res_, __LINE__) = (expr);                               \
  if (!BMN_CONCAT(_bmn_res_, __LINE__).has_value()) {                          \
    return std::move(BMN_CONCAT(_bmn_res_, __LINE__)).error();                 \
  }                                                                            \
  lhs = std::move(BMN_CONCAT(_bmn_res_, __LINE__)).value()
