/*
 * Named circumvention profiles for GoodbyeDPI.
 * See profile.h for the contract.
 */
#include <string.h>
#include "profile.h"

int profile_parse(const char *name)
{
    if (!name)
        return PROFILE_NONE;
    if (strcmp(name, "safe") == 0)
        return PROFILE_SAFE;
    if (strcmp(name, "balanced") == 0)
        return PROFILE_BALANCED;
    if (strcmp(name, "aggressive") == 0)
        return PROFILE_AGGRESSIVE;
    return PROFILE_NONE;
}

const char *profile_name(int profile)
{
    switch (profile) {
    case PROFILE_SAFE:
        return "safe";
    case PROFILE_BALANCED:
        return "balanced";
    case PROFILE_AGGRESSIVE:
        return "aggressive";
    default:
        return "custom";
    }
}

static void apply_fragment_fake(profile_flags_t *f, int wrong_seq)
{
    f->do_fragment_http = 1;
    f->do_fragment_https = 1;
    f->do_fragment_http_persistent = 1;
    f->do_fragment_http_persistent_nowait = 1;
    f->do_native_frag = 1;
    f->do_reverse_frag = 1;
    f->do_fake_packet = 1;
    f->do_wrong_chksum = 1;
    if (wrong_seq)
        f->do_wrong_seq = 1;
    if (!f->max_payload_size)
        f->max_payload_size = 1200;
}

static void f_safe(profile_flags_t *f, int do_blacklist)
{
    f->do_passivedpi = 1;
    f->do_host = 1;
    f->do_host_removespace = 1;
    if (do_blacklist) {
        /* Fragmentation and fake packets apply to listed hosts only.
         * Wrong SEQ is deliberately not enabled: some servers accept
         * the resulting traffic and break game connections. */
        apply_fragment_fake(f, 0);
    }
}

void profile_apply(int profile, int do_blacklist, profile_flags_t *flags)
{
    if (!flags)
        return;

    switch (profile) {
    case PROFILE_SAFE:
        f_safe(flags, do_blacklist);
        break;
    case PROFILE_BALANCED:
        apply_fragment_fake(flags, 1);
        break;
    case PROFILE_AGGRESSIVE:
        apply_fragment_fake(flags, 1);
        flags->do_block_quic = 1;
        break;
    default:
        break;
    }
}
