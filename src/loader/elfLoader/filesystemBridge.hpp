#pragma once

#include <cstdio>
#include <stdint.h>
#include <string>
#include <vector>
#include <windows.h>

#ifndef _DIRENT_H
#define _DIRENT_H

#include <windows.h>

struct linux_dirent
{
    long d_ino;
    long d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[260];
};

struct DIR_Impl
{
    HANDLE hFind;
    WIN32_FIND_DATAA findData;
    struct linux_dirent ent;
    bool first_read;
    bool finished;
    std::string path;
    std::string searchPath; // the FindFirstFile pattern, for rewinddir
    // A folder in both the write folder and the game's (redirections/writeDir.c): the game folder's side listed next,
    // without the names already given
    std::string otherSearchPath;
    bool onOther = false;
    std::vector<std::string> seen;
};

// glibc's struct dirent64 on i386
#pragma pack(push, 4)
struct linux_dirent64
{
    unsigned long long d_ino;
    long long d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[256];
};

// glibc's glob64_t on i386
struct linux_glob64
{
    unsigned int gl_pathc;
    char **gl_pathv;
    unsigned int gl_offs;
    int gl_flags;
    void *gl_closedir;
    void *gl_readdir;
    void *gl_opendir;
    void *gl_lstat;
    void *gl_stat;
};
#pragma pack(pop)

#endif

struct linux_stat
{
    unsigned long st_dev;
    unsigned long st_ino;
    unsigned short st_mode;
    unsigned short st_nlink;
    unsigned short st_uid;
    unsigned short st_gid;
    unsigned long st_rdev;
    unsigned long st_size;
    unsigned long st_blksize;
    unsigned long st_blocks;
    unsigned long st_atime;
    unsigned long st_atime_nsec;
    unsigned long st_mtime;
    unsigned long st_mtime_nsec;
    unsigned long st_ctime;
    unsigned long st_ctime_nsec;
    unsigned long __unused4;
    unsigned long __unused5;
};

struct linux_stat64
{
    unsigned long long st_dev;
    unsigned char __pad0[4];
    unsigned long __st_ino;
    unsigned int st_mode;
    unsigned int st_nlink;
    unsigned long st_uid;
    unsigned long st_gid;
    unsigned long long st_rdev;
    unsigned char __pad3[4];
    long long st_size;
    unsigned long st_blksize;
    unsigned long long st_blocks;
    unsigned long st_atime;
    unsigned long st_atime_nsec;
    unsigned long st_mtime;
    unsigned long st_mtime_nsec;
    unsigned long st_ctime;
    unsigned long st_ctime_nsec;
    unsigned long long st_ino;
};

struct linux_stat_ver3
{
    uint64_t st_dev;
    uint16_t __pad1;
    uint16_t __reserved1;
    uint32_t st_ino;
    uint32_t st_mode;
    uint32_t st_nlink;
    uint32_t st_uid;
    uint32_t st_gid;
    uint64_t st_rdev;
    uint16_t __pad2;
    uint16_t __reserved2;
    int32_t st_size;
    uint32_t st_blksize;
    int32_t st_blocks;
    uint32_t st_atime;
    uint32_t st_atime_nsec;
    uint32_t st_mtime;
    uint32_t st_mtime_nsec;
    uint32_t st_ctime;
    uint32_t st_ctime_nsec;
    uint32_t __unused4;
    uint32_t __unused5;
};

struct linux_timespec
{
    int32_t tv_sec;
    int32_t tv_nsec;
};

struct linux_stat64_safe
{
    unsigned long st_dev;
    unsigned long st_dev_high;
    char pad[8];
    unsigned long st_mode;
    unsigned long st_nlink;
    unsigned long st_uid;
    unsigned long st_gid;
    unsigned long st_rdev;
    unsigned long st_rdev_high;
    char pad2[4];
    long st_size;
    long st_size_high;
    unsigned long st_blksize;
    unsigned long st_blocks;
    unsigned long st_blocks_high;
    linux_timespec st_atim;
    linux_timespec st_mtim;
    linux_timespec st_ctim;
    unsigned long st_ino;
    char pad3[4];
};

