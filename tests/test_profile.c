/*
 * Unit tests for src/profile.c (pure logic, no Windows APIs).
 * Build and run on any platform:
 *   gcc -std=c99 -Wall -Wextra -I src tests/test_profile.c src/profile.c
 */
#include <stdio.h>
#include <string.h>
#include "profile.h"

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { \
        failures++; \
        printf("FAIL: %s\n", msg); \
    } \
} while (0)

static profile_flags_t zero_flags(void)
{
    profile_flags_t f;
    memset(&f, 0, sizeof(f));
    return f;
}

int main(void)
{
    profile_flags_t f;

    CHECK(profile_parse("safe") == PROFILE_SAFE, "parse safe");
    CHECK(profile_parse("balanced") == PROFILE_BALANCED, "parse balanced");
    CHECK(profile_parse("aggressive") == PROFILE_AGGRESSIVE, "parse aggressive");
    CHECK(profile_parse("Safe") == PROFILE_NONE, "parse is case sensitive");
    CHECK(profile_parse("") == PROFILE_NONE, "parse empty");
    CHECK(profile_parse(NULL) == PROFILE_NONE, "parse NULL");

    /* Safe without a blacklist: passive blocking and Host rewriting
     * only. Nothing that touches unrelated traffic is enabled. */
    f = zero_flags();
    profile_apply(PROFILE_SAFE, 0, &f);
    CHECK(f.do_passivedpi == 1, "safe no-blacklist: passive on");
    CHECK(f.do_host == 1, "safe no-blacklist: host on");
    CHECK(f.do_host_removespace == 1, "safe no-blacklist: removespace on");
    CHECK(f.do_fragment_http == 0, "safe no-blacklist: no http frag");
    CHECK(f.do_fragment_https == 0, "safe no-blacklist: no https frag");
    CHECK(f.do_fake_packet == 0, "safe no-blacklist: no fake");
    CHECK(f.do_wrong_seq == 0, "safe no-blacklist: no wrong-seq");
    CHECK(f.do_block_quic == 0, "safe no-blacklist: no quic block");
    CHECK(f.max_payload_size == 0, "safe no-blacklist: no max payload");

    /* Safe with a blacklist: fragmentation and wrong-checksum fake
     * packets for listed hosts, but never wrong-seq. */
    f = zero_flags();
    profile_apply(PROFILE_SAFE, 1, &f);
    CHECK(f.do_passivedpi == 1, "safe blacklist: passive on");
    CHECK(f.do_fragment_http == 1, "safe blacklist: http frag on");
    CHECK(f.do_fragment_https == 1, "safe blacklist: https frag on");
    CHECK(f.do_native_frag == 1, "safe blacklist: native frag on");
    CHECK(f.do_reverse_frag == 1, "safe blacklist: reverse frag on");
    CHECK(f.do_fragment_http_persistent == 1, "safe blacklist: persistent on");
    CHECK(f.do_fake_packet == 1, "safe blacklist: fake on");
    CHECK(f.do_wrong_chksum == 1, "safe blacklist: wrong-chksum on");
    CHECK(f.do_wrong_seq == 0, "safe blacklist: wrong-seq stays off");
    CHECK(f.do_block_quic == 0, "safe blacklist: quic block stays off");
    CHECK(f.max_payload_size == 1200, "safe blacklist: max payload 1200");

    /* Profiles only add options; an explicit user flag survives. */
    f = zero_flags();
    f.do_wrong_seq = 1;
    f.do_block_quic = 1;
    profile_apply(PROFILE_SAFE, 1, &f);
    CHECK(f.do_wrong_seq == 1, "safe keeps explicit wrong-seq");
    CHECK(f.do_block_quic == 1, "safe keeps explicit quic block");

    /* Balanced: fragmentation plus both fake packet kinds, QUIC untouched. */
    f = zero_flags();
    profile_apply(PROFILE_BALANCED, 0, &f);
    CHECK(f.do_fragment_http == 1, "balanced: http frag on");
    CHECK(f.do_fragment_https == 1, "balanced: https frag on");
    CHECK(f.do_fake_packet == 1, "balanced: fake on");
    CHECK(f.do_wrong_chksum == 1, "balanced: wrong-chksum on");
    CHECK(f.do_wrong_seq == 1, "balanced: wrong-seq on");
    CHECK(f.do_block_quic == 0, "balanced: quic untouched");
    CHECK(f.max_payload_size == 1200, "balanced: max payload 1200");

    /* Balanced does not overwrite a user supplied max payload. */
    f = zero_flags();
    f.max_payload_size = 500;
    profile_apply(PROFILE_BALANCED, 0, &f);
    CHECK(f.max_payload_size == 500, "balanced keeps explicit max payload");

    /* Aggressive is balanced plus QUIC blocking (the old -9 default). */
    f = zero_flags();
    profile_apply(PROFILE_AGGRESSIVE, 0, &f);
    CHECK(f.do_wrong_seq == 1, "aggressive: wrong-seq on");
    CHECK(f.do_wrong_chksum == 1, "aggressive: wrong-chksum on");
    CHECK(f.do_block_quic == 1, "aggressive: quic block on");

    /* PROFILE_NONE changes nothing. */
    f = zero_flags();
    profile_apply(PROFILE_NONE, 1, &f);
    CHECK(f.do_passivedpi == 0 && f.do_fragment_http == 0 &&
          f.do_fake_packet == 0 && f.max_payload_size == 0,
          "none: unchanged");

    profile_apply(PROFILE_SAFE, 0, NULL);
    CHECK(1, "NULL flags tolerated");

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
