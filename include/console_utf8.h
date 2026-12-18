#ifndef FENIX_CONSOLE_UTF8_H
#define FENIX_CONSOLE_UTF8_H

#include <stdio.h>

#ifdef _WIN32
#include <io.h>
#include <stdarg.h>
#include <stdlib.h>
#include <windows.h>

static __inline int console_vfprintf(FILE *stream, const char *format, va_list args)
{
    int fd = _fileno(stream);
    HANDLE handle = fd >= 0 ? (HANDLE)_get_osfhandle(fd) : INVALID_HANDLE_VALUE;
    DWORD mode, written;
    va_list measure;
    int bytes, chars, result = -1;
    char *utf8;
    WCHAR *wide;

    /* Files and pipes receive the original UTF-8 bytes. */
    if (!GetConsoleMode(handle, &mode))
        return vfprintf(stream, format, args);

    va_copy(measure, args);
    bytes = vsnprintf(NULL, 0, format, measure);
    va_end(measure);
    if (bytes <= 0)
        return bytes;

    utf8 = malloc((size_t)bytes + 1);
    if (!utf8)
        return -1;
    vsnprintf(utf8, (size_t)bytes + 1, format, args);

    chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, bytes, NULL, 0);
    if (!chars) {
        /* Asset names can contain bytes from the original Fenix code page. */
        result = fwrite(utf8, 1, (size_t)bytes, stream) == (size_t)bytes ? bytes : -1;
        free(utf8);
        return result;
    }

    wide = malloc((size_t)chars * sizeof(*wide));
    if (wide && MultiByteToWideChar(CP_UTF8, 0, utf8, bytes, wide, chars) == chars &&
        fflush(stream) == 0 &&
        WriteConsoleW(handle, wide, chars, &written, NULL) && written == (DWORD)chars)
        result = bytes;

    free(wide);
    free(utf8);
    return result;
}

static __inline int console_fprintf(FILE *stream, const char *format, ...)
{
    int result;
    va_list args;

    va_start(args, format);
    result = console_vfprintf(stream, format, args);
    va_end(args);
    return result;
}

#define console_printf(...) console_fprintf(stdout, __VA_ARGS__)
#else
#define console_vfprintf vfprintf
#define console_fprintf fprintf
#define console_printf printf
#endif

#endif
