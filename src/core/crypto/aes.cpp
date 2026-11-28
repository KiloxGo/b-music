#include <core/crypto/crypto.hpp>

#include <array>
#include <cstring>

namespace b_music_base_ncm::crypto {

namespace {

constexpr std::array<std::uint8_t, 256> kSbox = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b,
    0xfe, 0xd7, 0xab, 0x76, 0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0,
    0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0, 0xb7, 0xfd, 0x93, 0x26,
    0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2,
    0xeb, 0x27, 0xb2, 0x75, 0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0,
    0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84, 0x53, 0xd1, 0x00, 0xed,
    0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f,
    0x50, 0x3c, 0x9f, 0xa8, 0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5,
    0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2, 0xcd, 0x0c, 0x13, 0xec,
    0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14,
    0xde, 0x5e, 0x0b, 0xdb, 0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c,
    0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79, 0xe7, 0xc8, 0x37, 0x6d,
    0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f,
    0x4b, 0xbd, 0x8b, 0x8a, 0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e,
    0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e, 0xe1, 0xf8, 0x98, 0x11,
    0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f,
    0xb0, 0x54, 0xbb, 0x16};

constexpr std::array<std::uint8_t, 256> kInvSbox = {
    0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38, 0xbf, 0x40, 0xa3, 0x9e,
    0x81, 0xf3, 0xd7, 0xfb, 0x7c, 0xe3, 0x39, 0x82, 0x9b, 0x2f, 0xff, 0x87,
    0x34, 0x8e, 0x43, 0x44, 0xc4, 0xde, 0xe9, 0xcb, 0x54, 0x7b, 0x94, 0x32,
    0xa6, 0xc2, 0x23, 0x3d, 0xee, 0x4c, 0x95, 0x0b, 0x42, 0xfa, 0xc3, 0x4e,
    0x08, 0x2e, 0xa1, 0x66, 0x28, 0xd9, 0x24, 0xb2, 0x76, 0x5b, 0xa2, 0x49,
    0x6d, 0x8b, 0xd1, 0x25, 0x72, 0xf8, 0xf6, 0x64, 0x86, 0x68, 0x98, 0x16,
    0xd4, 0xa4, 0x5c, 0xcc, 0x5d, 0x65, 0xb6, 0x92, 0x6c, 0x70, 0x48, 0x50,
    0xfd, 0xed, 0xb9, 0xda, 0x5e, 0x15, 0x46, 0x57, 0xa7, 0x8d, 0x9d, 0x84,
    0x90, 0xd8, 0xab, 0x00, 0x8c, 0xbc, 0xd3, 0x0a, 0xf7, 0xe4, 0x58, 0x05,
    0xb8, 0xb3, 0x45, 0x06, 0xd0, 0x2c, 0x1e, 0x8f, 0xca, 0x3f, 0x0f, 0x02,
    0xc1, 0xaf, 0xbd, 0x03, 0x01, 0x13, 0x8a, 0x6b, 0x3a, 0x91, 0x11, 0x41,
    0x4f, 0x67, 0xdc, 0xea, 0x97, 0xf2, 0xcf, 0xce, 0xf0, 0xb4, 0xe6, 0x73,
    0x96, 0xac, 0x74, 0x22, 0xe7, 0xad, 0x35, 0x85, 0xe2, 0xf9, 0x37, 0xe8,
    0x1c, 0x75, 0xdf, 0x6e, 0x47, 0xf1, 0x1a, 0x71, 0x1d, 0x29, 0xc5, 0x89,
    0x6f, 0xb7, 0x62, 0x0e, 0xaa, 0x18, 0xbe, 0x1b, 0xfc, 0x56, 0x3e, 0x4b,
    0xc6, 0xd2, 0x79, 0x20, 0x9a, 0xdb, 0xc0, 0xfe, 0x78, 0xcd, 0x5a, 0xf4,
    0x1f, 0xdd, 0xa8, 0x33, 0x88, 0x07, 0xc7, 0x31, 0xb1, 0x12, 0x10, 0x59,
    0x27, 0x80, 0xec, 0x5f, 0x60, 0x51, 0x7f, 0xa9, 0x19, 0xb5, 0x4a, 0x0d,
    0x2d, 0xe5, 0x7a, 0x9f, 0x93, 0xc9, 0x9c, 0xef, 0xa0, 0xe0, 0x3b, 0x4d,
    0xae, 0x2a, 0xf5, 0xb0, 0xc8, 0xeb, 0xbb, 0x3c, 0x83, 0x53, 0x99, 0x61,
    0x17, 0x2b, 0x04, 0x7e, 0xba, 0x77, 0xd6, 0x26, 0xe1, 0x69, 0x14, 0x63,
    0x55, 0x21, 0x0c, 0x7d};

constexpr std::array<std::uint8_t, 11> kRcon = {
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};

struct AesContext {
  int nr = 0;
  std::array<std::uint8_t, 240> round_keys{};
};

std::uint32_t sub_word(std::uint32_t w) noexcept {
  return (static_cast<std::uint32_t>(kSbox[(w >> 24U) & 0xffU]) << 24U) |
         (static_cast<std::uint32_t>(kSbox[(w >> 16U) & 0xffU]) << 16U) |
         (static_cast<std::uint32_t>(kSbox[(w >> 8U) & 0xffU]) << 8U) |
         static_cast<std::uint32_t>(kSbox[w & 0xffU]);
}

constexpr std::uint32_t rot_word(std::uint32_t w) noexcept {
  return (w << 8U) | (w >> 24U);
}

Result<AesContext> aes_init(std::span<const std::uint8_t> key) {
  AesContext ctx{};
  int nk = 0;
  if (key.size() == 16) {
    nk = 4;
    ctx.nr = 10;
  } else if (key.size() == 24) {
    nk = 6;
    ctx.nr = 12;
  } else if (key.size() == 32) {
    nk = 8;
    ctx.nr = 14;
  } else {
    return make_error(Errc::InvalidArgument, "Unsupported AES key length");
  }

  std::array<std::uint32_t, 60> w{};
  for (int i = 0; i < nk; ++i) {
    w[i] = (static_cast<std::uint32_t>(key[i * 4]) << 24U) |
           (static_cast<std::uint32_t>(key[i * 4 + 1]) << 16U) |
           (static_cast<std::uint32_t>(key[i * 4 + 2]) << 8U) |
           static_cast<std::uint32_t>(key[i * 4 + 3]);
  }

  const int total_words = 4 * (ctx.nr + 1);
  for (int i = nk; i < total_words; ++i) {
    std::uint32_t temp = w[i - 1];
    if (i % nk == 0) {
      temp = sub_word(rot_word(temp)) ^
             (static_cast<std::uint32_t>(kRcon[i / nk]) << 24U);
    } else if (nk > 6 && (i % nk) == 4) {
      temp = sub_word(temp);
    }
    w[i] = w[i - nk] ^ temp;
  }

  for (int i = 0; i < total_words; ++i) {
    ctx.round_keys[i * 4] = static_cast<std::uint8_t>((w[i] >> 24U) & 0xffU);
    ctx.round_keys[i * 4 + 1] =
        static_cast<std::uint8_t>((w[i] >> 16U) & 0xffU);
    ctx.round_keys[i * 4 + 2] = static_cast<std::uint8_t>((w[i] >> 8U) & 0xffU);
    ctx.round_keys[i * 4 + 3] = static_cast<std::uint8_t>(w[i] & 0xffU);
  }

  return ctx;
}

constexpr std::uint8_t xtime(std::uint8_t x) noexcept {
  return static_cast<std::uint8_t>((x << 1U) ^ (((x >> 7U) & 1U) * 0x1bU));
}

constexpr std::uint8_t gmul(std::uint8_t a, std::uint8_t b) noexcept {
  std::uint8_t p = 0;
  for (int i = 0; i < 8; ++i) {
    if ((b & 1U) != 0) {
      p ^= a;
    }
    a = xtime(a);
    b >>= 1U;
  }
  return p;
}

void add_round_key(std::uint8_t state[16], const std::uint8_t *rk) noexcept {
  for (int i = 0; i < 16; ++i) {
    state[i] ^= rk[i];
  }
}

void encrypt_block(const AesContext &ctx, const std::uint8_t in[16],
                   std::uint8_t out[16]) noexcept {
  std::uint8_t s[16]{};
  std::memcpy(s, in, 16);
  add_round_key(s, ctx.round_keys.data());

  for (int round = 1; round < ctx.nr; ++round) {
    for (int i = 0; i < 16; ++i) {
      s[i] = kSbox[s[i]];
    }

    std::uint8_t t = s[1];
    s[1] = s[5];
    s[5] = s[9];
    s[9] = s[13];
    s[13] = t;

    t = s[2];
    s[2] = s[10];
    s[10] = t;
    t = s[6];
    s[6] = s[14];
    s[14] = t;

    t = s[15];
    s[15] = s[11];
    s[11] = s[7];
    s[7] = s[3];
    s[3] = t;

    for (int c = 0; c < 4; ++c) {
      const int idx = c * 4;
      const std::uint8_t a0 = s[idx];
      const std::uint8_t a1 = s[idx + 1];
      const std::uint8_t a2 = s[idx + 2];
      const std::uint8_t a3 = s[idx + 3];
      const std::uint8_t tmp = a0 ^ a1 ^ a2 ^ a3;
      s[idx] ^= tmp ^ xtime(a0 ^ a1);
      s[idx + 1] ^= tmp ^ xtime(a1 ^ a2);
      s[idx + 2] ^= tmp ^ xtime(a2 ^ a3);
      s[idx + 3] ^= tmp ^ xtime(a3 ^ a0);
    }

    add_round_key(s, ctx.round_keys.data() + round * 16);
  }

  for (int i = 0; i < 16; ++i) {
    s[i] = kSbox[s[i]];
  }

  std::uint8_t t = s[1];
  s[1] = s[5];
  s[5] = s[9];
  s[9] = s[13];
  s[13] = t;

  t = s[2];
  s[2] = s[10];
  s[10] = t;
  t = s[6];
  s[6] = s[14];
  s[14] = t;

  t = s[15];
  s[15] = s[11];
  s[11] = s[7];
  s[7] = s[3];
  s[3] = t;

  add_round_key(s, ctx.round_keys.data() + ctx.nr * 16);
  std::memcpy(out, s, 16);
}

void decrypt_block(const AesContext &ctx, const std::uint8_t in[16],
                   std::uint8_t out[16]) noexcept {
  std::uint8_t s[16]{};
  std::memcpy(s, in, 16);
  add_round_key(s, ctx.round_keys.data() + ctx.nr * 16);

  for (int round = ctx.nr - 1; round >= 1; --round) {
    std::uint8_t t = s[13];
    s[13] = s[9];
    s[9] = s[5];
    s[5] = s[1];
    s[1] = t;

    t = s[2];
    s[2] = s[10];
    s[10] = t;
    t = s[6];
    s[6] = s[14];
    s[14] = t;

    t = s[3];
    s[3] = s[7];
    s[7] = s[11];
    s[11] = s[15];
    s[15] = t;

    for (int i = 0; i < 16; ++i) {
      s[i] = kInvSbox[s[i]];
    }

    add_round_key(s, ctx.round_keys.data() + round * 16);

    for (int c = 0; c < 4; ++c) {
      const int idx = c * 4;
      const std::uint8_t a0 = s[idx];
      const std::uint8_t a1 = s[idx + 1];
      const std::uint8_t a2 = s[idx + 2];
      const std::uint8_t a3 = s[idx + 3];
      s[idx] =
          gmul(a0, 0x0e) ^ gmul(a1, 0x0b) ^ gmul(a2, 0x0d) ^ gmul(a3, 0x09);
      s[idx + 1] =
          gmul(a0, 0x09) ^ gmul(a1, 0x0e) ^ gmul(a2, 0x0b) ^ gmul(a3, 0x0d);
      s[idx + 2] =
          gmul(a0, 0x0d) ^ gmul(a1, 0x09) ^ gmul(a2, 0x0e) ^ gmul(a3, 0x0b);
      s[idx + 3] =
          gmul(a0, 0x0b) ^ gmul(a1, 0x0d) ^ gmul(a2, 0x09) ^ gmul(a3, 0x0e);
    }
  }

  std::uint8_t t = s[13];
  s[13] = s[9];
  s[9] = s[5];
  s[5] = s[1];
  s[1] = t;

  t = s[2];
  s[2] = s[10];
  s[10] = t;
  t = s[6];
  s[6] = s[14];
  s[14] = t;

  t = s[3];
  s[3] = s[7];
  s[7] = s[11];
  s[11] = s[15];
  s[15] = t;

  for (int i = 0; i < 16; ++i) {
    s[i] = kInvSbox[s[i]];
  }

  add_round_key(s, ctx.round_keys.data());
  std::memcpy(out, s, 16);
}

std::vector<std::uint8_t> pkcs7_pad(std::span<const std::uint8_t> data) {
  const std::size_t pad = 16 - (data.size() % 16);
  std::vector<std::uint8_t> out;
  out.reserve(data.size() + pad);
  out.insert(out.end(), data.begin(), data.end());
  out.insert(out.end(), pad, static_cast<std::uint8_t>(pad));
  return out;
}

Result<std::vector<std::uint8_t>> pkcs7_unpad(std::vector<std::uint8_t> data) {
  if (data.empty() || data.size() % 16 != 0) {
    return make_error(Errc::CryptoFailure, "Invalid PKCS7 block length");
  }
  const std::size_t pad = data.back();
  if (pad == 0 || pad > 16 || pad > data.size()) {
    return make_error(Errc::CryptoFailure, "Invalid PKCS7 padding byte");
  }
  std::uint8_t diff = 0;
  for (std::size_t i = data.size() - pad; i < data.size(); ++i) {
    diff |= static_cast<std::uint8_t>(data[i] ^ pad);
  }
  if (diff != 0) {
    return make_error(Errc::CryptoFailure, "Corrupted PKCS7 padding");
  }
  data.resize(data.size() - pad);
  return data;
}

void ghash_mul(std::array<std::uint8_t, 16> &x,
               const std::array<std::uint8_t, 16> &h) noexcept {
  std::array<std::uint8_t, 16> z{};
  std::array<std::uint8_t, 16> v = h;

  for (int i = 0; i < 128; ++i) {
    const std::uint8_t bit =
        static_cast<std::uint8_t>((x[i / 8] >> (7 - (i % 8))) & 1U);
    const std::uint8_t mask = static_cast<std::uint8_t>(0U - bit);
    for (int j = 0; j < 16; ++j) {
      z[j] ^= static_cast<std::uint8_t>(v[j] & mask);
    }
    const std::uint8_t lsb = static_cast<std::uint8_t>(v[15] & 1U);
    for (int j = 15; j > 0; --j) {
      v[j] = static_cast<std::uint8_t>((v[j] >> 1U) | (v[j - 1] << 7U));
    }
    v[0] >>= 1U;
    if (lsb != 0) {
      v[0] ^= 0xe1U;
    }
  }
  x = z;
}

void ghash_update(std::array<std::uint8_t, 16> &y,
                  const std::array<std::uint8_t, 16> &h,
                  std::span<const std::uint8_t> data) noexcept {
  std::size_t offset = 0;
  while (offset + 16 <= data.size()) {
    for (int i = 0; i < 16; ++i) {
      y[i] ^= data[offset + i];
    }
    ghash_mul(y, h);
    offset += 16;
  }
  if (offset < data.size()) {
    const std::size_t rem = data.size() - offset;
    for (std::size_t i = 0; i < rem; ++i) {
      y[i] ^= data[offset + i];
    }
    ghash_mul(y, h);
  }
}

std::array<std::uint8_t, 16>
ghash_compute(const std::array<std::uint8_t, 16> &h,
              std::span<const std::uint8_t> aad,
              std::span<const std::uint8_t> ct) noexcept {
  std::array<std::uint8_t, 16> y{};
  ghash_update(y, h, aad);
  ghash_update(y, h, ct);

  std::array<std::uint8_t, 16> len_block{};
  const std::uint64_t aad_bits = static_cast<std::uint64_t>(aad.size()) * 8ULL;
  const std::uint64_t ct_bits = static_cast<std::uint64_t>(ct.size()) * 8ULL;
  for (int i = 0; i < 8; ++i) {
    len_block[7 - i] =
        static_cast<std::uint8_t>((aad_bits >> (i * 8)) & 0xffULL);
    len_block[15 - i] =
        static_cast<std::uint8_t>((ct_bits >> (i * 8)) & 0xffULL);
  }
  ghash_update(y, h, len_block);
  return y;
}

void inc32(std::array<std::uint8_t, 16> &ctr) noexcept {
  std::uint32_t v = (static_cast<std::uint32_t>(ctr[12]) << 24U) |
                    (static_cast<std::uint32_t>(ctr[13]) << 16U) |
                    (static_cast<std::uint32_t>(ctr[14]) << 8U) |
                    static_cast<std::uint32_t>(ctr[15]);
  ++v;
  ctr[12] = static_cast<std::uint8_t>((v >> 24U) & 0xffU);
  ctr[13] = static_cast<std::uint8_t>((v >> 16U) & 0xffU);
  ctr[14] = static_cast<std::uint8_t>((v >> 8U) & 0xffU);
  ctr[15] = static_cast<std::uint8_t>(v & 0xffU);
}

std::array<std::uint8_t, 16>
gcm_initial_j0(const std::array<std::uint8_t, 16> &h,
               std::span<const std::uint8_t> iv) noexcept {
  if (iv.size() == 12) {
    std::array<std::uint8_t, 16> j0{};
    std::memcpy(j0.data(), iv.data(), 12);
    j0[15] = 1U;
    return j0;
  }
  return ghash_compute(h, {}, iv);
}

std::vector<std::uint8_t> gctr(const AesContext &ctx,
                               std::array<std::uint8_t, 16> icb,
                               std::span<const std::uint8_t> input) {
  std::vector<std::uint8_t> out(input.size());
  std::array<std::uint8_t, 16> ks{};
  std::size_t offset = 0;
  while (offset < input.size()) {
    encrypt_block(ctx, icb.data(), ks.data());
    inc32(icb);
    const std::size_t take =
        (input.size() - offset < 16) ? (input.size() - offset) : 16;
    for (std::size_t i = 0; i < take; ++i) {
      out[offset + i] = static_cast<std::uint8_t>(input[offset + i] ^ ks[i]);
    }
    offset += take;
  }
  return out;
}

}

