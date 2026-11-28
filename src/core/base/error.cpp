#include <core/base/error.hpp>

namespace b_music_base_ncm {

std::string_view errc_name(Errc code) noexcept {
  switch (code) {
  case Errc::Ok:
    return "Ok";
  case Errc::InvalidArgument:
    return "InvalidArgument";
  case Errc::CryptoFailure:
    return "CryptoFailure";
  case Errc::EncodingFailure:
    return "EncodingFailure";
  case Errc::CompressionFailure:
    return "CompressionFailure";
  case Errc::NetworkFailure:
    return "NetworkFailure";
  case Errc::HttpStatusError:
    return "HttpStatusError";
  case Errc::JsonParseError:
    return "JsonParseError";
  case Errc::ApiError:
    return "ApiError";
  case Errc::IoFailure:
    return "IoFailure";
  case Errc::NotFound:
    return "NotFound";
  case Errc::Unsupported:
    return "Unsupported";
  }
  return "Unknown";
}

Error make_error(Errc code, std::string message, std::string context,
                 int status) {
  Error err;
  err.code = code;
  err.status = status;
  err.message = std::move(message);
  err.context = std::move(context);
  return err;
}

}
