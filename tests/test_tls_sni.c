/*
 * Unit tests for src/utils/tls_sni.c.
 * Build and run on any platform:
 *   gcc -std=c99 -Wall -Wextra -I src tests/test_tls_sni.c src/utils/tls_sni.c
 */
#include <stdio.h>
#include <string.h>
#include "utils/tls_sni.h"

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL: %s\n", msg); } \
} while (0)

static unsigned char buf[8192];
static unsigned int n;

static void put8(unsigned int v) { buf[n++] = (unsigned char)v; }
static void put16(unsigned int v) { put8(v >> 8); put8(v); }
static void put24(unsigned int v) { put8(v >> 16); put8(v >> 8); put8(v); }
static void put_bytes(const unsigned char *b, unsigned int len)
{
    memcpy(buf + n, b, len);
    n += len;
}
static void patch16(unsigned int at, unsigned int v)
{
    buf[at] = (unsigned char)(v >> 8);
    buf[at + 1] = (unsigned char)v;
}
static void patch24(unsigned int at, unsigned int v)
{
    buf[at] = (unsigned char)(v >> 16);
    buf[at + 1] = (unsigned char)(v >> 8);
    buf[at + 2] = (unsigned char)v;
}

static void add_sniext(const char *host)
{
    unsigned int hlen = (unsigned int)strlen(host);
    put16(0x0000);
    put16(2u + 3u + hlen);   /* ext value: list length field + entry */
    put16(3u + hlen);        /* server_name_list length: one entry */
    put8(0);                 /* name_type: host_name */
    put16(hlen);
    put_bytes((const unsigned char *)host, hlen);
}

static void add_filler(unsigned int type, unsigned int len)
{
    unsigned int i;
    put16(type);
    put16(len);
    for (i = 0; i < len; i++)
        put8(i & 0xFF);
}

/*
 * Build a ClientHello for host. A filler extension of filler_len
 * bytes (type filler_type) goes before the server_name extension
 * when filler_first is set, after it otherwise.
 */
static unsigned int build_hello(const char *host, unsigned int filler_type,
                                unsigned int filler_len, int filler_first)
{
    unsigned int ext_len_at, ext_start, i;

    n = 0;
    put8(0x16); put16(0x0301); put16(0);       /* record header */
    put8(0x01); put24(0);                      /* handshake header */
    put16(0x0303);                             /* client version */
    for (i = 0; i < 32; i++) put8(0xAA);       /* random */
    put8(0);                                   /* session id length */
    put16(2); put16(0x1301);                   /* cipher suites */
    put8(1); put8(0);                          /* compression methods */

    ext_len_at = n;
    put16(0);                                  /* extensions length placeholder */
    ext_start = n;

    if (filler_first)
        add_filler(filler_type, filler_len);
    add_sniext(host);
    if (!filler_first)
        add_filler(filler_type, filler_len);

    patch16(ext_len_at, n - ext_start);
    patch24(6, n - 9u);                        /* handshake length */
    patch16(3, n - 5u);                        /* record length */
    return n;
}

static int extract_and_compare(const unsigned char *data, unsigned int len,
                               const char *expect)
{
    const unsigned char *name = NULL;
    unsigned int name_len = 0;

    if (!expect)
        return tls_extract_sni(data, len, &name, &name_len) == 0;
    if (!tls_extract_sni(data, len, &name, &name_len))
        return 0;
    return name_len == strlen(expect) &&
           memcmp(name, expect, name_len) == 0;
}

int main(void)
{
    unsigned int len;

    len = build_hello("discord.com", 0x002b, 3, 1);
    CHECK(extract_and_compare(buf, len, "discord.com"), "simple, filler before sniext");

    len = build_hello("gateway.discord.gg", 0x0033, 2000, 1);
    CHECK(extract_and_compare(buf, len, "gateway.discord.gg"),
          "large key_share (2000b) before sniext");

    len = build_hello("updates.discord.com", 0xfe0d, 500, 1);
    CHECK(extract_and_compare(buf, len, "updates.discord.com"),
          "ECH-like extension before sniext");

    len = build_hello("example.com", 0x000b, 2, 0);
    CHECK(extract_and_compare(buf, len, "example.com"), "filler after sniext");

    len = build_hello("bad_host.example", 0x002b, 3, 1);
    CHECK(extract_and_compare(buf, len, NULL), "underscore hostname rejected");

    len = build_hello("discord.com", 0x002b, 3, 1);
    CHECK(extract_and_compare(buf, len - 5u, NULL), "truncated record rejected");

    buf[0] = 0x17;
    CHECK(extract_and_compare(buf, len, NULL), "non-handshake record rejected");
    buf[0] = 0x16;

    CHECK(tls_extract_sni(buf, 0, NULL, NULL) == 0, "NULL args tolerated");

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
