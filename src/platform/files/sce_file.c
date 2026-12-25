/*
 * PS2 file API (libkernl filestub) over the virtual file tree in vfs.c. Names and open
 * flags follow the SDK. The tree is read-only, so writes fail; memory-card saves go
 * through the h_memcard wrappers, not here.
 */
#include "ps2e/game_addrs.h"
#include <stdint.h>
#include <string.h>

#include "vfs.h"
#include "p4pc/profile_trace.h"

#define SCE_WRONLY 0x0002
#define SCE_CREAT 0x0200
#define SCE_NAME_BYTES 256

int sceOpen(const char *name, int flags)
{
    /* RDWR includes WRONLY's bit; including RDWR itself would also reject RDONLY (1). */
    int writable = (flags & (SCE_WRONLY | SCE_CREAT)) != 0;
    return vfs_open(name, writable);
}

int sceClose(int fd)
{
    return vfs_close(fd);
}

int sceRead(int fd, void *buf, int n)
{
    uint64_t start = p4pc_prof_span_begin();
    int result = vfs_read(fd, buf, n);
    if (start) {
        uint64_t end = p4pc_prof_span_stop(start);
        P4VfsOrigin origin;
        if (!vfs_origin(fd, &origin))
            p4pc_prof_span_record(start, end, "sce.read.sync", n, result, fd, origin.key);
    }
    return result;
}

int sceWrite(int fd, const void *buf, int n)
{
    (void)fd;
    (void)buf;
    (void)n;
    return -1;
}

int sceLseek(int fd, int offset, int whence)
{
    return (int)vfs_seek(fd, offset, whence);
}

/* Nothing is buffered in the host layer, so there is nothing to flush. */
int sceSync(const char *name, int mode)
{
    (void)name;
    (void)mode;
    return 0;
}

/* Directory and stat natives. The layouts are the SDK's: sceIoStat is 64 bytes with the
 * mode word first and the low size word at +8 (hisize at +0x24); sceIoDirent is that stat,
 * then a 256-byte NUL-terminated name at +0x40, then an unused word and a private pointer
 * (0x148 bytes). Mode type bits are the SDK's FIO_S_IFDIR 0x1000 and FIO_S_IFREG 0x2000.
 * The stat timestamps are left zero: the host layer has no SDK dates. */
#define SCE_IFDIR 0x1000u
#define SCE_IFREG 0x2000u
#define SCE_STAT_BYTES 0x40
#define SCE_DIRENT_BYTES 0x148

static void put_u32(unsigned char *at, unsigned int v)
{
    at[0] = (unsigned char)v;
    at[1] = (unsigned char)(v >> 8);
    at[2] = (unsigned char)(v >> 16);
    at[3] = (unsigned char)(v >> 24);
}

static void fill_stat(unsigned char *out, int is_dir, long long size)
{
    memset(out, 0, SCE_STAT_BYTES);
    put_u32(out, is_dir ? SCE_IFDIR : SCE_IFREG);
    put_u32(out + 8, (unsigned int)size);
    put_u32(out + 0x24, (unsigned int)((unsigned long long)size >> 32));
}

int sceDopen(const char *dirname)
{
    return vfs_dir_open(dirname);
}

int sceDread(int fd, void *dirent)
{
    unsigned char *out = dirent;
    char name[SCE_NAME_BYTES];
    int is_dir;
    long long size;
    int r = vfs_dir_next(fd, name, sizeof name, &is_dir, &size);

    if (r != 1) {
        return r;
    }
    memset(out, 0, SCE_DIRENT_BYTES);
    fill_stat(out, is_dir, size);
    memcpy(out + SCE_STAT_BYTES, name, strlen(name) + 1);
    return 1;
}

int sceDclose(int fd)
{
    return vfs_dir_close(fd);
}

int sceGetstat(const char *name, void *stat)
{
    int is_dir;
    long long size;

    if (vfs_stat(name, &is_dir, &size) != 0) {
        return -1;
    }
    fill_stat(stat, is_dir, size);
    return 0;
}

/* The decomp calls the libkernl file entry points by their retail addresses, under m2c names;
 * each one forwards to the host implementation above. Retail serialises them with a semaphore
 * (EN_sceFsInitSemaphore creates it lazily, func_00508048/func_00508078 take and release it); the host
 * calls are synchronous on one thread, so EN_sceFsInitSemaphore has nothing to create.
 *   0x00426cf0 sceOpen(path, flags[, mode])    0x00426f80 sceClose(fd)
 *   0x004270f8 sceLseek(fd, offset, whence)    0x00427338 sceRead(fd, buf, n)
 *   0x004275a8 sceWrite(fd, buf, n)            EN_sceSync sceSync(name, mode)
 *   EN_sceDopen sceDopen  EN_sceDclose sceDclose  EN_sceDread sceDread  EN_sceGetstat sceGetstat */
void EN_sceFsInitSemaphore(void)
{
}

int EN_sceOpen(const char *name, int flags, int mode)
{
    (void)mode;
    return sceOpen(name, flags);
}

int EN_sceClose(int fd)
{
    return sceClose(fd);
}

int EN_sceLseek(int fd, int offset, int whence)
{
    return sceLseek(fd, offset, whence);
}

int EN_sceRead(int fd, void *buf, int n)
{
    return sceRead(fd, buf, n);
}

int EN_sceWrite(int fd, const void *buf, int n)
{
    return sceWrite(fd, buf, n);
}

int EN_sceSync(const char *name, int mode)
{
    return sceSync(name, mode);
}

int EN_sceDopen(const char *dirname)
{
    return sceDopen(dirname);
}

int EN_sceDclose(int fd)
{
    return sceDclose(fd);
}

int EN_sceDread(int fd, void *dirent)
{
    return sceDread(fd, dirent);
}

int EN_sceGetstat(const char *name, void *stat)
{
    return sceGetstat(name, stat);
}

/* EN_sceFsPathCommand is the shared path-command call behind sceRemove (6), sceRmdir (8), sceDelDrv
 * (0x10) and sceChdir (0x12). The tree is read-only, so every command that would change it
 * fails with -1; sceChdir succeeds when the path names a directory (the host layer keeps no
 * working directory, so relative paths are not resolved against it). */
int EN_sceFsPathCommand(const char *name, int command)
{
    int is_dir;
    long long size;

    if (command == 0x12 && vfs_stat(name, &is_dir, &size) == 0 && is_dir) {
        return 0;
    }
    return -1;
}

/* EN_sceFsStatus is the fio status call (retail sceIoctl-style: fd, command, out). Retail
 * answers commands 1, 2 and 3 locally from its handle table and the last IOP reply; the host
 * layer completes every operation before it returns, so nothing is ever pending: command 1
 * stores 0 (no operation outstanding in any of the 32 handle slots), command 2 stores a 0
 * word and command 3 a 0 doubleword, and each returns 0. Other commands go to the IOP on
 * retail and are not available: -1. */
int EN_sceFsStatus(int fd, int command, void *out)
{
    (void)fd;
    if (out == 0) {
        return -1;
    }
    switch (command) {
    case 1:
    case 2:
        memset(out, 0, 4);
        return 0;
    case 3:
        memset(out, 0, 8);
        return 0;
    default:
        return -1;
    }
}

/* sceLseek64 (libkernl filestub.o, retail 0x00429358): preserve the full EE offset and
 * v0 result when CRI selects its 64-bit file mode. The VFS already keeps 64-bit positions. */
int64_t EN_sceLseek64(int fd, int64_t offset, int whence)
{
    return vfs_seek(fd, offset, whence);
}
