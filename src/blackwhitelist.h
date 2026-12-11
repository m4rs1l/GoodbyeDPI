#ifndef BLACKWHITELIST_H
#define BLACKWHITELIST_H

#include <stddef.h>

int blackwhitelist_load_list(const char *filename);
/* Drop every loaded host. Used before a reload. */
void blackwhitelist_clear(void);
/* Reload tracked blacklist files whose mtime changed since they
 * were loaded. Returns 1 when a reload happened, 0 otherwise.
 * Empty files are skipped (update in progress). */
int blackwhitelist_reload_changed(void);
int blackwhitelist_check_hostname(const char *host_addr, size_t host_len);
#endif /* BLACKWHITELIST_H */
