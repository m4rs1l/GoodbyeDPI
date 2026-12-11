/*
 * Blacklist for GoodbyeDPI HTTP DPI circumvention tricks
 *
 * This is a simple domain hash table.
 * Domain records are added from a text file, where every
 * domain is separated with a new line.
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#ifdef _WIN32
#include <windows.h>
#else
#include <stddef.h>
#define FALSE 0
#define TRUE 1
#endif
#include <stdio.h>
#include <sys/stat.h>
#include "goodbyedpi.h"
#include "utils/uthash.h"
#include "utils/getline.h"

typedef struct blackwhitelist_record {
    const char *host;
    UT_hash_handle hh;   /* makes this structure hashable */
} blackwhitelist_record_t;

static blackwhitelist_record_t *blackwhitelist = NULL;

static int check_get_hostname(const char *host) {
    blackwhitelist_record_t *tmp_record = NULL;
    if (!blackwhitelist) return FALSE;

    HASH_FIND_STR(blackwhitelist, host, tmp_record);
    if (tmp_record) {
        debug("check_get_hostname found host\n");
        return TRUE;
    }
    debug("check_get_hostname host not found\n");
    return FALSE;
}

static int add_hostname(const char *host) {
    if (!host)
        return FALSE;

    blackwhitelist_record_t *tmp_record = malloc(sizeof(blackwhitelist_record_t));
    char *host_c = NULL;

    if (!check_get_hostname(host)) {
        host_c = strdup(host);
        tmp_record->host = host_c;
        HASH_ADD_KEYPTR(hh, blackwhitelist, tmp_record->host,
                        strlen(tmp_record->host), tmp_record);
        debug("Added host %s\n", host_c);
        return TRUE;
    }
    debug("Not added host %s\n", host);
    free(tmp_record);
    if (host_c)
        free(host_c);
    return FALSE;
}

typedef struct tracked_file {
    char *path;
    time_t mtime;
} tracked_file_t;

static tracked_file_t *tracked_files = NULL;
static size_t tracked_count = 0;
static size_t tracked_cap = 0;

static int stat_mtime(const char *path, time_t *mtime_out)
{
    struct stat st;
    if (stat(path, &st) != 0)
        return FALSE;
    *mtime_out = st.st_mtime;
    return TRUE;
}

static void track_file(const char *path)
{
    size_t i;
    time_t mtime = 0;

    for (i = 0; i < tracked_count; i++) {
        if (strcmp(tracked_files[i].path, path) == 0)
            return;
    }
    if (tracked_count == tracked_cap) {
        size_t new_cap = tracked_cap ? tracked_cap * 2 : 4;
        tracked_file_t *grown =
            realloc(tracked_files, new_cap * sizeof(tracked_file_t));
        if (!grown)
            return;
        tracked_files = grown;
        tracked_cap = new_cap;
    }
    tracked_files[tracked_count].path = strdup(path);
    if (!tracked_files[tracked_count].path)
        return;
    if (!stat_mtime(path, &mtime))
        mtime = 0;
    tracked_files[tracked_count].mtime = mtime;
    tracked_count++;
}

static int load_blacklist_file(const char *filename) {
    char *line = malloc(HOST_MAXLEN + 1);
    size_t linelen = HOST_MAXLEN + 1;
    int cnt = 0;
    ssize_t read;

    FILE *fp = fopen(filename, "r");
    if (!fp) return FALSE;

    while ((read = getline(&line, &linelen, fp)) != -1) {
        /* works with both \n and \r\n */
        line[strcspn(line, "\r\n")] = '\0';
        if (strlen(line) > HOST_MAXLEN) {
            printf("WARNING: host %s exceeds maximum host length and has not been added\n",
                line);
            continue;
        }
        if (strlen(line) < 2) {
            printf("WARNING: host %s is less than 2 characters, skipping\n", line);
            continue;
        }
        if (add_hostname(line))
            cnt++;
    }
    free(line);
    if (!blackwhitelist) return FALSE;
    printf("Loaded %d hosts from file %s\n", cnt, filename);
    fclose(fp);
    return TRUE;
}

void blackwhitelist_clear(void)
{
    blackwhitelist_record_t *tmp_record, *tmp_record2 = NULL;

    HASH_ITER(hh, blackwhitelist, tmp_record, tmp_record2) {
        HASH_DEL(blackwhitelist, tmp_record);
        free((void *)tmp_record->host);
        free(tmp_record);
    }
}

int blackwhitelist_load_list(const char *filename)
{
    int ok = load_blacklist_file(filename);
    if (ok)
        track_file(filename);
    return ok;
}

int blackwhitelist_reload_changed(void)
{
    size_t i;
    int changed = FALSE;

    if (!tracked_count)
        return FALSE;
    for (i = 0; i < tracked_count; i++) {
        struct stat st;
        if (stat(tracked_files[i].path, &st) != 0)
            continue;
        if (st.st_size == 0)
            continue; /* update in progress, retry next check */
        if (st.st_mtime != tracked_files[i].mtime)
            changed = TRUE;
    }
    if (!changed)
        return FALSE;

    blackwhitelist_clear();
    for (i = 0; i < tracked_count; i++) {
        time_t mtime = 0;
        load_blacklist_file(tracked_files[i].path);
        if (stat_mtime(tracked_files[i].path, &mtime))
            tracked_files[i].mtime = mtime;
    }
    return TRUE;
}

int blackwhitelist_check_hostname(const char *host_addr, size_t host_len) {
    char current_host[HOST_MAXLEN + 1];
    char *tokenized_host = NULL;

    if (host_len > HOST_MAXLEN) return FALSE;
    if (host_addr && host_len) {
        memcpy(current_host, host_addr, host_len);
        current_host[host_len] = '\0';
    }

    if (check_get_hostname(current_host))
            return TRUE;

    tokenized_host = strchr(current_host, '.');
    while (tokenized_host != NULL && tokenized_host < (current_host + HOST_MAXLEN)) {
        if (check_get_hostname(tokenized_host + 1))
            return TRUE;
        tokenized_host = strchr(tokenized_host + 1, '.');
    }

    debug("____blackwhitelist_check_hostname FALSE: host %s\n", current_host);
    return FALSE;
}
