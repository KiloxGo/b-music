#include <core/crypto/crypto.hpp>

#include <array>
#include <cstring>
#include <random>

#if defined(_WIN32)
#include <windows.h>

#include <bcrypt.h>
#else
#include <fstream>
#endif

namespace b_music_base_ncm::crypto {

namespace {

using FieldElem = std::array<std::int64_t, 16>;

void carry25519(FieldElem &o) noexcept {
  for (int i = 0; i < 16; ++i) {
    const std::int64_t c = o[i] >> 16;
    o[i] -= c << 16;
    if (i < 15) {
      o[i + 1] += c;
    } else {
      o[0] += 38 * c;
    }
  }
}

void sel25519(FieldElem &p, FieldElem &q, int b) noexcept {
  const std::int64_t mask = ~(static_cast<std::int64_t>(b) - 1);
  for (int i = 0; i < 16; ++i) {
    const std::int64_t t = mask & (p[i] ^ q[i]);
    p[i] ^= t;
    q[i] ^= t;
  }
}

void unpack25519(FieldElem &o, const std::uint8_t n[32]) noexcept {
  for (int i = 0; i < 16; ++i) {
    o[i] = static_cast<std::int64_t>(n[2 * i]) +
           (static_cast<std::int64_t>(n[2 * i + 1]) << 8);
  }
  o[15] &= 0x7fff;
}

void pack25519(std::uint8_t o[32], const FieldElem &n) noexcept {
  FieldElem t = n;
  carry25519(t);
  carry25519(t);
  carry25519(t);

  FieldElem m{};
  for (int j = 0; j < 2; ++j) {
    m[0] = t[0] - 0xffed;
    for (int i = 1; i < 15; ++i) {
      m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1);
      m[i - 1] &= 0xffff;
    }
    m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
    const int b = static_cast<int>((m[15] >> 16) & 1);
    m[14] &= 0xffff;
    sel25519(t, m, 1 - b);
  }

  for (int i = 0; i < 16; ++i) {
    o[2 * i] = static_cast<std::uint8_t>(t[i] & 0xff);
    o[2 * i + 1] = static_cast<std::uint8_t>((t[i] >> 8) & 0xff);
  }
}

void fe_add(FieldElem &o, const FieldElem &a, const FieldElem &b) noexcept {
  for (int i = 0; i < 16; ++i) {
    o[i] = a[i] + b[i];
  }
}

void fe_sub(FieldElem &o, const FieldElem &a, const FieldElem &b) noexcept {
  for (int i = 0; i < 16; ++i) {
    o[i] = a[i] - b[i];
  }
}

void fe_mul(FieldElem &o, const FieldElem &a, const FieldElem &b) noexcept {
  std::array<std::int64_t, 31> t{};
  for (int i = 0; i < 16; ++i) {
    for (int j = 0; j < 16; ++j) {
      t[i + j] += a[i] * b[j];
    }
  }
  for (int i = 0; i < 15; ++i) {
    t[i] += 38 * t[i + 16];
  }
  for (int i = 0; i < 16; ++i) {
    o[i] = t[i];
  }
  carry25519(o);
  carry25519(o);
}

void fe_sq(FieldElem &o, const FieldElem &a) noexcept { fe_mul(o, a, a); }

void fe_inv(FieldElem &o, const FieldElem &input) noexcept {
  FieldElem c = input;
  for (int a = 253; a >= 0; --a) {
    fe_sq(c, c);
    if (a != 2 && a != 4) {
      fe_mul(c, c, input);
    }
  }
  o = c;
}

std::array<std::uint8_t, 32>
scalarmult(std::span<const std::uint8_t, 32> scalar,
           std::span<const std::uint8_t, 32> point) noexcept {
  std::uint8_t z[32]{};
  std::memcpy(z, scalar.data(), 32);
  z[31] = static_cast<std::uint8_t>((z[31] & 127U) | 64U);
  z[0] &= 248U;

  FieldElem x1{};
  unpack25519(x1, point.data());

  FieldElem x2 = {1};
  FieldElem z2{};
  FieldElem x3 = x1;
  FieldElem z3 = {1};
  constexpr FieldElem kA24 = {0xdb41, 1};

  int swap = 0;
  for (int pos = 254; pos >= 0; --pos) {
    const int b = (z[pos >> 3] >> (pos & 7)) & 1;
    swap ^= b;
    sel25519(x2, x3, swap);
    sel25519(z2, z3, swap);
    swap = b;

    FieldElem a{};
    FieldElem aa{};
    FieldElem b_fe{};
    FieldElem bb{};
    FieldElem e{};
    FieldElem c{};
    FieldElem d{};
    FieldElem da{};
    FieldElem cb{};
    FieldElem t0{};
    FieldElem t1{};

    fe_add(a, x2, z2);
    fe_sq(aa, a);
    fe_sub(b_fe, x2, z2);
    fe_sq(bb, b_fe);
    fe_sub(e, aa, bb);
    fe_add(c, x3, z3);
    fe_sub(d, x3, z3);
    fe_mul(da, d, a);
    fe_mul(cb, c, b_fe);
    fe_add(t0, da, cb);
    fe_sq(x3, t0);
    fe_sub(t1, da, cb);
    fe_sq(t1, t1);
    fe_mul(z3, x1, t1);
    fe_mul(x2, aa, bb);
    fe_mul(t0, kA24, e);
    fe_add(t0, aa, t0);
    fe_mul(z2, e, t0);
  }

  sel25519(x2, x3, swap);
  sel25519(z2, z3, swap);

  fe_inv(z2, z2);
  fe_mul(x2, x2, z2);

  std::array<std::uint8_t, 32> out{};
  pack25519(out.data(), x2);
  return out;
}

}

