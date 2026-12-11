/*
 * Single-instance guard for GoodbyeDPI.
 *
 * Running the same instance twice installs competing packet filters
 * and one copy can silently die. This guard makes the second copy
 * exit with a clear message instead. Different instance names stay
 * independent, so running several services with different settings
 * (for example GoodbyeDPI and GoodbyeDPI-YT) keeps working.
 */

#ifndef INSTANCE_H
#define INSTANCE_H

#include <windows.h>

#define INSTANCE_DEFAULT_NAME "GoodbyeDPI"
#define INSTANCE_NAME_MAX 64

/*
 * Sanitize a user supplied instance name into out (INSTANCE_NAME_MAX+1
 * bytes). Only letters, digits, '-' and '_' survive; anything else is
 * dropped. An empty result falls back to the default name.
 */
void instance_sanitize_name(const char *name, char *out, size_t out_size);

/* Build the mutex object name for an instance. Pairs with sanitize. */
void instance_mutex_name(const char *name, wchar_t *out, size_t out_size);

/*
 * Create (or open) the instance mutex. Returns a valid handle when
 * acquired, and sets *already_running to TRUE when another live
 * instance holds it. Returns NULL on failure with *already_running
 * set to FALSE.
 */
HANDLE instance_acquire(const char *name, int *already_running);

void instance_release(HANDLE handle);

/* Non-creating probe used by --doctor and --unload-driver. */
int instance_is_running(const char *name);

#endif