// =============================================================
//   File Type Flags (st_mode)
// =============================================================
#define LINUX_S_IFMT 0170000
#define LINUX_S_IFSOCK 0140000
#define LINUX_S_IFLNK 0120000
#define LINUX_S_IFREG 0100000
#define LINUX_S_IFBLK 0060000
#define LINUX_S_IFDIR 0040000
#define LINUX_S_IFCHR 0020000
#define LINUX_S_IFIFO 0010000

struct iovec
{
    void *iov_base;
    size_t iov_len;
};

namespace FileSystemBridge
{
    void initBridges();

    // MSYS/Windows compatible file operations intercepting Linux calls
    size_t bridgeFwrite(const void *ptr, size_t size, size_t count, FILE *stream);
    int bridgeFerror(FILE *stream);
    int bridgeFeof(FILE *stream);
    int bridgeFgetc(FILE *stream);

    int bridgeFileno(FILE *stream);
    long int bridgeLseek(int fd, long int offset, int whence);
    int bridgeReadlink(const char *path, char *buf, size_t bufsiz);
    FILE *bridgeFdopen(int fd, const char *mode);
    int bridgeSetvbuf(FILE *stream, char *buf, int mode, size_t size);
    size_t bridgeWritev(int fd, const struct iovec *iov, int iovcnt);
    int bridgeFgetpos(FILE *stream, void *position);
    int bridgeFsetpos(FILE *stream, const void *position);
    ssize_t bridgeReadv(int fd, const struct iovec *iov, int iovcnt);
    int bridgeDup(int fd);
    extern "C" int bridgeFsync(int fd);
    extern "C" int bridgeFdatasync(int fd);
    extern "C" void bridgeSync(void);
    // The file whose mode or times the game changes: the write folder's. NULL when only the game's folder has it, or
    // when that folder is not to be written: left as it is, *result the call's answer
    const char *attributesTarget(const char *winPath, char *buffer, size_t size, int *result);
    int bridgeAccess(const char *pathname, int mode);
    int bridgeChdir(const char *path);
    int bridgeChmod(const char *filename, int pmode);

    int bridgeCreat(const char *pathname, int mode);
    char *bridgeGetcwd(char *buf, size_t size);
} // namespace FileSystemBridge
extern "C"
{
    int bridgeFputs(const char *str, FILE *stream);
    int bridgeFputc(int c, FILE *stream);
    int bridgeGetc(FILE *stream);
    int bridgeUngetc(int c, FILE *stream);

    void *bridgeOpendir(const char *name);
    struct linux_dirent *bridgeReaddir(void *dirp);
    int bridgeReaddir_r(void *dirp, struct linux_dirent *entry, struct linux_dirent **result);
    int bridgeReaddir64R(void *dirp, struct linux_dirent64 *entry, struct linux_dirent64 **result);
    void bridgeRewinddir(void *dirp);
    int bridgeClosedir(void *dirp);
    int bridgeScandir(const char *path, struct linux_dirent ***list, int (*filter)(const struct linux_dirent *),
                      int (*compare)(const struct linux_dirent **, const struct linux_dirent **));
    int bridgeAlphasort(const struct linux_dirent **a, const struct linux_dirent **b);
    int bridgeRmdir(const char *path);
    int bridgeGlob64(const char *pattern, int flags, void *errfunc, struct linux_glob64 *pglob);
    void bridgeGlobfree64(struct linux_glob64 *pglob);

    int bridgeUnlink(const char *pathname);
    int bridgeRename(const char *oldpath, const char *newpath);

    int bridgeFstat(int fd, struct linux_stat64 *buf);
    int bridgeStat(const char *path, struct linux_stat64 *buf);
    int bridgeXstat(int ver, const char *path, struct linux_stat *buf);
    int bridgeXstat64(int ver, const char *path, struct linux_stat64 *buf);
    int bridgeLxstat(int ver, const char *path, struct linux_stat *buf);
    int bridgeLxstat64(int ver, const char *path, struct linux_stat64 *buf);
    int bridgeFxstat(int ver, int fd, struct linux_stat *buf);
    int bridgeFxstat64(int ver, int fd, struct linux_stat64 *buf);
    int bridgeXmknod(int ver, const char *path, unsigned int mode, void *dev);
    int bridgeFcntl(int fd, int cmd, ...);
}; // namespace FileSystemBridge
