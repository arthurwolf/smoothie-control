// libFuzzer target for the compiled screen pack (SCPK) decoders (plan Task 3.2). Kept out of native/core/src, which three
// builds glob. screen_pack_fuzz.sh builds it with clang -fsanitize=fuzzer,address,undefined once per entry point:
//   -DSC_PACK_FUZZ_ENTRY=0 read_pack_header, 1 decode_screen_pack, 2 decode_theme_pack.
// Each input is decoded as given, then again with its body digest repaired, so mutations reach the record decoder
// instead of stopping at the digest check. A successful decode must re-encode, decode to an equal definition and
// encode to the same bytes again. With SC_PACK_FUZZ_SEED_ROOT and SC_PACK_FUZZ_SEED_OUT set, the binary instead writes
// seed packs compiled from the repository fixtures and exits.
#include "internal.hpp"
#include "varint.hpp"
#include <smoothie_control/screen_pack.hpp>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>

#ifndef SC_PACK_FUZZ_ENTRY
#error "define SC_PACK_FUZZ_ENTRY (0 header, 1 screen, 2 theme)"
#endif

using namespace smoothie_control;
namespace {
void require(bool condition, const char* what) {
 if (!condition) { std::fprintf(stderr, "SCPK fuzz invariant failed: %s\n", what); std::abort(); }
}
void require_pack_code(const ScError& error) {
 require(pack_error(error).code.rfind("pack_", 0) == 0, "decoder failure without a pack_* code");
}
Limits roomy() { Limits l; l.max_document_bytes = 16777216; return l; }

void run(const std::uint8_t* data, std::size_t size) {
 const Limits limits;
#if SC_PACK_FUZZ_ENTRY == 0
 auto header = read_pack_header(data, size, limits);
 if (!header.ok) { require_pack_code(header.error); return; }
 require(header.value.kind == PackKind::screen || header.value.kind == PackKind::theme || header.value.kind == PackKind::library, "header kind out of range");
#elif SC_PACK_FUZZ_ENTRY == 1
 auto screen = decode_screen_pack(data, size, limits);
 if (!screen.ok) { require_pack_code(screen.error); return; }
 auto header = read_pack_header(data, size, limits);
 require(header.ok, "decoded screen pack has no readable header");
 const auto again = encode_pack(header.value, *screen.value);
 require(!again.empty(), "decoded screen does not encode");
 auto back = decode_screen_pack(again.data(), again.size(), roomy());
 require(back.ok && *back.value == *screen.value, "re-encoded screen decodes differently");
 require(encode_pack(header.value, *back.value) == again, "screen encoding is not deterministic");
#elif SC_PACK_FUZZ_ENTRY == 2
 auto theme = decode_theme_pack(data, size, limits);
 if (!theme.ok) { require_pack_code(theme.error); return; }
 auto header = read_pack_header(data, size, limits);
 require(header.ok, "decoded theme pack has no readable header");
 const auto again = encode_pack(header.value, theme.value);
 require(!again.empty(), "decoded theme does not encode");
 auto back = decode_theme_pack(again.data(), again.size(), roomy());
 require(back.ok && back.value == theme.value, "re-encoded theme decodes differently");
 require(encode_pack(header.value, back.value) == again, "theme encoding is not deterministic");
#else
#error "SC_PACK_FUZZ_ENTRY must be 0, 1 or 2"
#endif
}

Bytes read_file(const std::filesystem::path& path) { std::ifstream file(path, std::ios::binary); return {std::istreambuf_iterator<char>(file), {}}; }
void write_file(const std::filesystem::path& path, const Bytes& bytes) { std::ofstream file(path, std::ios::binary); file.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size())); }

/** Seed packs: every demo screen, every 25th interface-set screen, every theme, for a round and a rectangular target. */
int write_seeds(const std::filesystem::path& root, const std::filesystem::path& out) {
 std::filesystem::create_directories(out);
 std::vector<std::filesystem::path> screens, themes;
 for (const char* folder : {"demos/3d-printer", "examples/interface-sets"})
  for (const auto& entry : std::filesystem::recursive_directory_iterator(root / folder)) {
   const auto name = entry.path().filename().string();
   if (!entry.is_regular_file() || entry.path().extension() != ".yaml" || name == "package.yaml" || name == "interface.yaml" || name == "config.yaml") continue;
   (name == "theme.yaml" ? themes : screens).push_back(entry.path());
  }
 for (const auto& entry : std::filesystem::directory_iterator(root / "themes")) if (entry.path().extension() == ".yaml") themes.push_back(entry.path());
 std::sort(screens.begin(), screens.end()); std::sort(themes.begin(), themes.end());
 Viewport round; round.width = round.height = 360; round.shape = Viewport::Shape::round;
 Viewport rect; rect.width = 800; rect.height = 480;
 std::size_t written = 0, index = 0;
 for (const auto& file : screens) {
  const bool demo = file.string().find("demos/") != std::string::npos;
  if (!demo && index++ % 25 != 0) continue;
  const auto path = std::filesystem::relative(file, root).generic_string(); const auto source = read_file(file);
  for (const Viewport* viewport : {&round, &rect}) {
   auto decoded = detail::decode_screen_bytes(source, Limits{}, path, &generated_component_registry(), viewport);
   if (!decoded.ok) continue;
   PackHeader header; header.target = target_key(*viewport); header.source_path = path; header.source.size = source.size();
   header.dependencies = {{"theme.yaml", {}}}; header.links = {"home.yaml"};
   const auto pack = encode_pack(header, decoded.value);
   if (!pack.empty()) write_file(out / ("screen-" + std::to_string(written++) + ".scpk"), pack);
  }
 }
 for (const auto& file : themes) {
  const auto path = std::filesystem::relative(file, root).generic_string();
  auto decoded = decode_theme(read_file(file), Limits{}, path);
  if (!decoded.ok) continue;
  PackHeader header; header.kind = PackKind::theme; header.source_path = path; header.target = "rect-800x480";
  const auto pack = encode_pack(header, decoded.value);
  if (!pack.empty()) write_file(out / ("theme-" + std::to_string(written++) + ".scpk"), pack);
 }
 std::printf("SCPK fuzz seeds written: %zu\n", written);
 return written ? 0 : 1;
}
}

extern "C" int LLVMFuzzerInitialize(int*, char***) {
 const char* root = std::getenv("SC_PACK_FUZZ_SEED_ROOT");
 const char* out = std::getenv("SC_PACK_FUZZ_SEED_OUT");
 if (root && out) std::exit(write_seeds(root, out));
 return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
 run(data, size);
 // Repair the body digest (bytes header_bytes-32 .. header_bytes) so corrupt string tables and bodies reach the decoder.
 if (size >= 64 && size <= 16777216) {
  Bytes copy(data, data + size);
  const std::size_t header_bytes = std::size_t(copy[6] | copy[7] << 8), table = detail::read_u32_le(copy.data() + 56);
  if (header_bytes >= 96 && header_bytes <= table && table <= size) {
   const auto hex = detail::sha256(copy.data() + table, size - table);
   for (std::size_t k = 0; k < 32; k++) copy[header_bytes - 32 + k] = std::uint8_t(std::stoul(hex.substr(2 * k, 2), nullptr, 16));
   run(copy.data(), copy.size());
  }
 }
 return 0;
}
