#ifndef _TCC_TOUR_SINGLE_H
#define _TCC_TOUR_SINGLE_H

#define TCC_VERSION                "0.9.28rc"
#define TCC_TARGET_I386            1
#define CONFIG_TCC_STATIC          1
#define CONFIG_TCC_BCHECK          0
#define CONFIG_TCC_BACKTRACE       0
#define CONFIG_TCC_SEMLOCK         0
#define CONFIG_TCC_CROSSPREFIX     ""
#define CONFIG_TCC_ELFINTERP       ""
#define CONFIG_TCCDIR              "/nvme/tcc:/sata/tcc"
#define CONFIG_TCC_CRTPREFIX       "/nvme/tlibc:/sata/tlibc"
#define CONFIG_TCC_SYSINCLUDEPATHS "/nvme/tlibc:/sata/tlibc"
#define CONFIG_TCC_LIBPATHS        "/nvme/tlibc:/sata/tlibc"

#include "../kernel.h"
#include "../drivers/disk/ext4/include/ext4_oflags.h"

typedef int          ssize_t;
typedef unsigned int time_t;
typedef unsigned int jmp_buf[6];

static int errno = 0;
static char *_tcc_environ[] = {NULL};
#define environ _tcc_environ

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

#ifndef O_BINARY
#define O_BINARY 0x8000
#endif

#define PROT_READ  0x1
#define PROT_WRITE 0x2
#define PROT_EXEC  0x4

int  sys_fs_open_raw(const char *path, int write_mode);
int  sys_fs_read_raw(int fd, void *buf, unsigned int count);
int  sys_fs_write_raw(int fd, const void *buf, unsigned int count);
int  sys_fs_lseek_raw(int fd, int offset, int whence);
int  sys_fs_close_raw(int fd);
int  sys_fs_unlink_raw(const char *path);
unsigned int sys_rtc_unix_time(void);

extern uint8_t CurrentHour;
extern uint8_t CurrentMinute;
extern uint8_t CurrentSec;

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

static struct tm _tcc_tm;

struct tm *localtime(const time_t *timep) {
    (void)timep;
    _tcc_tm.tm_sec  = CurrentSec;
    _tcc_tm.tm_min  = CurrentMinute;
    _tcc_tm.tm_hour = CurrentHour;
    _tcc_tm.tm_mday = 8;
    _tcc_tm.tm_mon  = 11;
    _tcc_tm.tm_year = 126;
    return &_tcc_tm;
}

__attribute__((naked, returns_twice)) int setjmp(jmp_buf env) {
    asm volatile (
        "movl 4(%esp), %eax\n\t"
        "movl %ebx, 0(%eax)\n\t"
        "movl %esi, 4(%eax)\n\t"
        "movl %edi, 8(%eax)\n\t"
        "movl %ebp, 12(%eax)\n\t"
        "leal 4(%esp), %ecx\n\t"
        "movl %ecx, 16(%eax)\n\t"
        "movl 0(%esp), %ecx\n\t"
        "movl %ecx, 20(%eax)\n\t"
        "xorl %eax, %eax\n\t"
        "ret"
    );
}

__attribute__((naked)) void longjmp(jmp_buf env, int val) {
    asm volatile (
        "movl 4(%esp), %edx\n\t"
        "movl 8(%esp), %eax\n\t"
        "testl %eax, %eax\n\t"
        "jnz 1f\n\t"
        "incl %eax\n\t"
        "1:\n\t"
        "movl 0(%edx), %ebx\n\t"
        "movl 4(%edx), %esi\n\t"
        "movl 8(%edx), %edi\n\t"
        "movl 12(%edx), %ebp\n\t"
        "movl 16(%edx), %esp\n\t"
        "jmp *20(%edx)"
    );
}


char *strchr(const char *s, int c) {
    while (*s != '\0') {
        if (*s == (char)c) return (char *)s;
        s++;
    }
    return c == '\0' ? (char *)s : NULL;
}

char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s != '\0') {
        if (*s == (char)c) last = s;
        s++;
    }
    if (c == '\0') return (char *)s;
    return (char *)last;
}

