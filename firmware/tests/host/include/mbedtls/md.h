#pragma once
#include <openssl/hmac.h>
#include <cstddef>
// Host adapter uses OpenSSL's real HMAC; the target uses ESP-IDF mbedTLS.
using mbedtls_md_info_t = EVP_MD;
constexpr int MBEDTLS_MD_SHA256 = 1;
inline const mbedtls_md_info_t *mbedtls_md_info_from_type(int type) { return type == MBEDTLS_MD_SHA256 ? EVP_sha256() : nullptr; }
inline int mbedtls_md_hmac(const mbedtls_md_info_t *info, const unsigned char *key, std::size_t key_size,
                           const unsigned char *input, std::size_t size, unsigned char *output) {
    unsigned int count = 0;
    return HMAC(info, key, static_cast<int>(key_size), input, size, output, &count) && count == 32 ? 0 : -1;
}
