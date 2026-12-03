#pragma once
// md5.hpp compatibility shim for legacy mongo:: namespace
// Provides the C-style MD5 API used by legacy Robo 3T code

#include <string>
#include <cstdint>
#include <array>
#include <cstring>

namespace mongo {

// C-style types expected by legacy code
using md5_byte_t = uint8_t;
using md5_word_t = uint32_t;

struct md5_state_t {
    md5_word_t count[2];
    md5_word_t abcd[4];
    md5_byte_t buf[64];
};

// Legacy expects md5digest as uint8_t[16]
using md5digest = md5_byte_t[16];

// C-style functions
inline void md5_init(md5_state_t* pms) {
    pms->count[0] = pms->count[1] = 0;
    pms->abcd[0] = 0x67452301;
    pms->abcd[1] = 0xefcdab89;
    pms->abcd[2] = 0x98badcfe;
    pms->abcd[3] = 0x10325476;
    std::memset(pms->buf, 0, sizeof(pms->buf));
}

// MD5 transform constants and functions
static const md5_word_t md5_T[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
    0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
    0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
    0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
    0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
    0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
    0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
    0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
    0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

static const uint8_t md5_s[64] = {
    7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,
    5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,
    4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,
    6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21
};

inline md5_word_t md5_rotl(md5_word_t x, int n) {
    return (x << n) | (x >> (32 - n));
}

inline void md5_process(md5_state_t* pms, const md5_byte_t* data) {
    md5_word_t a = pms->abcd[0], b = pms->abcd[1], c = pms->abcd[2], d = pms->abcd[3];
    md5_word_t x[16];

    for (int i = 0; i < 16; ++i) {
        x[i] = static_cast<md5_word_t>(data[i * 4])
             | (static_cast<md5_word_t>(data[i * 4 + 1]) << 8)
             | (static_cast<md5_word_t>(data[i * 4 + 2]) << 16)
             | (static_cast<md5_word_t>(data[i * 4 + 3]) << 24);
    }

    auto FF = [](md5_word_t a, md5_word_t b, md5_word_t c, md5_word_t d, md5_word_t x, int s, md5_word_t t) {
        return b + md5_rotl(a + (b & c | ~b & d) + x + t, s);
    };
    auto GG = [](md5_word_t a, md5_word_t b, md5_word_t c, md5_word_t d, md5_word_t x, int s, md5_word_t t) {
        return b + md5_rotl(a + (b & d | c & ~d) + x + t, s);
    };
    auto HH = [](md5_word_t a, md5_word_t b, md5_word_t c, md5_word_t d, md5_word_t x, int s, md5_word_t t) {
        return b + md5_rotl(a + (b ^ c ^ d) + x + t, s);
    };
    auto II = [](md5_word_t a, md5_word_t b, md5_word_t c, md5_word_t d, md5_word_t x, int s, md5_word_t t) {
        return b + md5_rotl(a + (c ^ (b | ~d)) + x + t, s);
    };

#define OP(f, a, b, c, d, k, s, t) a = f(a, b, c, d, x[k], s, t)

    OP(FF, a, b, c, d,  0,  7, md5_T[ 0]); OP(FF, d, a, b, c,  1, 12, md5_T[ 1]);
    OP(FF, c, d, a, b,  2, 17, md5_T[ 2]); OP(FF, b, c, d, a,  3, 22, md5_T[ 3]);
    OP(FF, a, b, c, d,  4,  7, md5_T[ 4]); OP(FF, d, a, b, c,  5, 12, md5_T[ 5]);
    OP(FF, c, d, a, b,  6, 17, md5_T[ 6]); OP(FF, b, c, d, a,  7, 22, md5_T[ 7]);
    OP(FF, a, b, c, d,  8,  7, md5_T[ 8]); OP(FF, d, a, b, c,  9, 12, md5_T[ 9]);
    OP(FF, c, d, a, b, 10, 17, md5_T[10]); OP(FF, b, c, d, a, 11, 22, md5_T[11]);
    OP(FF, a, b, c, d, 12,  7, md5_T[12]); OP(FF, d, a, b, c, 13, 12, md5_T[13]);
    OP(FF, c, d, a, b, 14, 17, md5_T[14]); OP(FF, b, c, d, a, 15, 22, md5_T[15]);

    OP(GG, a, b, c, d,  1,  5, md5_T[16]); OP(GG, d, a, b, c,  6,  9, md5_T[17]);
    OP(GG, c, d, a, b, 11, 14, md5_T[18]); OP(GG, b, c, d, a,  0, 20, md5_T[19]);
    OP(GG, a, b, c, d,  5,  5, md5_T[20]); OP(GG, d, a, b, c, 10,  9, md5_T[21]);
    OP(GG, c, d, a, b, 15, 14, md5_T[22]); OP(GG, b, c, d, a,  4, 20, md5_T[23]);
    OP(GG, a, b, c, d,  9,  5, md5_T[24]); OP(GG, d, a, b, c, 14,  9, md5_T[25]);
    OP(GG, c, d, a, b,  3, 14, md5_T[26]); OP(GG, b, c, d, a,  8, 20, md5_T[27]);
    OP(GG, a, b, c, d, 13,  5, md5_T[28]); OP(GG, d, a, b, c,  2,  9, md5_T[29]);
    OP(GG, c, d, a, b,  7, 14, md5_T[30]); OP(GG, b, c, d, a, 12, 20, md5_T[31]);

    OP(HH, a, b, c, d,  5,  4, md5_T[32]); OP(HH, d, a, b, c,  8, 11, md5_T[33]);
    OP(HH, c, d, a, b, 11, 16, md5_T[34]); OP(HH, b, c, d, a, 14, 23, md5_T[35]);
    OP(HH, a, b, c, d,  1,  4, md5_T[36]); OP(HH, d, a, b, c, 10, 11, md5_T[37]);
    OP(HH, c, d, a, b,  7, 16, md5_T[38]); OP(HH, b, c, d, a,  0, 23, md5_T[39]);
    OP(HH, a, b, c, d,  9,  4, md5_T[40]); OP(HH, d, a, b, c, 12, 11, md5_T[41]);
    OP(HH, c, d, a, b,  3, 16, md5_T[42]); OP(HH, b, c, d, a,  6, 23, md5_T[43]);
    OP(HH, a, b, c, d, 11,  4, md5_T[44]); OP(HH, d, a, b, c, 14, 11, md5_T[45]);
    OP(HH, c, d, a, b,  7, 16, md5_T[46]); OP(HH, b, c, d, a,  0, 23, md5_T[47]);

    OP(II, a, b, c, d,  0,  6, md5_T[48]); OP(II, d, a, b, c,  7, 10, md5_T[49]);
    OP(II, c, d, a, b, 14, 15, md5_T[50]); OP(II, b, c, d, a,  5, 21, md5_T[51]);
    OP(II, a, b, c, d, 12,  6, md5_T[52]); OP(II, d, a, b, c, 15, 10, md5_T[53]);
    OP(II, c, d, a, b,  6, 15, md5_T[54]); OP(II, b, c, d, a, 13, 21, md5_T[55]);
    OP(II, a, b, c, d,  3,  6, md5_T[56]); OP(II, d, a, b, c, 10, 10, md5_T[57]);
    OP(II, c, d, a, b,  1, 15, md5_T[58]); OP(II, b, c, d, a,  8, 21, md5_T[59]);
    OP(II, a, b, c, d, 15,  6, md5_T[60]); OP(II, d, a, b, c,  4, 10, md5_T[61]);
    OP(II, c, d, a, b, 11, 15, md5_T[62]); OP(II, b, c, d, a,  2, 21, md5_T[63]);

#undef OP

    pms->abcd[0] += a;
    pms->abcd[1] += b;
    pms->abcd[2] += c;
    pms->abcd[3] += d;
}

inline void md5_append(md5_state_t* pms, const md5_byte_t* data, size_t nbytes) {
    size_t buf_len = pms->count[0] >> 3 & 0x3F;
    pms->count[0] += static_cast<md5_word_t>(nbytes << 3);
    if (pms->count[0] < static_cast<md5_word_t>(nbytes << 3))
        pms->count[1]++;
    pms->count[1] += static_cast<md5_word_t>(nbytes >> 29);

    if (buf_len > 0) {
        size_t need = 64 - buf_len;
        if (nbytes >= need) {
            std::memcpy(pms->buf + buf_len, data, need);
            md5_process(pms, pms->buf);
            data += need;
            nbytes -= need;
            buf_len = 0;
        } else {
            std::memcpy(pms->buf + buf_len, data, nbytes);
            return;
        }
    }

    while (nbytes >= 64) {
        md5_process(pms, data);
        data += 64;
        nbytes -= 64;
    }

    if (nbytes > 0) {
        std::memcpy(pms->buf, data, nbytes);
    }
}

inline void md5_finish(md5_state_t* pms, md5digest& digest) {
    size_t buf_len = pms->count[0] >> 3 & 0x3F;
    pms->buf[buf_len++] = 0x80;

    if (buf_len > 56) {
        std::memset(pms->buf + buf_len, 0, 64 - buf_len);
        md5_process(pms, pms->buf);
        buf_len = 0;
    }
    std::memset(pms->buf + buf_len, 0, 56 - buf_len);

    md5_word_t bits_lo = pms->count[0];
    md5_word_t bits_hi = pms->count[1];
    pms->buf[56] = static_cast<md5_byte_t>(bits_lo);
    pms->buf[57] = static_cast<md5_byte_t>(bits_lo >> 8);
    pms->buf[58] = static_cast<md5_byte_t>(bits_lo >> 16);
    pms->buf[59] = static_cast<md5_byte_t>(bits_lo >> 24);
    pms->buf[60] = static_cast<md5_byte_t>(bits_hi);
    pms->buf[61] = static_cast<md5_byte_t>(bits_hi >> 8);
    pms->buf[62] = static_cast<md5_byte_t>(bits_hi >> 16);
    pms->buf[63] = static_cast<md5_byte_t>(bits_hi >> 24);
    md5_process(pms, pms->buf);

    for (int i = 0; i < 4; ++i) {
        digest[i * 4] = static_cast<md5_byte_t>(pms->abcd[i]);
        digest[i * 4 + 1] = static_cast<md5_byte_t>(pms->abcd[i] >> 8);
        digest[i * 4 + 2] = static_cast<md5_byte_t>(pms->abcd[i] >> 16);
        digest[i * 4 + 3] = static_cast<md5_byte_t>(pms->abcd[i] >> 24);
    }
}

// Helper functions used by legacy code
inline std::string digestToString(const md5digest& d) {
    static const char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(32);
    for (int i = 0; i < 16; ++i) {
        uint8_t byte = d[i];
        result.push_back(hex[byte >> 4]);
        result.push_back(hex[byte & 0xF]);
    }
    return result;
}

inline std::string md5digest_str(const std::string& input) {
    md5_state_t st;
    md5_init(&st);
    md5_append(&st, reinterpret_cast<const md5_byte_t*>(input.data()), input.size());
    md5digest d;
    md5_finish(&st, d);
    return digestToString(d);
}

inline void md5_compute(const std::string& input, md5digest& d) {
    md5_state_t st;
    md5_init(&st);
    md5_append(&st, reinterpret_cast<const md5_byte_t*>(input.data()), input.size());
    md5_finish(&st, d);
}

} // namespace mongo