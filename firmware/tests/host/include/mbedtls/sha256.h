#pragma once
#include <openssl/evp.h>
#include <cstddef>
#include <cstdint>
// Host cryptographic implementation: actual OpenSSL SHA-256, never a constant
// digest. ESP-IDF uses its own mbedTLS implementation in target builds.
struct mbedtls_sha256_context {EVP_MD_CTX* value;};
inline void mbedtls_sha256_init(mbedtls_sha256_context* c){c->value=EVP_MD_CTX_new();}
inline void mbedtls_sha256_free(mbedtls_sha256_context* c){EVP_MD_CTX_free(c->value);}
inline int mbedtls_sha256_starts(mbedtls_sha256_context* c,int is224){return is224||!c->value||EVP_DigestInit_ex(c->value,EVP_sha256(),nullptr)!=1?-1:0;}
inline int mbedtls_sha256_update(mbedtls_sha256_context* c,const uint8_t* p,size_t n){return EVP_DigestUpdate(c->value,p,n)==1?0:-1;}
inline int mbedtls_sha256_finish(mbedtls_sha256_context* c,uint8_t* out){unsigned n=0;return EVP_DigestFinal_ex(c->value,out,&n)==1&&n==32?0:-1;}
inline int mbedtls_sha256(const uint8_t* p,size_t n,uint8_t* out,int is224){unsigned written=0;return !is224&&EVP_Digest(p,n,out,&written,EVP_sha256(),nullptr)==1&&written==32?0:-1;}
