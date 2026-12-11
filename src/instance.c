/*
 * Single-instance guard for GoodbyeDPI. See instance.h.
 */
#include <string.h>
#include "instance.h"

static int name_char_ok(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '-' || c == '_';
}

void instance_sanitize_name(const char *name, char *out, size_t out_size)
{
    size_t i, j = 0;

    if (!out || out_size == 0)
        return;
    out[0] = '\0';
    if (!name)
        name = "";
    for (i = 0; name[i] && j + 1 < out_size; i++) {
        if (name_char_ok(name[i]))
            out[j++] = name[i];
    }
    out[j] = '\0';
    if (j == 0) {
        strncpy(out, INSTANCE_DEFAULT_NAME, out_size - 1);
        out[out_size - 1] = '\0';
    }
}

void instance_mutex_name(const char *name, wchar_t *out, size_t out_size)
{
    char clean[INSTANCE_NAME_MAX + 1];
    size_t i;

    if (!out || out_size == 0)
        return;
    instance_sanitize_name(name, clean, sizeof(clean));
    /* "Global\\GoodbyeDPI-" + name */
    const char *prefix = "Global\\GoodbyeDPI-";
    size_t j = 0;
    for (i = 0; prefix[i] && j + 1 < out_size; i++)
        out[j++] = (wchar_t)prefix[i];
    for (i = 0; clean[i] && j + 1 < out_size; i++)
        out[j++] = (wchar_t)clean[i];
    out[j] = L'\0';
}

HANDLE instance_acquire(const char *name, int *already_running)
{
    wchar_t mutex_name[INSTANCE_NAME_MAX + 32];
    HANDLE handle;

    if (already_running)
        *already_running = FALSE;
    instance_mutex_name(name, mutex_name, sizeof(mutex_name) / sizeof(wchar_t));
    handle = CreateMutexW(NULL, TRUE, mutex_name);
    if (!handle)
        return NULL;
    if (already_running && GetLastError() == ERROR_ALREADY_EXISTS)
        *already_running = TRUE;
    return handle;
}

void instance_release(HANDLE handle)
{
    if (!handle)
        return;
    ReleaseMutex(handle);
    CloseHandle(handle);
}

int instance_is_running(const char *name)
{
    wchar_t mutex_name[INSTANCE_NAME_MAX + 32];
    HANDLE handle;
    int running = FALSE;
    DWORD err;

    instance_mutex_name(name, mutex_name, sizeof(mutex_name) / sizeof(wchar_t));
    handle = OpenMutexW(SYNCHRONIZE, FALSE, mutex_name);
    if (handle) {
        running = TRUE;
        CloseHandle(handle);
        return running;
    }
    err = GetLastError();
    (void)err;
    return running;
}
