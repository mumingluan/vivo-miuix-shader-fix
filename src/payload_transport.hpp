#pragma once

#include <elf.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstring>

namespace vivo_miuix_transport {

inline constexpr char kRuntimeLibrary[] = "/data/adb/vivo-miuix-shader-fix/payload.so";
inline constexpr uint64_t kMaximumLibrarySize = 16 * 1024 * 1024;

inline bool valid_elf(const Elf64_Ehdr &header, uint64_t size) {
    return size >= sizeof(header) && size <= kMaximumLibrarySize &&
        !std::memcmp(header.e_ident, ELFMAG, SELFMAG) &&
        header.e_ident[EI_CLASS] == ELFCLASS64 &&
        header.e_ident[EI_DATA] == ELFDATA2LSB &&
        header.e_ident[EI_VERSION] == EV_CURRENT &&
        header.e_version == EV_CURRENT &&
        header.e_type == ET_DYN &&
        header.e_machine == EM_AARCH64 &&
        header.e_ehsize == sizeof(header) &&
        header.e_phentsize == sizeof(Elf64_Phdr) &&
        header.e_phnum != 0 &&
        header.e_phoff <= size &&
        header.e_phnum <= (size - header.e_phoff) / sizeof(Elf64_Phdr);
}

inline int open_verified(const char *path) {
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return -1;

    struct stat st{};
    Elf64_Ehdr header{};
    bool trusted = fstat(fd, &st) == 0 &&
        S_ISREG(st.st_mode) &&
        st.st_uid == 0 &&
        !(st.st_mode & (S_IWGRP | S_IWOTH)) &&
        st.st_size > 0 &&
        pread(fd, &header, sizeof(header), 0) == sizeof(header) &&
        valid_elf(header, static_cast<uint64_t>(st.st_size));
    if (!trusted) {
        close(fd);
        return -1;
    }
    return fd;
}

inline int open_module_payload(int module_dir) {
    int fd = openat(module_dir, "lib/arm64-v8a/payload.so",
        O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return -1;

    struct stat st{};
    Elf64_Ehdr header{};
    bool trusted = fstat(fd, &st) == 0 &&
        S_ISREG(st.st_mode) &&
        st.st_uid == 0 &&
        !(st.st_mode & (S_IWGRP | S_IWOTH)) &&
        st.st_size > 0 &&
        pread(fd, &header, sizeof(header), 0) == sizeof(header) &&
        valid_elf(header, static_cast<uint64_t>(st.st_size));
    if (!trusted) {
        close(fd);
        return -1;
    }
    return fd;
}

inline int open_payload(int module_dir) {
    int fd = open_verified(kRuntimeLibrary);
    if (fd >= 0) return fd;
    return open_module_payload(module_dir);
}

} // namespace vivo_miuix_transport