Result<std::vector<std::uint8_t>>
aes_ecb_encrypt(std::span<const std::uint8_t> key,
                std::span<const std::uint8_t> plaintext) {
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));
  auto padded = pkcs7_pad(plaintext);
  std::vector<std::uint8_t> out(padded.size());
  for (std::size_t i = 0; i < padded.size(); i += 16) {
    encrypt_block(ctx, padded.data() + i, out.data() + i);
  }
  return out;
}

Result<std::vector<std::uint8_t>>
aes_ecb_decrypt(std::span<const std::uint8_t> key,
                std::span<const std::uint8_t> ciphertext) {
  if (ciphertext.empty() || ciphertext.size() % 16 != 0) {
    return make_error(Errc::InvalidArgument,
                      "AES-ECB ciphertext length must be a multiple of 16");
  }
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));
  std::vector<std::uint8_t> out(ciphertext.size());
  for (std::size_t i = 0; i < ciphertext.size(); i += 16) {
    decrypt_block(ctx, ciphertext.data() + i, out.data() + i);
  }
  return pkcs7_unpad(std::move(out));
}

Result<std::vector<std::uint8_t>>
aes_cbc_encrypt(std::span<const std::uint8_t> key,
                std::span<const std::uint8_t> iv,
                std::span<const std::uint8_t> plaintext) {
  if (iv.size() != 16) {
    return make_error(Errc::InvalidArgument, "AES-CBC IV must be 16 bytes");
  }
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));
  auto padded = pkcs7_pad(plaintext);
  std::vector<std::uint8_t> out(padded.size());
  std::array<std::uint8_t, 16> prev{};
  std::memcpy(prev.data(), iv.data(), 16);

  for (std::size_t i = 0; i < padded.size(); i += 16) {
    std::array<std::uint8_t, 16> block{};
    for (int j = 0; j < 16; ++j) {
      block[j] = static_cast<std::uint8_t>(padded[i + j] ^ prev[j]);
    }
    encrypt_block(ctx, block.data(), out.data() + i);
    std::memcpy(prev.data(), out.data() + i, 16);
  }
  return out;
}