char *strerror(int errnum) {
    (void)errnum;
    return "TOUR I/O error";
}

typedef struct {
    int fd;
    int is_std;
} FILE;

static FILE _tcc_stdin  = {0, 1};
static FILE _tcc_stdout = {1, 1};
static FILE _tcc_stderr = {2, 1};

#define stdin  (&_tcc_stdin)
#define stdout (&_tcc_stdout)
#define stderr (&_tcc_stderr)
#define EOF    (-1)

char *strdup(const char *s) {
    if (!s) return NULL;
    size_t len = 0;
    while (s[len]) len++;
    char *copy = (char *)kmalloc(len + 1);
    if (!copy) return NULL;
    for (size_t i = 0; i <= len; i++) copy[i] = s[i];
    return copy;
}

int open(const char *path, int flags, ...) {
    int write_mode = (flags & (O_WRONLY | O_RDWR | O_CREAT | O_TRUNC)) ? 1 : 0;
    return sys_fs_open_raw(path, write_mode);
}

int read(int fd, void *buf, unsigned int count) {
    return sys_fs_read_raw(fd, buf, count);
}

int write(int fd, const void *buf, unsigned int count) {
    if (fd == 1 || fd == 2) {
        const char *p = (const char *)buf;
        for (unsigned int i = 0; i < count; i++) put_char(p[i], 0x0F);
        return (int)count;
    }
    return sys_fs_write_raw(fd, buf, count);
}

int lseek(int fd, int offset, int whence) {
    return sys_fs_lseek_raw(fd, offset, whence);
}

int close(int fd) {
    return sys_fs_close_raw(fd);
}

int unlink(const char *path) {
    return sys_fs_unlink_raw(path);
}

FILE *fdopen(int fd, const char *mode) {
    (void)mode;
    if (fd < 0) return NULL;
    FILE *f = (FILE *)kmalloc(sizeof(FILE));
    if (!f) return NULL;
    f->fd = fd;
    f->is_std = 0;
    return f;
}

FILE *_tcc_fopen(const char *path, const char *mode) {
    int w = (mode && (mode[0] == 'w' || mode[0] == 'a')) ? 1 : 0;
    int fd = sys_fs_open_raw(path, w);
    if (fd < 0) return NULL;
    return fdopen(fd, mode);
}

FILE *freopen(const char *path, const char *mode, FILE *stream) {
    (void)path; (void)mode;
    return stream;
}

size_t _tcc_fread(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    if (!stream || stream->is_std || size == 0 || nmemb == 0) return 0;
    int r = sys_fs_read_raw(stream->fd, ptr, (unsigned int)(size * nmemb));
    return r > 0 ? (size_t)r / size : 0;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream) {
    if (!stream || size == 0 || nmemb == 0) return 0;
    if (stream->is_std) {
        write(stream->fd, ptr, (unsigned int)(size * nmemb));
        return nmemb;
    }
    int r = sys_fs_write_raw(stream->fd, ptr, (unsigned int)(size * nmemb));
    return r > 0 ? (size_t)r / size : 0;
}

int _tcc_fclose(FILE *stream) {
    if (!stream || stream->is_std) return 0;
    int r = sys_fs_close_raw(stream->fd);
    kfree(stream);
    return r;
}

int fflush(FILE *stream) { (void)stream; return 0; }

int fputc(int c, FILE *stream) {
    char ch = (char)c;
    fwrite(&ch, 1, 1, stream);
    return (unsigned char)c;
}

int fputs(const char *s, FILE *stream) {
    size_t len = 0;
    while (s[len]) len++;
    fwrite(s, 1, len, stream);
    return 0;
}

