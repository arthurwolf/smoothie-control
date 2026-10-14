#pragma once
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <cstddef>
#include <cstdint>
inline constexpr int MBEDTLS_MD_SHA256=1;
struct mbedtls_pk_context {EVP_PKEY* value;};
inline void mbedtls_pk_init(mbedtls_pk_context* key){key->value=nullptr;}
inline void mbedtls_pk_free(mbedtls_pk_context* key){EVP_PKEY_free(key->value);key->value=nullptr;}
inline int mbedtls_pk_parse_public_key(mbedtls_pk_context* key,const uint8_t* pem,size_t size){BIO* bio=BIO_new_mem_buf(pem,static_cast<int>(size));if(!bio)return -1;key->value=PEM_read_bio_PUBKEY(bio,nullptr,nullptr,nullptr);BIO_free(bio);return key->value?0:-1;}
inline int mbedtls_pk_verify(mbedtls_pk_context* key,int algorithm,const uint8_t* digest,size_t count,const uint8_t* signature,size_t size){
    if(!key->value||algorithm!=MBEDTLS_MD_SHA256||count!=32)return -1;
    EVP_PKEY_CTX* context=EVP_PKEY_CTX_new(key->value,nullptr);if(!context)return -1;
    bool ok=EVP_PKEY_verify_init(context)>0&&EVP_PKEY_CTX_set_signature_md(context,EVP_sha256())>0;
    if(ok&&EVP_PKEY_base_id(key->value)==EVP_PKEY_RSA)ok=EVP_PKEY_CTX_set_rsa_padding(context,RSA_PKCS1_PADDING)>0;
    if(ok)ok=EVP_PKEY_verify(context,signature,size,digest,count)==1;
    EVP_PKEY_CTX_free(context);return ok?0:-1;
}