Result<std::vector<std::uint8_t>>
aes_cbc_decrypt(std::span<const std::uint8_t> key,
                std::span<const std::uint8_t> iv,
                std::span<const std::uint8_t> ciphertext) {
  if (iv.size() != 16) {
    return make_error(Errc::InvalidArgument, "AES-CBC IV must be 16 bytes");
  }
  if (ciphertext.empty() || ciphertext.size() % 16 != 0) {
    return make_error(Errc::InvalidArgument,
                      "AES-CBC ciphertext length must be a multiple of 16");
  }
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));
  std::vector<std::uint8_t> out(ciphertext.size());
  std::array<std::uint8_t, 16> prev{};
  std::memcpy(prev.data(), iv.data(), 16);

  for (std::size_t i = 0; i < ciphertext.size(); i += 16) {
    decrypt_block(ctx, ciphertext.data() + i, out.data() + i);
    for (int j = 0; j < 16; ++j) {
      out[i + j] ^= prev[j];
    }
    std::memcpy(prev.data(), ciphertext.data() + i, 16);
  }
  return pkcs7_unpad(std::move(out));
}

Result<AesGcmSealed> aes_gcm_encrypt(std::span<const std::uint8_t> key,
                                     std::span<const std::uint8_t> iv,
                                     std::span<const std::uint8_t> aad,
                                     std::span<const std::uint8_t> plaintext) {
  if (iv.empty()) {
    return make_error(Errc::InvalidArgument, "AES-GCM IV cannot be empty");
  }
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));

  std::array<std::uint8_t, 16> zero{};
  std::array<std::uint8_t, 16> h{};
  encrypt_block(ctx, zero.data(), h.data());

  const auto j0 = gcm_initial_j0(h, iv);
  auto icb = j0;
  inc32(icb);

  AesGcmSealed sealed{};
  sealed.ciphertext = gctr(ctx, icb, plaintext);

  const auto s = ghash_compute(h, aad, sealed.ciphertext);
  std::array<std::uint8_t, 16> ej0{};
  encrypt_block(ctx, j0.data(), ej0.data());
  for (int i = 0; i < 16; ++i) {
    sealed.tag[i] = static_cast<std::uint8_t>(ej0[i] ^ s[i]);
  }
  return sealed;
}

