#pragma once

// Implementasi Windows: HMAC-SHA1 dari BCrypt bawaan Windows. Jangan di-include langsung.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>

#include <cstdint>
#include <ctime>
#include <stdexcept>
#include <string>
#include <vector>

namespace wintotp {

// Base32 RFC 4648: huruf besar/kecil, spasi, '-' dan '=' diabaikan.
inline std::vector<unsigned char> base32_decode(const std::string& s) {
    std::vector<unsigned char> out;
    std::uint32_t buf = 0;
    int bits = 0;
    for (char ch : s) {
        int v;
        if (ch >= 'A' && ch <= 'Z') v = ch - 'A';
        else if (ch >= 'a' && ch <= 'z') v = ch - 'a';
        else if (ch >= '2' && ch <= '7') v = ch - '2' + 26;
        else if (ch == ' ' || ch == '-' || ch == '=' || ch == '\n' || ch == '\r') continue;
        else throw std::runtime_error("Secret TOTP bukan base32 yang valid");
        buf = (buf << 5) | static_cast<std::uint32_t>(v);
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<unsigned char>((buf >> bits) & 0xFF));
        }
    }
    if (out.empty()) throw std::runtime_error("Secret TOTP kosong");
    return out;
}

inline bool bc_ok(NTSTATUS st) { return st >= 0; }

inline void hmac_sha1(const std::vector<unsigned char>& key,
                      const unsigned char* msg, ULONG msg_len,
                      unsigned char out[20]) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = bc_ok(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, nullptr,
                                                BCRYPT_ALG_HANDLE_HMAC_FLAG));
    if (ok) {
        ok = bc_ok(BCryptCreateHash(alg, &hash, nullptr, 0,
                                    const_cast<PUCHAR>(key.data()),
                                    static_cast<ULONG>(key.size()), 0));
    }
    if (ok) ok = bc_ok(BCryptHashData(hash, const_cast<PUCHAR>(msg), msg_len, 0));
    if (ok) ok = bc_ok(BCryptFinishHash(hash, out, 20, 0));
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok) throw std::runtime_error("HMAC-SHA1 (BCrypt) gagal");
}

}  // namespace wintotp

inline std::string totp_code(const std::string& secret, std::time_t t) {
    const std::vector<unsigned char> key = wintotp::base32_decode(secret);

    // Counter = detik / 30, 8 byte big-endian.
    std::uint64_t counter = static_cast<std::uint64_t>(t) / 30;
    unsigned char msg[8];
    for (int i = 7; i >= 0; --i) {
        msg[i] = static_cast<unsigned char>(counter & 0xFF);
        counter >>= 8;
    }

    unsigned char h[20];
    wintotp::hmac_sha1(key, msg, sizeof msg, h);

    // Dynamic truncation (RFC 4226).
    const int off = h[19] & 0x0F;
    const std::uint32_t bin = (static_cast<std::uint32_t>(h[off] & 0x7F) << 24) |
                              (static_cast<std::uint32_t>(h[off + 1]) << 16) |
                              (static_cast<std::uint32_t>(h[off + 2]) << 8) |
                               static_cast<std::uint32_t>(h[off + 3]);
    char buf[8];
    std::snprintf(buf, sizeof buf, "%06u", bin % 1000000u);
    return buf;
}