int vfprintf(FILE *stream, const char *fmt, va_list ap) {
    char buf[512];
    int pos = 0;
    while (*fmt && pos < 510) {
        if (*fmt != '%') { buf[pos++] = *fmt++; continue; }
        fmt++;
        if (*fmt == '%') { buf[pos++] = *fmt++; continue; }
        while (*fmt == '0' || (*fmt >= '1' && *fmt <= '9') || *fmt == 'l' || *fmt == 'z' || *fmt == 'h') fmt++;
        if (*fmt == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s && pos < 510) buf[pos++] = *s++;
        } else if (*fmt == 'd' || *fmt == 'i') {
            int v = va_arg(ap, int);
            if (v < 0 && pos < 510) { buf[pos++] = '-'; v = -v; }
            char tmp[16]; int n = 0;
            do { tmp[n++] = (char)('0' + (v % 10)); v /= 10; } while (v);
            while (n > 0 && pos < 510) buf[pos++] = tmp[--n];
        } else if (*fmt == 'u' || *fmt == 'x' || *fmt == 'X' || *fmt == 'p') {
            unsigned int v = va_arg(ap, unsigned int);
            unsigned int base = (*fmt == 'u') ? 10u : 16u;
            const char *dig = (*fmt == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";
            char tmp[16]; int n = 0;
            do { tmp[n++] = dig[v % base]; v /= base; } while (v);
            while (n > 0 && pos < 510) buf[pos++] = tmp[--n];
        } else if (*fmt == 'c') {
            buf[pos++] = (char)va_arg(ap, int);
        }
        if (*fmt) fmt++;
    }
    buf[pos] = '\0';
    fwrite(buf, 1, (size_t)pos, stream);
    return pos;
}

int fprintf(FILE *stream, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stream, fmt, ap);
    va_end(ap);
    return r;
}

int mprotect(void *addr, size_t len, int prot) { (void)addr; (void)len; (void)prot; return 0; }
char *getenv(const char *name) { (void)name; return NULL; }
int atoi(const char *str);

char *strcat(char *dest, const char *src) {
    char *start = dest;
    while (*dest != '\0') dest++;
    while ((*dest++ = *src++) != '\0');
    return start;
}

char *realpath(const char *path, char *resolved_path) {
    if (!path) return NULL;
    if (resolved_path) {
        size_t i = 0;
        while (path[i]) { resolved_path[i] = path[i]; i++; }
        resolved_path[i] = '\0';
        return resolved_path;
    }
    return strdup(path);
}

long double ldexpl(long double x, int exp) {
    while (exp > 0) { x *= 2.0L; exp--; }
    while (exp < 0) { x *= 0.5L; exp++; }
    return x;
}

long double strtold(const char *nptr, char **endptr) {
    long double res = 0.0L, sign = 1.0L;
    while (*nptr == ' ' || *nptr == '\t') nptr++;
    if (*nptr == '-') { sign = -1.0L; nptr++; }
    else if (*nptr == '+') nptr++;
    while (*nptr >= '0' && *nptr <= '9') {
        res = res * 10.0L + (*nptr - '0');
        nptr++;
    }
    if (*nptr == '.') {
        nptr++;
        long double frac = 0.1L;
        while (*nptr >= '0' && *nptr <= '9') {
            res += (*nptr - '0') * frac;
            frac *= 0.1L;
            nptr++;
        }
    }
    if (endptr) *endptr = (char *)nptr;
    return res * sign;
}

time_t _tcc_time(time_t *t) { time_t now = sys_rtc_unix_time(); if (t) *t = now; return now; }
__attribute__((noreturn)) void exit(int code) { (void)code; while (1) asm volatile ("hlt"); }

char *getcwd(char *buf, size_t size) {
    if (!buf || size < 6) return NULL;
    const char *root = nvme_mounted ? "/nvme" : (sata_mounted ? "/sata" : "/");
    size_t i = 0;
    while (root[i] && i + 1 < size) { buf[i] = root[i]; i++; }
    buf[i] = '\0';
    return buf;
}

#define _STDIO_H
#define _STDLIB_H
#define _STRING_H
#define _ERRNO_H
#define _FCNTL_H
#define _UNISTD_H
#define _SIGNAL_H
#define _SETJMP_H
#define _TIME_H
#define _SYS_TIME_H
#define _SYS_MMAN_H
#define _SYS_STAT_H

#define time   _tcc_time
#define fopen  _tcc_fopen
#define fread  _tcc_fread
#define fclose _tcc_fclose

#define ONE_SOURCE 1
#include "libtcc.c"
#undef time
#undef fopen
#undef fread
#undef fclose
#endif