Result<std::vector<std::uint8_t>> aes_gcm_decrypt(
    std::span<const std::uint8_t> key, std::span<const std::uint8_t> iv,
    std::span<const std::uint8_t> aad, std::span<const std::uint8_t> ciphertext,
    std::span<const std::uint8_t> tag) {
  if (iv.empty() || tag.size() != 16) {
    return make_error(Errc::InvalidArgument, "Invalid AES-GCM IV or tag size");
  }
  BMN_TRY_ASSIGN(const auto ctx, aes_init(key));

  std::array<std::uint8_t, 16> zero{};
  std::array<std::uint8_t, 16> h{};
  encrypt_block(ctx, zero.data(), h.data());

  const auto j0 = gcm_initial_j0(h, iv);
  const auto s = ghash_compute(h, aad, ciphertext);
  std::array<std::uint8_t, 16> ej0{};
  encrypt_block(ctx, j0.data(), ej0.data());

  std::uint8_t diff = 0;
  for (int i = 0; i < 16; ++i) {
    diff |= static_cast<std::uint8_t>((ej0[i] ^ s[i]) ^ tag[i]);
  }
  if (diff != 0) {
    return make_error(Errc::CryptoFailure,
                      "AES-GCM authentication tag mismatch");
  }

  auto icb = j0;
  inc32(icb);
  return gctr(ctx, icb, ciphertext);
}

}
