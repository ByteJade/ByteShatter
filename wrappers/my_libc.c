#include "wrapper.h"
#include <stdio.h>
#include <unistd.h>

WRAP_FUNC(exit)
WRAP_FUNC(_exit)
WRAP_FUNC(abort)
WRAP_FUNC(__libc_start_main)

// IO
WRAP_FUNC(putc)
WRAP_FUNC(puts)
WRAP_FUNC(putchar)
WRAP_BIG_FUNC(printf)
WRAP_BIG_FUNC(sprintf)
WRAP_BIG_FUNC(snprintf)
WRAP_BIG_FUNC(scanf)
WRAP_BIG_FUNC(sscanf)
WRAP_BIG_FUNC(perror)
WRAP_BIG_FUNC(__printf_chk)
WRAP_BIG_FUNC(__fprintf_chk)
WRAP_BIG_FUNC(__asprintf_chk)
WRAP_BIG_FUNC(__snprintf_chk)
WRAP_BIG_FUNC(__vsnprintf_chk)

// file
WRAP_FUNC(fflush)
WRAP_FUNC(fflush_unlocked)
WRAP_FUNC(fgetc)
WRAP_FUNC(ungetc)
WRAP_FUNC(putwc)
WRAP_FUNC(fputc)
WRAP_FUNC(fputs)
WRAP_FUNC(fputs_unlocked)
WRAP_BIG_FUNC(fprintf)
WRAP_FUNC(fread)
WRAP_FUNC(fwrite)
WRAP_FUNC(opendir)
WRAP_FUNC(readdir)
WRAP_FUNC(closedir)
WRAP_FUNC(ftello64)
WRAP_FUNC(fseeko64)
WRAP_FUNC(fseek)
WRAP_FUNC(lseek)
WRAP_FUNC(getc)
WRAP_FUNC(fdopen)
WRAP_FUNC(dirfd)
WRAP_FUNC(fopen)
WRAP_FUNC(fclose)
WRAP_FUNC(open)
WRAP_FUNC(close)
WRAP_FUNC(write)
WRAP_FUNC(read)
WRAP_FUNC(mkdir)
WRAP_FUNC(fileno)
WRAP_FUNC(symlink)
WRAP_FUNC(chdir)
WRAP_FUNC(fchdir)
WRAP_FUNC(fdopendir)
WRAP_FUNC(rename)
WRAP_FUNC(remove)
WRAP_FUNC(fstat)
WRAP_FUNC(setvbuf)
WRAP_FUNC(fchmodat)
WRAP_FUNC(link)
WRAP_FUNC(readlink)
WRAP_FUNC(stat)
WRAP_FUNC(writev)
WRAP_FUNC(getwc)
WRAP_FUNC(sendfile)
WRAP_FUNC(utimensat)
WRAP_FUNC(fchmod)
WRAP_FUNC(poll)
WRAP_BIG_FUNC(openat) // maybe incorrect
WRAP_VOID_FUNC(rewind)

// locale
WRAP_FUNC(__ctype_get_mb_cur_max)
WRAP_FUNC(__wcsxfrm_l)
WRAP_FUNC(__wctype_l)
WRAP_FUNC(__wcscoll_l)
WRAP_FUNC(__wcsftime_l)
WRAP_FUNC(__iswctype_l)
WRAP_FUNC(__nl_langinfo_l)
WRAP_FUNC(nl_langinfo_l)
WRAP_FUNC(nl_langinfo)
WRAP_FUNC(strtold_l)
WRAP_FUNC(__towlower_l)
WRAP_FUNC(__towupper_l)
WRAP_FUNC(__strtof_l)
WRAP_FUNC(__strtod_l)
WRAP_FUNC(__strxfrm_l)
WRAP_FUNC(__strcoll_l)
WRAP_FUNC(__strftime_l)
WRAP_FUNC(__duplocale)
WRAP_FUNC(__newlocale)
WRAP_FUNC(__freelocale)
WRAP_FUNC(__uselocale)
WRAP_FUNC(newlocale)
WRAP_FUNC(freelocale)
WRAP_FUNC(uselocale)
WRAP_FUNC(setlocale)
WRAP_FUNC(bindtextdomain)
WRAP_FUNC(bind_textdomain_codeset)
WRAP_FUNC(gettext)

