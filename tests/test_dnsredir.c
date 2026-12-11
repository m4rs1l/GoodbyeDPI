/*
 * Unit tests for src/dnsredir.c packet classification and
 * connection tracking idempotence. MinGW/Windows build:
 *   gcc -I src tests/test_dnsredir.c src/dnsredir.c -lws2_32
 */
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "dnsredir.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL: %s\n", msg); } \
} while (0)

/* Minimal DNS query: id, flags=RD, qdcount=1/0, an/ns/ar=0, question. */
static void make_dns_query(unsigned char *pkt, unsigned int qdcount)
{
    memset(pkt, 0, 64);
    pkt[0] = 0x12; pkt[1] = 0x34;          /* id */
    pkt[2] = 0x01; pkt[3] = 0x00;          /* flags: RD */
    pkt[4] = (unsigned char)(qdcount >> 8);
    pkt[5] = (unsigned char)qdcount;
    /* bytes 6..11 counts stay zero; question name at 12 */
    pkt[12] = 7;
    memcpy(pkt + 13, "discord", 7);
    pkt[20] = 3;
    memcpy(pkt + 21, "com", 3);
    pkt[24] = 0;
    pkt[25] = 0; pkt[26] = 1;              /* qtype A */
    pkt[27] = 0; pkt[28] = 1;              /* qclass IN */
}

int main(void)
{
    unsigned char pkt[64];
    uint32_t srcip[4] = {0xC0A80102u, 0, 0, 0};
    uint32_t dstip[4] = {0x01010101u, 0, 0, 0};
    uint16_t srcport = htons(54321);
    uint16_t dstport = htons(53);
    conntrack_info_t conn;

    make_dns_query(pkt, 1);
    CHECK(dns_is_dns_packet((const char *)pkt, 29, 1) == TRUE,
          "well-formed query classified as DNS");
    CHECK(dns_handle_outgoing(srcip, srcport, dstip, dstport,
                              (const char *)pkt, 29, 0) == TRUE,
          "first outgoing query tracked");

    /* Retransmitted query with the same srcport must not be dropped:
     * upstream returned FALSE here and the caller dropped the packet. */
    CHECK(dns_handle_outgoing(srcip, srcport, dstip, dstport,
                              (const char *)pkt, 29, 0) == TRUE,
          "retransmitted query is idempotent, not dropped");

    make_dns_query(pkt, 2);
    CHECK(dns_is_dns_packet((const char *)pkt, 29, 1) == FALSE,
          "qdcount != 1 is not classified as a DNS query");

    memset(pkt, 0x5A, sizeof(pkt));
    CHECK(dns_is_dns_packet((const char *)pkt, 29, 1) == FALSE,
          "random payload to port 53 is not DNS");

    /* A response for the tracked query resolves the conntrack entry.
     * Note the call-site convention in goodbyedpi.c: for incoming
     * packets the destination ip/port (the original client) are
     * passed, matching the key built from the outgoing query. */
    make_dns_query(pkt, 1);
    pkt[2] = 0x81; pkt[3] = 0x80;          /* QR=1, RD, RA */
    pkt[6] = 0; pkt[7] = 1;                /* ANCOUNT=1 */
    memset(&conn, 0, sizeof(conn));
    CHECK(dns_handle_incoming(srcip, srcport, (const char *)pkt, 29,
                              &conn, 0) == TRUE,
          "response matched to tracked query");
    CHECK(conn.dstport == dstport && conn.srcport == srcport,
          "conntrack ports swapped correctly");

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
