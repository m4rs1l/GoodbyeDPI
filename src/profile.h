/*
 * Named circumvention profiles for GoodbyeDPI.
 *
 * A profile is a preset bundle of circumvention flags. Applying a
 * profile only ever turns options on (or sets max_payload_size when it
 * is still zero), so explicit command line flags given by the user keep
 * working regardless of argument order.
 */

#ifndef PROFILE_H
#define PROFILE_H

enum profile_id {
    PROFILE_NONE = 0,
    PROFILE_SAFE,
    PROFILE_BALANCED,
    PROFILE_AGGRESSIVE
};

typedef struct profile_flags {
    int do_passivedpi;
    int do_host;
    int do_host_removespace;
    int do_fragment_http;
    int do_fragment_http_persistent;
    int do_fragment_http_persistent_nowait;
    int do_fragment_https;
    int do_fake_packet;
    int do_wrong_chksum;
    int do_wrong_seq;
    int do_block_quic;
    int do_native_frag;
    int do_reverse_frag;
    unsigned short max_payload_size;
} profile_flags_t;

/* Parse a profile name. Returns PROFILE_NONE for unknown names. */
int profile_parse(const char *name);

/* Human readable profile name for summaries and help screens. */
const char *profile_name(int profile);

/*
 * Apply a profile to a flag set. do_blacklist changes the safe profile:
 * without a blacklist the safe profile enables only passive DPI
 * blocking and Host header rewriting, which cannot break unrelated
 * traffic. With a blacklist it additionally enables fragmentation and
 * wrong-checksum fake packets for the listed hosts only.
 */
void profile_apply(int profile, int do_blacklist, profile_flags_t *flags);

#endif
