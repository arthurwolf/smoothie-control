#include "../src/reviewed_program_file.hpp"

#include <cstdlib>
#include <fcntl.h>
#include <iostream>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;

int main() {
    char name[] = "reviewed-program-XXXXXX";
    const int file = mkstemp(name);
    if (file < 0 || unlink(name) != 0) return EXIT_FAILURE;
    const Bytes original(160 * 1024, 0x5a);
    if (write(file, original.data(), original.size()) != static_cast<ssize_t>(original.size())) return EXIT_FAILURE;

    const auto full = read_reviewed_program_file(file, original.size(), [] { return true; });
    if (!full || *full != original) return EXIT_FAILURE;
    if (read_reviewed_program_file(file, original.size(), [] { return false; })) return EXIT_FAILURE;
    int checks = 0;
    if (read_reviewed_program_file(file, original.size(), [&] { return ++checks < 4; }) || checks != 4)
        return EXIT_FAILURE;
    if (read_reviewed_program_file(file, original.size() - 1, [] { return true; })) return EXIT_FAILURE;
    struct stat reviewed {};
    if (fstat(file, &reviewed) || !matches_program_revision(file, reviewed)) return EXIT_FAILURE;
    const int replacement = open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (replacement < 0 || unlink(name) || ftruncate(replacement, reviewed.st_size)) return EXIT_FAILURE;
    if (matches_program_revision(replacement, reviewed) || close(replacement)) return EXIT_FAILURE;
    if (!matches_program_revision(file, reviewed) || matches_program_revision(-1, reviewed)) return EXIT_FAILURE;
    if (ftruncate(file, 0) || matches_program_revision(file, reviewed)) return EXIT_FAILURE;
    if (close(file) != 0) return EXIT_FAILURE;
    std::cout << "Reviewed program reads: full, canceled before and during read, size mismatch and replacement passed\n";
}
