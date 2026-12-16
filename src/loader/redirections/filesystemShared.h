#pragma once

#ifdef __linux__
#include <sys/select.h>
#else
#include <winsock2.h>
#endif
#include <dirent.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
typedef enum
{
    NO_DEVICE = 0,
    BASEBOARD = 1,
    EEPROM = 2,
    SERIAL0 = 3,
    SERIAL1 = 4,
    PCI_CARD_000 = 5,
    DEVICE_COUNT
} DeviceType;

#define NO_FD (-1)

typedef enum
{
    CPUINFO = 0,
    OSRELEASE = 1,
    PCI_CARD_1F0 = 2,
    FILE_RW1 = 3,
    FILE_RW2 = 4,
    FILE_HARLEY = 5,
    FILE_FONT_ABC = 6,
    FILE_FONT_TGA = 7,
    FILE_LOGO_TGA = 8,
    ROUTE = 9
} FileTypes;

#ifdef __cplusplus
extern "C" {
#endif

void ConvertPath(char *dst, const char *src, size_t size);
// A game's own paths, rewritten before the others (a cabinet's /pm as the game's folder): src, or buffer filled
void sharedSetPathRewrite(const char *(*rewrite)(const char *src, char *buffer, size_t size));
int sharedRemove(const char *path);
int sharedMkdir(const char *path, mode_t mode);
int sharedOpen(const char *pathname, int flags, ...);
int sharedOpen64(const char *pathname, int flags, ...);
int sharedWrite(int fd, const void *buf, size_t count);
FILE *sharedFopen(const char *pathname, const char *mode);
FILE *sharedFopen64(const char *pathname, const char *mode);
int sharedFclose(FILE *stream);
int sharedClose(int fd);
char *sharedFgets(char *str, int n, FILE *stream);
int sharedFeof(FILE *stream);
ssize_t sharedRead(int fd, void *buf, size_t count);
size_t sharedFread(void *buf, size_t size, size_t count, FILE *stream);
long int sharedFtell(FILE *stream);
int sharedFseek(FILE *stream, long int offset, int whence);
void sharedRewind(FILE *stream);
int sharedIoctl(int fd, unsigned long int request, ...);
int sharedNamcoIfconfig(const char *path);
void sharedEth0Set(const char *ifconfigArguments);
const char *sharedEth0SetAddress(void);
int sharedSelect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, struct timeval *timeout);
#ifdef _WIN32
const char *sharedBinaryMode(const char *mode, char *buffer, size_t size);
const char *sharedSrtvAddress(void);
// The link on one PC: the cabinet's address is a loopback one other than 127.0.0.1 (127.0.0.2, 127.0.0.3...), one for
// each copy of the loader. NULL for a cabinet on the network or a game alone
const char *sharedLocalLinkAddress(void);
bool sharedSocketFcntl(int fd, int cmd, int arg, int *result);
// This PC's address and mask on its network (the adapter to the Internet), network order. False: none
bool sharedLanAddress(uint32_t *address, uint32_t *mask);
// The sockets set O_ASYNC: whether there are any, and whether one has data waiting, after waiting for some up to
// timeoutMs (Linux would send SIGIO)
bool sharedSocketsAsync(void);
bool sharedSocketsAsyncReadable(int timeoutMs);
// The game's SIGIO handler called when an O_ASYNC socket has data (elfLoader/libcBridge.cpp): from the calls a game
// makes all the time, on its own threads, never inside the handler itself
void sharedSigioPoll(void);
// The game's descriptor for a new Winsock socket (-1 when none is left), and the socket behind a descriptor
// (INVALID_SOCKET: not one of the game's sockets)
int sharedSocketFdNew(SOCKET s);
SOCKET sharedSocketOf(int fd);
bool socketNonBlocking(SOCKET s);
#endif

#ifdef __cplusplus
}
#endif