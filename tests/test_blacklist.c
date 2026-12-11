/*
 * Unit tests for src/blackwhitelist.c domain matching.
 *
 * On Windows (MinGW) build with src/utils/getline.c:
 *   gcc -I src tests/test_blacklist.c src/blackwhitelist.c src/utils/getline.c
 * On Linux build with the system getline:
 *   gcc -DHAVE_GETLINE=1 -DHAVE_GETDELIM=1 -I src \
 *       tests/test_blacklist.c src/blackwhitelist.c
 */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>
#include "blackwhitelist.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

static int failures = 0;
static int checks = 0;

#define CHECK_HOST(host, len, expect, msg) do { \
    int got; \
    checks++; \
    got = blackwhitelist_check_hostname((host), (len)); \
    if (!!got != !!(expect)) { \
        failures++; \
        printf("FAIL: %s (host=%.*s got=%d want=%d)\n", \
               msg, (int)(len), (host), got, !!(expect)); \
    } \
} while (0)

int main(void)
{
    const char *file = "test_hosts_fixture.txt";
    FILE *fp = fopen(file, "w");
    const char *buf = "www.example.comXYZ";

    if (!fp) {
        printf("FAIL: cannot create fixture file\n");
        return 1;
    }
    fputs("example.com\nsecond.org\n", fp);
    fclose(fp);

    checks++;
    if (!blackwhitelist_load_list(file)) {
        failures++;
        printf("FAIL: blacklist file loads\n");
        remove(file);
        return 1;
    }
    remove(file);

    CHECK_HOST("example.com", 11, TRUE, "exact match");
    CHECK_HOST("www.example.com", 15, TRUE, "subdomain matches parent entry");
    CHECK_HOST("a.b.example.com", 15, TRUE, "deep subdomain matches");
    CHECK_HOST("second.org", 10, TRUE, "second entry exact");
    CHECK_HOST("www.second.org", 14, TRUE, "second entry subdomain");
    CHECK_HOST("badexample.com", 14, FALSE, "suffix without dot boundary rejected");
    CHECK_HOST("example.com.evil.com", 18, FALSE, "entry as infix rejected");
    CHECK_HOST("example.org", 11, FALSE, "different TLD rejected");
    CHECK_HOST("unrelated.net", 13, FALSE, "unlisted host rejected");
    /* Current behavior is case sensitive (hash lookup on raw bytes).
     * extract_sni() only yields lowercase hosts extracted from TLS,
     * HTTP Host values keep their original case. */
    CHECK_HOST("EXAMPLE.COM", 11, FALSE, "case sensitive (current behavior)");
    /* Length-delimited input that is not NUL terminated. */
    CHECK_HOST(buf, 15, TRUE, "explicit length without terminator");

    checks++;
    if (blackwhitelist_load_list("no_such_file_9f3b.txt")) {
        failures++;
        printf("FAIL: missing blacklist file must fail to load\n");
    }

    /* Hot reload: rewrite the fixture, bump its mtime into the
     * future, and verify the tracked list is refreshed. */
    {
        struct stat st;
        struct utimbuf tb;
        FILE *fp2 = fopen(file, "w");
        checks++;
        if (!fp2) {
            failures++;
            printf("FAIL: cannot rewrite fixture file\n");
        } else {
            fputs("reloaded.org\n", fp2);
            fclose(fp2);
            if (stat(file, &st) == 0) {
                tb.actime = st.st_atime;
                tb.modtime = st.st_mtime + 10;
                utime(file, &tb);
            }
            checks++;
            if (!blackwhitelist_reload_changed()) {
                failures++;
                printf("FAIL: reload detects mtime change\n");
            }
            CHECK_HOST("reloaded.org", 12, TRUE, "reloaded host matches");
            CHECK_HOST("example.com", 11, FALSE, "removed host no longer matches");
            checks++;
            if (blackwhitelist_reload_changed()) {
                failures++;
                printf("FAIL: no-change reload is a no-op\n");
            }
        }
        remove(file);
    }

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