// string
WRAP_FUNC(__strcpy_chk)
WRAP_FUNC(__stpcpy_chk)
WRAP_FUNC(__strcat_chk)
WRAP_FUNC(__realpath_chk)
WRAP_FUNC(__isoc23_strtol)
WRAP_FUNC(__isoc23_strtoul)
WRAP_FUNC(__isoc23_sscanf)
WRAP_FUNC(strtof128)
WRAP_FUNC(strfromf128)
WRAP_FUNC(isspace)
WRAP_FUNC(strcasecmp)
WRAP_FUNC(strcpy)
WRAP_FUNC(strtok)
WRAP_FUNC(strsep)
WRAP_FUNC(strlen)
WRAP_FUNC(strcmp)
WRAP_FUNC(strtod)
WRAP_FUNC(strstr)
WRAP_FUNC(strchr)
WRAP_FUNC(strncmp)
WRAP_FUNC(strrchr)
WRAP_FUNC(strcoll)
WRAP_FUNC(strnlen)
WRAP_FUNC(strspn)
WRAP_FUNC(stpcpy)
WRAP_FUNC(strncpy)
WRAP_FUNC(strdup)
WRAP_FUNC(strtol)
WRAP_FUNC(strtold)
WRAP_FUNC(strerror)
WRAP_FUNC(atoi)
WRAP_FUNC(getopt_long)
WRAP_FUNC(optarg)
WRAP_FUNC(dgettext)
WRAP_FUNC(truncate)

// wide string
WRAP_FUNC(wmemset)
WRAP_FUNC(wmemcpy)
WRAP_FUNC(wmemcmp)
WRAP_FUNC(wmemchr)
WRAP_FUNC(wmemmove)
WRAP_FUNC(mbrtowc)
WRAP_FUNC(mbsnrtowcs)
WRAP_FUNC(wcslen)
WRAP_FUNC(wcscmp)
WRAP_FUNC(wctob)
WRAP_FUNC(wcrtomb)
WRAP_FUNC(mbsrtowcs)
WRAP_FUNC(btowc)
WRAP_FUNC(wcsnrtombs)
WRAP_FUNC(ungetwc)

// memory
WRAP_FUNC(__memset_chk)
WRAP_FUNC(__memcpy_chk)
WRAP_FUNC(__memmove_chk)
WRAP_FUNC(mempcpy)
WRAP_FUNC(memcpy)
WRAP_FUNC(memmove)
WRAP_FUNC(memset)
WRAP_FUNC(memcmp)
WRAP_FUNC(memchr)
WRAP_FUNC(malloc)
WRAP_FUNC(calloc)
WRAP_FUNC(realloc)
WRAP_VOID_FUNC(free)

// time
WRAP_FUNC(time)
WRAP_FUNC(ctime)
WRAP_FUNC(clock_getres)
WRAP_FUNC(clock_gettime)
WRAP_FUNC(gettimeofday)
WRAP_FUNC(nanosleep)
WRAP_FUNC(sleep)
WRAP_FUNC(usleep)

// env
WRAP_FUNC(getenv)
WRAP_FUNC(setenv)
WRAP_FUNC(getauxval)
WRAP_FUNC(getrusage)
WRAP_FUNC(sysconf)

// CXA
WRAP_VOID_FUNC(__cxa_atexit)
WRAP_VOID_FUNC(__cxa_finalize)
WRAP_VOID_FUNC(__stack_chk_fail)
WRAP_VOID_FUNC(__assert_fail)

WRAP_FUNC(wait)
WRAP_FUNC(fork)
WRAP_FUNC(rand)
WRAP_FUNC(srand)
WRAP_FUNC(isatty)
WRAP_FUNC(ioctl)
WRAP_FUNC(lstat)
WRAP_FUNC(unlinkat)
WRAP_FUNC(statvfs)
WRAP_FUNC(strerror_r)
WRAP_FUNC(sched_yield)
WRAP_FUNC(secure_getenv)
WRAP_FUNC(get_nprocs)
WRAP_FUNC(getcwd)
WRAP_FUNC(getentropy)

WRAP_FUNC(iconv)
WRAP_FUNC(iconv_open)
WRAP_FUNC(iconv_close)

WRAP_FUNC(mmap)
WRAP_FUNC(munmap)
WRAP_FUNC(getpagesize)
WRAP_FUNC(arc4random)
WRAP_FUNC(posix_memalign)

typedef struct {
    unsigned int gp_offset;
    unsigned int fp_offset;
    char *overflow_arg_area;
    char *reg_save_area;
} my_va_list;

