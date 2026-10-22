#include "../src/payload_transport.hpp"
#include "../src/payload_api.hpp"
#include <android/dlext.h>
#include <dlfcn.h>
#include <sys/wait.h>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace vivo_miuix_transport;
static void require(bool ok, const char *message) {
    if (!ok) { std::fprintf(stderr, "FAIL %s errno=%d linker=%s\n", message, errno, dlerror()); std::exit(1); }
}
static const VivoMiuixPayloadApi *load(int fd) {
    android_dlextinfo extension{}; extension.flags = ANDROID_DLEXT_USE_LIBRARY_FD; extension.library_fd = fd;
    void *library = android_dlopen_ext("libvivo_miuix_payload.so", RTLD_NOW | RTLD_LOCAL, &extension);
    require(library, "dlopen sealed image");
    auto entry = reinterpret_cast<VivoMiuixPayloadEntry>(dlsym(library, kVivoMiuixPayloadEntry));
    require(entry, "payload ABI export");
    auto *api = entry(); require(api && api->abi == 1 && api->size == sizeof(*api) && api->schedule, "API header");
    return api;
}
static int via_socket(const char *path) {
    int sockets[2]; require(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) == 0, "socketpair");
    int image = snapshot(path); require(image >= 0, "trusted snapshot");
    require(send_image(sockets[0], image), "send sealed image"); close(image);
    int received = receive_image(sockets[1]); close(sockets[0]); close(sockets[1]);
    require(received >= 0, "receive sealed image");
    errno = 0; require(pwrite(received, "X", 1, 0) == -1 && errno == EPERM, "seals reject writes");
    return received;
}
int main(int argc, char **argv) {
    if (argc == 4 && (std::string(argv[1]) == "--version" || std::string(argv[1]) == "--shell-version")) {
        int fd = via_socket(argv[2]);
        // The manager receives the FD before dropping its root UID.
        require(setuid(2000) == 0, "drop to Shell UID");
        if (std::string(argv[1]) == "--shell-version") {
            int attr = open("/proc/self/attr/current", O_WRONLY | O_CLOEXEC);
            constexpr char domain[] = "u:r:shell:s0";
            require(attr >= 0 && write(attr, domain, sizeof(domain)) == sizeof(domain), "enter Shell SELinux domain");
            close(attr);
        }
        auto *api = load(fd); close(fd);
        require(std::string(api->version) == argv[3], "fresh process uses selected version");
        std::printf("PASS UID=2000 sealed-FD dlopen version=%s\n", api->version); return 0;
    }
    if (argc != 3) return 2;
    int fd = via_socket(argv[1]); auto *old = load(fd); close(fd);
    require(std::string(old->version) == "fixture-A", "first version A");
    require(rename(argv[2], argv[1]) == 0, "atomic replacement");
    require(std::string(old->version) == "fixture-A", "resident process keeps original mapping");
    pid_t child = fork(); require(child >= 0, "fork fresh verifier");
    if (child == 0) { execl(argv[0], argv[0], "--version", argv[1], "fixture-B", nullptr); _exit(2); }
    int status; require(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0, "fresh process version B");
    // Refuse mutable, symbolic-link and missing payloads.
    require(chmod(argv[1], 0666) == 0, "fixture chmod");
    require(snapshot(argv[1]) == -1, "world-writable library rejected");
    require(chmod(argv[1], 0600) == 0, "restore fixture mode");
    std::string link = std::string(argv[1]) + ".link";
    require(symlink(argv[1], link.c_str()) == 0, "fixture symlink");
    require(snapshot(link.c_str()) == -1, "symlink library rejected"); unlink(link.c_str());
    require(snapshot("/nonexistent/vivo-miuix-test.so") == -1, "missing library rejected");
    int sockets[2]; require(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) == 0, "failure sockets");
    require(send_image(sockets[0], -1), "send refusal"); require(receive_image(sockets[1]) == -1, "receive refusal");
    close(sockets[0]); close(sockets[1]);
    int unsealed = static_cast<int>(syscall(SYS_memfd_create, "unsealed-fixture", 3)); require(unsealed >= 0, "unsealed fixture");
    require(ftruncate(unsealed, 512) == 0, "unsealed size");
    require(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) == 0, "unsealed sockets");
    require(send_image(sockets[0], unsealed), "send unsealed"); require(receive_image(sockets[1]) == -1, "unsealed image rejected");
    close(unsealed); close(sockets[0]); close(sockets[1]);
    std::puts("PASS atomic A/B update, immutable loaded image, missing/mutable/symlink/unsealed/refused image rejection");
}
