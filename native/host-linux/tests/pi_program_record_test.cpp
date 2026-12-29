#include "../src/pi_program_record.hpp"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <sys/wait.h>

#ifdef SC_TEST_PROGRAM_SYNC
static bool fail_directory_sync;
extern "C" int __real_fsync(int);
extern "C" int __wrap_fsync(int fd) {
    struct stat info{};
    if (fail_directory_sync && !::fstat(fd, &info) && S_ISDIR(info.st_mode)) {
        fail_directory_sync = false;
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}
#endif

int main() {
    using smoothie_control::linux_host::PiProgramRecord;
    char path[] = "host-output/requests-XXXXXX";
    assert(::mkdtemp(path));
    const auto file = std::filesystem::path(path) / "program-request";
    const std::string digest(64, 'a');
    assert(PiProgramRecord(path).read().empty());
    assert(!PiProgramRecord(path).begin(true, "bad"));
    const auto child = ::fork();
    assert(child >= 0);
    if (!child) {
        PiProgramRecord pending(path);
        ::_exit(pending.begin(false, digest) ? 0 : 1);
    }
    int status = 0;
    assert(::waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
    const auto upload = PiProgramRecord(path).read();
    assert(upload.find("upload " + digest) == 0);
    assert(!PiProgramRecord(path).begin(false, digest));
    assert(PiProgramRecord(path).inspect_or_refresh(upload).empty());
    assert(PiProgramRecord(path).inspect_or_refresh(upload) == "invalid");
    assert(PiProgramRecord(path).read().empty());
    {
        PiProgramRecord next(path);
        assert(next.begin(false, digest));
        assert(next.read() != upload);
        assert(!PiProgramRecord(path).inspected(next.read()));
        assert(PiProgramRecord(path).inspect_or_refresh(next.read()) == next.read());
    }
    assert(!PiProgramRecord(path).inspected(upload));
    const auto second = PiProgramRecord(path).read();
    assert(PiProgramRecord(path).inspect_or_refresh(upload) == second);
    assert(PiProgramRecord(path).inspected(second));
#ifdef SC_TEST_PROGRAM_SYNC
    for (bool selecting : {false, true}) {
        assert(PiProgramRecord(path).begin(selecting, digest));
        const auto reviewed = PiProgramRecord(path).read();
        assert(!reviewed.empty() && reviewed != "invalid");
        fail_directory_sync = true;
        assert(PiProgramRecord(path).inspect_or_refresh(reviewed) == "invalid");
        assert(!fail_directory_sync);
        std::ifstream input(file);
        const std::string visible(std::istreambuf_iterator<char>{input}, {});
        assert(visible == "checked " + reviewed);
    }
#endif
    {
        PiProgramRecord selected(path);
        assert(selected.begin(true, digest));
        assert(selected.read().find("select ") == 0);
        assert(selected.pending_current());
        const auto original = std::string(path) + "-original";
        std::filesystem::rename(path, original);
        std::filesystem::create_directory(path);
        assert(std::filesystem::copy_file(std::filesystem::path(original) / "program-request", file));
        assert(!selected.pending_current());
        assert(!selected.finish());
        assert(selected.read() == "invalid");
        assert(PiProgramRecord(path).read().find("select ") == 0);
        std::filesystem::remove(file);
        std::filesystem::remove(path);
        std::filesystem::rename(original, path);
        assert(selected.finish());
        assert(!selected.pending_current());
        assert(!selected.finish());
    }
    assert(PiProgramRecord(path).read().empty());
    for (bool selecting : {false, true}) {
        PiProgramRecord pending(path);
        assert(pending.begin(selecting, digest));
        // An empty recovery view does not confirm the worker's own request.
        std::ofstream(file) << "clear\n";
        assert(pending.read().empty());
        assert(!pending.pending_current());
        assert(!pending.finish());
    }
    std::ofstream(file) << "select broken";
    assert(PiProgramRecord(path).read() == "invalid");
    assert(!PiProgramRecord(path).inspected("invalid"));
    assert(!PiProgramRecord(path).begin(true, digest));
    assert(std::filesystem::remove(file));
    assert(PiProgramRecord(path).inspect_or_refresh(second) == "invalid");
    std::filesystem::create_symlink("missing", file);
    assert(!PiProgramRecord(path).begin(true, digest));
    assert(std::filesystem::is_symlink(file));
    assert(std::filesystem::remove(file));
    assert(std::filesystem::remove(path));
}
