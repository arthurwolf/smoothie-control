#include "sc_platform/import_fingerprint.hpp"
#include <cassert>
#include <openssl/evp.h>

namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes, size_t size) {
    unsigned char digest[32]; unsigned length=0;
    if (EVP_Digest(bytes,size,digest,&length,EVP_sha256(),nullptr)!=1 || length!=32) return {};
    const char* hex="0123456789abcdef"; std::string result;
    for (const auto value:digest) { result+=hex[value>>4]; result+=hex[value&15]; }
    return result;
}
}
using namespace smoothie_control::platform;
int main() {
    const auto a=import_mutation_fingerprint("chunk", {"ab", "c"});
    assert(a.size()==64);
    assert(a==import_mutation_fingerprint("chunk", {"ab", "c"}));
    assert(a!=import_mutation_fingerprint("chunk", {"a", "bc"}));
    assert(a!=import_mutation_fingerprint("path", {"ab", "c"}));
    assert(a!=import_mutation_fingerprint("chunk", {"ab", std::string("c\0",2)}));
    assert(import_mutation_fingerprint("", {"a"}).empty());
    assert(import_mutation_fingerprint("chunk", {std::string(2049,'a')}).empty());
    assert(import_mutation_fingerprint("chunk", std::vector<std::string>(9,"x")).empty());
}