std::array<std::uint8_t, 32> x25519_public_from_private(
    std::span<const std::uint8_t, 32> priv_key) noexcept {
  constexpr std::array<std::uint8_t, 32> kBasePoint = {9};
  return scalarmult(priv_key, kBasePoint);
}

Result<std::array<std::uint8_t, 32>>
x25519_shared_secret(std::span<const std::uint8_t, 32> priv_key,
                     std::span<const std::uint8_t, 32> peer_pub_key) {
  const auto out = scalarmult(priv_key, peer_pub_key);
  std::uint8_t non_zero = 0;
  for (std::uint8_t b : out) {
    non_zero |= b;
  }
  if (non_zero == 0) {
    return make_error(Errc::CryptoFailure, "Low-order X25519 public key");
  }
  return out;
}

std::vector<std::uint8_t> random_bytes(std::size_t count) {
  std::vector<std::uint8_t> buf(count);
  if (count == 0) {
    return buf;
  }
#if defined(_WIN32)
  if (BCryptGenRandom(nullptr, buf.data(), static_cast<ULONG>(buf.size()),
                      BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0) {
    return buf;
  }
#else
  std::ifstream urandom("/dev/urandom", std::ios::in | std::ios::binary);
  if (urandom.good()) {
    urandom.read(reinterpret_cast<char *>(buf.data()),
                 static_cast<std::streamsize>(buf.size()));
    if (static_cast<std::size_t>(urandom.gcount()) == buf.size()) {
      return buf;
    }
  }
#endif
  std::random_device rd;
  for (std::size_t i = 0; i < count; ++i) {
    buf[i] = static_cast<std::uint8_t>(rd() & 0xffU);
  }
  return buf;
}

std::string random_string(std::size_t length, std::string_view alphabet) {
  if (length == 0 || alphabet.empty()) {
    return {};
  }
  const auto rnd = random_bytes(length);
  std::string out;
  out.reserve(length);
  for (std::uint8_t b : rnd) {
    out.push_back(alphabet[b % alphabet.size()]);
  }
  return out;
}

}
