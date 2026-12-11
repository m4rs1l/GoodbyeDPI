/*
 * Every first-party header must be includable twice in one
 * translation unit (include guards). windows.h comes first because
 * several headers reference Windows types without including it.
 * Build and run on any platform with a C compiler:
 *   gcc -I src tests/test_headers.c
 */
#include <stddef.h>
#include <windows.h>
#include <windivert.h>
#include "blackwhitelist.h"
#include "blackwhitelist.h"
#include "dnsredir.h"
#include "dnsredir.h"
#include "fakepackets.h"
#include "fakepackets.h"
#include "goodbyedpi.h"
#include "goodbyedpi.h"
#include "service.h"
#include "service.h"
#include "ttltrack.h"
#include "ttltrack.h"
#include "profile.h"
#include "profile.h"
#include "instance.h"
#include "instance.h"
#include "doctor.h"
#include "doctor.h"
#include "utils/repl_str.h"
#include "utils/repl_str.h"

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    return 0;
}
