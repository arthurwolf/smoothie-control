// Test-only stand-in for aplay: record the raw PCM delivered on standard input.
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
int main() {
    const char* path = std::getenv("SC_AUDIO_TEST_CAPTURE");
    if (!path) return 1;
    int output = ::open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
    if (output < 0) return 2;
    char buffer[2048];
    for (;;) {
        const auto count = ::read(STDIN_FILENO, buffer, sizeof buffer);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) return 3;
        if (!count) break;
        for (ssize_t offset = 0; offset < count;) {
            const auto written = ::write(output, buffer + offset, count - offset);
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) return 4;
            offset += written;
        }
    }
    return ::close(output) == 0 ? 0 : 5;
}
