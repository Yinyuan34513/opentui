// Android Bionic lacks shm_open/shm_unlink.
// Musl provides them in libc.so but on Android only Bionic's libc.so exists.
// This shim compiles strong definitions that get statically linked into the .so.
// We avoid including musl headers that already declare shm_open to prevent conflicts.

#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>

// Raw declarations matching the POSIX signature
extern int shm_open(const char *name, int oflag, ...);
extern int shm_unlink(const char *name);

// memfd_create syscall wrapper (Linux 3.17+)
static int memfd_create_shim(const char *name, unsigned int flags) {
    return (int)syscall(SYS_memfd_create, name, flags);
}

int shm_open(const char *name, int oflag, ...) {
    // Strip leading '/' as POSIX requires
    const char *p = name;
    while (*p == '/') p++;
    int fd = memfd_create_shim(p, 1); // MFD_CLOEXEC = 1
    if (fd < 0) return -1;
    // Handle O_TRUNC: ftruncate to 0 (memfd starts at 0, so this is a no-op)
    return fd;
}

int shm_unlink(const char *name) {
    (void)name;
    return 0;
}
