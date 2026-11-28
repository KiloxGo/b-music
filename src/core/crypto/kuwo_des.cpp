#include <core/crypto/crypto.hpp>

#include <array>

namespace b_music_base_ncm::crypto {

namespace {

constexpr std::array<std::uint8_t, 8> kKuwoSecretKey = {'y', 'l', 'z', 's',
                                                        'x', 'k', 'w', 'm'};

constexpr std::array<int, 64> kArrayIp = {
    57, 49, 41, 33, 25, 17, 9,  1, 59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7,
    56, 48, 40, 32, 24, 16, 8,  0, 58, 50, 42, 34, 26, 18, 10, 2,
    60, 52, 44, 36, 28, 20, 12, 4, 62, 54, 46, 38, 30, 22, 14, 6};

constexpr std::array<int, 64> kArrayE = {
    31, 0,  1,  2,  3,  4,  -1, -1, 3,  4,  5,  6,  7,  8,  -1, -1,
    7,  8,  9,  10, 11, 12, -1, -1, 11, 12, 13, 14, 15, 16, -1, -1,
    15, 16, 17, 18, 19, 20, -1, -1, 19, 20, 21, 22, 23, 24, -1, -1,
    23, 24, 25, 26, 27, 28, -1, -1, 27, 28, 29, 30, 31, 30, -1, -1};

constexpr std::uint8_t kMatrixNsBox[8][64] = {
    {14, 4,  3,  15, 2,  13, 5, 3,  13, 14, 6,  9,  11, 2,  0, 5,
     4,  1,  10, 12, 15, 6,  9, 10, 1,  8,  12, 7,  8,  11, 7, 0,
     0,  15, 10, 5,  14, 4,  9, 10, 7,  8,  12, 3,  13, 1,  3, 6,
     15, 12, 6,  11, 2,  9,  5, 0,  4,  2,  11, 14, 1,  7,  8, 13},
    {15, 0,  9,  5,  6,  10, 12, 9, 8,  7,  2,  12, 3,  13, 5,  2,
     1,  14, 7,  8,  11, 4,  0,  3, 14, 11, 13, 6,  4,  1,  10, 15,
     3,  13, 12, 11, 15, 3,  6,  0, 4,  10, 1,  7,  8,  4,  11, 14,
     13, 8,  0,  6,  2,  15, 9,  5, 7,  1,  10, 12, 14, 2,  5,  9},
    {10, 13, 1,  11, 6, 8,  11, 5,  9,  4,  12, 2,  15, 3, 2,  14,
     0,  6,  13, 1,  3, 15, 4,  10, 14, 9,  7,  12, 5,  0, 8,  7,
     13, 1,  2,  4,  3, 6,  12, 11, 0,  13, 5,  14, 6,  8, 15, 2,
     7,  10, 8,  15, 4, 9,  11, 5,  9,  0,  14, 3,  10, 7, 1,  12},
    {7,  10, 1, 15, 0,  12, 11, 5,  14, 9, 8,  3,  9,  7,  4,  8,
     13, 6,  2, 1,  6,  11, 12, 2,  3,  0, 5,  14, 10, 13, 15, 4,
     13, 3,  4, 9,  6,  10, 1,  12, 11, 0, 2,  5,  0,  13, 14, 2,
     8,  15, 7, 4,  15, 1,  10, 7,  5,  6, 12, 11, 3,  8,  9,  14},
    {2,  4,  8, 15, 7,  10, 13, 6,  4,  1,  3,  12, 11, 7,  14, 0,
     12, 2,  5, 9,  10, 13, 0,  3,  1,  11, 15, 5,  6,  8,  9,  14,
     14, 11, 5, 6,  4,  1,  3,  10, 2,  12, 15, 0,  13, 2,  8,  5,
     11, 8,  0, 15, 7,  14, 9,  4,  12, 7,  10, 9,  1,  13, 6,  3},
    {12, 9,  0,  7,  9,  2, 14, 1,  10, 15, 3,  4,  6, 12, 5,  11,
     1,  14, 13, 0,  2,  8, 7,  13, 15, 5,  4,  10, 8, 3,  11, 6,
     10, 4,  6,  11, 7,  9, 0,  6,  4,  2,  13, 1,  9, 15, 3,  8,
     15, 3,  1,  14, 12, 5, 11, 0,  2,  12, 14, 7,  5, 10, 8,  13},
    {4,  1,  3,  10, 15, 12, 5,  0,  2,  11, 9,  6,  8,  7,  6, 9,
     11, 4,  12, 15, 0,  3,  10, 5,  14, 13, 7,  8,  13, 14, 1, 2,
     13, 6,  14, 9,  4,  1,  2,  14, 11, 13, 5,  0,  1,  10, 8, 3,
     0,  11, 3,  5,  9,  4,  15, 2,  7,  8,  12, 15, 10, 7,  6, 12},
    {13, 7,  10, 0,  6,  9,  5,  15, 8,  4,  3,  10, 11, 14, 12, 5,
     2,  11, 9,  6,  15, 12, 0,  3,  4,  1,  14, 13, 1,  2,  7,  8,
     1,  2,  12, 15, 10, 4,  0,  3,  13, 14, 6,  9,  7,  8,  9,  6,
     15, 1,  5,  12, 3,  10, 14, 5,  8,  7,  11, 0,  4,  13, 2,  11}};

constexpr std::array<int, 32> kArrayP = {
    15, 6, 19, 20, 28, 11, 27, 16, 0,  14, 22, 25, 4,  17, 30, 9,
    1,  7, 23, 13, 31, 26, 2,  8,  18, 12, 29, 5,  21, 10, 3,  24};

constexpr std::array<int, 64> kArrayIp1 = {
    39, 7, 47, 15, 55, 23, 63, 31, 38, 6, 46, 14, 54, 22, 62, 30,
    37, 5, 45, 13, 53, 21, 61, 29, 36, 4, 44, 12, 52, 20, 60, 28,
    35, 3, 43, 11, 51, 19, 59, 27, 34, 2, 42, 10, 50, 18, 58, 26,
    33, 1, 41, 9,  49, 17, 57, 25, 32, 0, 40, 8,  48, 16, 56, 24};

constexpr std::array<int, 56> kArrayPc1 = {
    56, 48, 40, 32, 24, 16, 8,  0,  57, 49, 41, 33, 25, 17, 9,  1,  58, 50, 42,
    34, 26, 18, 10, 2,  59, 51, 43, 35, 62, 54, 46, 38, 30, 22, 14, 6,  61, 53,
    45, 37, 29, 21, 13, 5,  60, 52, 44, 36, 28, 20, 12, 4,  27, 19, 11, 3};

constexpr std::array<int, 64> kArrayPc2 = {
    13, 16, 10, 23, 0,  4,  -1, -1, 2,  27, 14, 5,  20, 9,  -1, -1,
    22, 18, 11, 3,  25, 7,  -1, -1, 15, 6,  26, 19, 12, 1,  -1, -1,
    40, 51, 30, 36, 46, 54, -1, -1, 29, 39, 50, 44, 32, 47, -1, -1,
    43, 48, 38, 55, 33, 52, -1, -1, 45, 41, 49, 35, 28, 31, -1, -1};

constexpr std::array<unsigned int, 16> kArrayLs = {1, 1, 2, 2, 2, 2, 2, 2,
                                                   1, 2, 2, 2, 2, 2, 2, 1};

constexpr std::array<std::uint64_t, 3> kArrayLsMask = {
    0x0000000000000000ULL, 0x0000000000100001ULL, 0x0000000000300003ULL};

std::uint64_t bit_transform(const int *table, int len,
                            std::uint64_t source) noexcept {
  std::uint64_t dest = 0;
  for (int i = 0; i < len; ++i) {
    if (table[i] >= 0 &&
        ((source >> static_cast<unsigned int>(table[i])) & 1ULL) != 0) {
      dest |= (1ULL << static_cast<unsigned int>(i));
    }
  }
  return dest;
}

std::array<std::uint64_t, 16> des_sub_keys(std::uint64_t key,
                                           bool decrypt) noexcept {
  std::array<std::uint64_t, 16> k{};
  std::uint64_t temp = bit_transform(kArrayPc1.data(), 56, key);
  for (int j = 0; j < 16; ++j) {
    const unsigned int ls = kArrayLs[j];
    const std::uint64_t mask = kArrayLsMask[ls];
    temp = ((temp & mask) << (28U - ls)) | ((temp & (~mask)) >> ls);
    k[j] = bit_transform(kArrayPc2.data(), 64, temp);
  }
  if (decrypt) {
    for (int j = 0; j < 8; ++j) {
      const std::uint64_t t = k[j];
      k[j] = k[15 - j];
      k[15 - j] = t;
    }
  }
  return k;
}

std::uint64_t des64(const std::array<std::uint64_t, 16> &sub_keys,
                    std::uint64_t data) noexcept {
  std::uint64_t out = bit_transform(kArrayIp.data(), 64, data);
  std::uint32_t left = static_cast<std::uint32_t>(out & 0xffffffffULL);
  std::uint32_t right =
      static_cast<std::uint32_t>((out >> 32U) & 0xffffffffULL);

  for (int i = 0; i < 16; ++i) {
    std::uint64_t r = right;
    r = bit_transform(kArrayE.data(), 64, r);
    r ^= sub_keys[i];

    std::uint32_t s_out = 0;
    for (int sbi = 7; sbi >= 0; --sbi) {
      s_out <<= 4U;
      const std::uint8_t idx = static_cast<std::uint8_t>(
          (r >> static_cast<unsigned int>(sbi * 8)) & 0x3fULL);
      s_out |= kMatrixNsBox[sbi][idx];
    }

    r = bit_transform(kArrayP.data(), 32, s_out);
    const std::uint32_t prev_left = left;
    left = right;
    right = prev_left ^ static_cast<std::uint32_t>(r);
  }

  const std::uint32_t tmp = left;
  left = right;
  right = tmp;

  out = (static_cast<std::uint64_t>(right) << 32U) |
        static_cast<std::uint64_t>(left);
  return bit_transform(kArrayIp1.data(), 64, out);
}

std::uint64_t pack_key64(std::span<const std::uint8_t> key) noexcept {
  std::uint64_t keyl = 0;
  const std::size_t n = key.size() < 8 ? key.size() : 8;
  for (std::size_t i = 0; i < n; ++i) {
    const auto signed_byte =
        static_cast<std::int64_t>(static_cast<std::int8_t>(key[i]));
    keyl |= static_cast<std::uint64_t>(signed_byte)
            << static_cast<unsigned int>(i * 8);
  }
  return keyl;
}

}

std::span<const std::uint8_t> kuwo_secret_key() noexcept {
  return kKuwoSecretKey;
}

std::vector<std::uint8_t>
kuwo_des_encrypt_ksing(std::span<const std::uint8_t> src,
                       std::span<const std::uint8_t> key) {
  const auto sub_key = des_sub_keys(pack_key64(key), false);
  const std::size_t num = src.size() / 8;

  std::vector<std::uint64_t> encrypted(num + 1, 0);
  for (std::size_t i = 0; i < num; ++i) {
    std::uint64_t block = 0;
    for (std::size_t j = 0; j < 8; ++j) {
      block |= static_cast<std::uint64_t>(src[i * 8 + j])
               << static_cast<unsigned int>(j * 8);
    }
    encrypted[i] = des64(sub_key, block);
  }

  const std::size_t tail_num = src.size() % 8;
  std::uint64_t tail64 = 0;
  for (std::size_t i = 0; i < tail_num; ++i) {
    tail64 |= static_cast<std::uint64_t>(src[num * 8 + i])
              << static_cast<unsigned int>(i * 8);
  }
  encrypted[num] = des64(sub_key, tail64);

  std::vector<std::uint8_t> out(encrypted.size() * 8);
  std::size_t pos = 0;
  for (std::uint64_t val : encrypted) {
    for (unsigned int j = 0; j < 8; ++j) {
      out[pos++] = static_cast<std::uint8_t>((val >> (j * 8U)) & 0xffULL);
    }
  }
  return out;
}

std::vector<std::uint8_t>
kuwo_des_decrypt_ksing(std::span<const std::uint8_t> src,
                       std::span<const std::uint8_t> key) {
  const auto sub_key = des_sub_keys(pack_key64(key), true);
  const std::size_t num = src.size() / 8;

  std::vector<std::uint8_t> out(num * 8);
  for (std::size_t i = 0; i < num; ++i) {
    std::uint64_t block = 0;
    for (std::size_t j = 0; j < 8; ++j) {
      block |= static_cast<std::uint64_t>(src[i * 8 + j])
               << static_cast<unsigned int>(j * 8);
    }
    const std::uint64_t plain = des64(sub_key, block);
    for (unsigned int j = 0; j < 8; ++j) {
      out[i * 8 + j] = static_cast<std::uint8_t>((plain >> (j * 8U)) & 0xffULL);
    }
  }
  return out;
}

}
