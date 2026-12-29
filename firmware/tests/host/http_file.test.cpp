#include "sc_platform/http_file.hpp"
#include "sc_platform/http_encoding.hpp"
#include <cassert>
#include <iostream>
using namespace smoothie_control::platform::http_file;
static Range R(const char* h, uint64_t size) { return parse_range(h, size); }
int main() {
    using namespace smoothie_control::platform::http_encoding;
    assert(choose("") == Coding::identity);
    assert(choose("identity") == Coding::identity);
    assert(choose("gzip, deflate, br") == Coding::deflate);
    assert(choose("gzip, DEFLATE ; Q=1.000") == Coding::deflate);
    assert(choose("x-deflate") == Coding::identity);
    assert(choose("deflate;q=0, *;q=1") == Coding::identity);
    assert(choose("deflate;q=0.25, identity;q=0.5") == Coding::identity);
    assert(choose("deflate;q=0.001, identity;q=0") == Coding::deflate);
    assert(choose("deflate;q=1.001") == Coding::identity);
    assert(choose("deflate;q=0.0001") == Coding::identity);
    assert(choose("gzip, *;q=0") == Coding::unacceptable);
    assert(choose("*;q=0, identity") == Coding::identity);
    assert(choose("identity;q=0, br") == Coding::unacceptable);
    assert(choose("*") == Coding::deflate);
    std::string o;
    assert(percent_decode("/a/b.png", o) && o == "/a/b.png");
    assert(percent_decode("/a%2Fb%2b%41", o) && o == "/a/b+A");
    assert(percent_decode("a+b", o) && o == "a+b");
    assert(!percent_decode("/a%", o) && !percent_decode("/a%4", o) && !percent_decode("/a%zz", o));
    assert(!percent_decode("/a%00b", o));
    assert(percent_decode("%2e%2e", o) && o == "..");
    // traversal and sanitising (checked after decoding)
    assert(valid_path("/interfaces/cnc/home.yaml"));
    for (const char* bad : {"", "a", "/../x", "/a/../b", "/a/./b", "/a//b", "/a b", "/a\\b", "/a?b", "/a%b"}) assert(!valid_path(bad));
    assert(percent_decode("/a%2F..%2Fb", o) && !valid_path(o));
    assert(!valid_path("/" + std::string(130, 'a')));
    // ranges on a 100-byte file
    auto r = R("bytes=0-0", 100); assert(r.kind == RangeKind::partial && r.first == 0 && r.last == 0);
    r = R("bytes=5-", 100); assert(r.kind == RangeKind::partial && r.first == 5 && r.last == 99);
    r = R("bytes=-5", 100); assert(r.kind == RangeKind::partial && r.first == 95 && r.last == 99);
    r = R("bytes=-500", 100); assert(r.kind == RangeKind::partial && r.first == 0 && r.last == 99);
    r = R("bytes=10-5000", 100); assert(r.kind == RangeKind::partial && r.first == 10 && r.last == 99);
    assert(R("bytes=999-", 100).kind == RangeKind::unsatisfiable);
    assert(R("bytes=100-", 100).kind == RangeKind::unsatisfiable);
    assert(R("bytes=-0", 100).kind == RangeKind::unsatisfiable);
    assert(R("bytes=0-0", 0).kind == RangeKind::unsatisfiable);
    for (const char* ign : {"", "items=0-1", "bytes=", "bytes=a-b", "bytes=5-3", "bytes=1-2-3", "bytes=0-1,5-6", "bytes=-", "bytes=5"}) assert(R(ign, 100).kind == RangeKind::none);
    // mime
    assert(content_type("/a/x.PNG") == "image/png");
    assert(content_type("/a/x.yaml") == "text/yaml; charset=utf-8");
    assert(content_type("/a/x.mp4") == "video/mp4");
    assert(content_type("/a/x.json") == "application/json; charset=utf-8");
    assert(content_type("/a/x.woff2") == "font/woff2");
    assert(content_type("/a/x.bin") == "application/octet-stream");
    assert(content_type("/a.b/noext") == "application/octet-stream");
    std::cout << "http_file ok\n";
}