size_t my_va_arg_r(void* vlist) {
    my_va_list *ap = (my_va_list *)vlist;
    size_t value;
    if (ap->gp_offset < 48) {
        char *reg_ptr = ap->reg_save_area + ap->gp_offset;
        value = *(size_t *)reg_ptr;
        ap->gp_offset += 8;
    } else {
        value = *(size_t *)ap->overflow_arg_area;
        ap->overflow_arg_area += 8;
    }
    return value;
}
double my_va_arg_x(void* vlist) {
    double value;
    my_va_list *ap = (my_va_list *)vlist;
    if (ap->fp_offset < 176) {
        char *reg_ptr = ap->reg_save_area + ap->fp_offset;
        value = *(double *)reg_ptr;
        ap->fp_offset += 16;
    } else {
        value = *(double *)ap->overflow_arg_area;
        ap->overflow_arg_area += 8;
    }
    return value;
}
int construct_format(const char* src, char* dst) {
    int pos = 0;
    dst[pos++] = '%';
    char c = *src++;
    dst[pos++] = c;
    if (c == 'l') {
        dst[pos++] = *src++;
    }
    dst[pos] = '\0';
    return pos-1;
}
size_t my_vsnprintf(char *buffer, size_t bufsz, const char *format, void* vlist) {
    char c;
    size_t cur = 0;
    size_t avail = bufsz;
    char* top = buffer;
    do {
        c = *format++;
        if (c == '%') {
            char nformat[10];
            int pos = construct_format(format, nformat);
            if (nformat[pos] == 'f' || nformat[pos] == 'g') {
                cur += snprintf(top, avail, nformat, my_va_arg_x(vlist));
            }else {
                cur += snprintf(top, avail, nformat, my_va_arg_r(vlist));
            }
            format += pos;
        } else {
            if (buffer && cur < bufsz) *top = c;
            cur++;
        }
        if (buffer && cur < bufsz) {
            top = buffer + cur;
            avail = bufsz - cur;
        } else {
            top = NULL;
            avail = 0;
        }
    } while (c != '\0');
    WRAPPED_RET(cur);
    return cur;
}
size_t my_vprintf(const char *format, void* vlist) {
    char buffer[256];
    size_t cur = my_vsnprintf(buffer, sizeof(buffer), format, vlist);
    printf("%s", buffer);
    WRAPPED_RET(cur);
    return cur;
}
void my_backtrace() {
    printf("TODO: my_backtrace\n");
}
void my_backtrace_symbols() {
    printf("TODO: my_backtrace_symbols\n");
}
int syscall_override[] = {
    [0] = 63,
    [1] = 64,
    [9] = 222,
    [11] = 215,
};
long my_syscall(long sysno, long arg1, long arg2, long arg3, long arg4, long arg5, long arg6) {
    long ret = syscall(syscall_override[sysno], arg1, arg2, arg3, arg4, arg5, arg6);
    WRAPPED_RET(ret);
    return ret;
}

// pthread
WRAP_FUNC(pthread_create)
WRAP_FUNC(pthread_detach)
WRAP_FUNC(pthread_equal)
WRAP_FUNC(pthread_self)
WRAP_FUNC(pthread_join)
WRAP_FUNC(pthread_once)
WRAP_FUNC(pthread_cancel)
WRAP_FUNC(pthread_sigmask)
WRAP_FUNC(pthread_setspecific)
WRAP_FUNC(pthread_getspecific)
WRAP_FUNC(pthread_key_create)
WRAP_FUNC(pthread_key_delete)

WRAP_FUNC(pthread_rwlock_rdlock)
WRAP_FUNC(pthread_rwlock_wrlock)
WRAP_FUNC(pthread_rwlock_unlock)

WRAP_FUNC(pthread_cond_init)
WRAP_FUNC(pthread_cond_destroy)
WRAP_FUNC(pthread_cond_wait)
WRAP_FUNC(pthread_cond_broadcast)
WRAP_FUNC(pthread_cond_signal)

WRAP_FUNC(pthread_attr_init)
WRAP_FUNC(pthread_attr_destroy)
WRAP_FUNC(pthread_attr_setscope)
WRAP_FUNC(pthread_attr_setguardsize)
WRAP_FUNC(pthread_attr_setstack)

WRAP_FUNC(pthread_mutex_init)
WRAP_FUNC(pthread_mutex_destroy)
WRAP_FUNC(pthread_mutex_lock)
WRAP_FUNC(pthread_mutex_unlock)

WRAP_FUNC(pthread_mutexattr_init)
WRAP_FUNC(pthread_mutexattr_destroy)
WRAP_FUNC(pthread_mutexattr_settype)