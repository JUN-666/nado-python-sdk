#include "nado/keccak256.hpp"
#include <cstring>
#include <vector>

namespace nado {

namespace {

const uint64_t keccakf_rndc[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
    0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
    0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
    0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
    0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};

const int keccakf_rotc[24] = {
    1,  3,  6,  10, 15, 21, 28, 36, 45, 55, 2,  14,
    27, 41, 56, 8,  25, 43, 62, 18, 39, 61, 20, 44
};

const int keccakf_piln[24] = {
    10, 7,  11, 17, 18, 3, 5,  16, 8,  21, 24, 4,
    15, 23, 19, 13, 12, 2, 20, 14, 22, 9,  6,  1
};

uint64_t rotl64(uint64_t x, int y) {
    return (x << y) | (x >> (64 - y));
}

void sha3_keccakf(uint64_t st[25]) {
    int i, j, r;
    uint64_t t, bc[5];

    for (r = 0; r < 24; r++) {
        // Theta
        for (i = 0; i < 5; i++)
            bc[i] = st[i] ^ st[i + 5] ^ st[i + 10] ^ st[i + 15] ^ st[i + 20];

        for (i = 0; i < 5; i++) {
            t = bc[(i + 4) % 5] ^ rotl64(bc[(i + 1) % 5], 1);
            for (j = 0; j < 25; j += 5)
                st[j + i] ^= t;
        }

        // Rho Pi
        t = st[1];
        for (i = 0; i < 24; i++) {
            j = keccakf_piln[i];
            bc[0] = st[j];
            st[j] = rotl64(t, keccakf_rotc[i]);
            t = bc[0];
        }

        // Chi
        for (j = 0; j < 25; j += 5) {
            for (i = 0; i < 5; i++)
                bc[i] = st[j + i];
            for (i = 0; i < 5; i++)
                st[j + i] ^= (~bc[(i + 1) % 5]) & bc[(i + 2) % 5];
        }

        // Iota
        st[0] ^= keccakf_rndc[r];
    }
}

} // namespace

std::vector<uint8_t> Keccak256::hash(const uint8_t* data, size_t len) {
    uint64_t st[25];
    std::memset(st, 0, sizeof(st));

    // Keccak-256: r = 1088 bits = 136 bytes
    const int rsiz = 136;

    size_t i;
    for (i = 0; i < len; i++) {
        // XOR byte into state
        // Little endian byte index in word
        int j = (i % rsiz);
        st[j / 8] ^= ((uint64_t)data[i]) << (8 * (j % 8));

        if ((i % rsiz) == rsiz - 1) {
            sha3_keccakf(st);
            // Clear state for next block? No, state persists.
        }
    }

    // Padding
    // Keccak: pad10*1.
    // Append 0x01.
    int j = (i % rsiz);
    st[j / 8] ^= ((uint64_t)0x01) << (8 * (j % 8));

    // Append 0x80 at the end of the block
    int k = rsiz - 1;
    st[k / 8] ^= ((uint64_t)0x80) << (8 * (k % 8));

    sha3_keccakf(st);

    // Squeeze
    std::vector<uint8_t> out(32);
    for (i = 0; i < 32; i++) {
        int j = i; // output byte index
        // Little endian extraction
        uint64_t word = st[j / 8];
        out[i] = (word >> (8 * (j % 8))) & 0xFF;
    }

    return out;
}

std::vector<uint8_t> Keccak256::hash(const std::vector<uint8_t>& input) {
    return hash(input.data(), input.size());
}

std::string Keccak256::hash(const std::string& input) {
    std::vector<uint8_t> res = hash(reinterpret_cast<const uint8_t*>(input.data()), input.size());
    std::string out;
    out.resize(res.size());
    std::memcpy(&out[0], res.data(), res.size());
    return out;
}

} // namespace nado
