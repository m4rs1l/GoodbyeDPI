/*
 * System checks (--doctor) and driver unload (--unload-driver).
 * See doctor.h for the contract.
 */
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <stdio.h>
#include <string.h>
#include <winsock2.h>
#include <iphlpapi.h>
#include <windows.h>
#include <winsvc.h>
#include <ws2tcpip.h>
#include "doctor.h"
#include "instance.h"

static int failures = 0;

static void report(const char *level, const char *what, const char *detail)
{
    printf("[%-4s] %s", level, what);
    if (detail && detail[0])
        printf(": %s", detail);
    printf("\n");
    if (strcmp(level, "FAIL") == 0)
        failures++;
}


static const char *service_state_name(DWORD state)
{
    switch (state) {
    case SERVICE_STOPPED:
        return "STOPPED";
    case SERVICE_START_PENDING:
        return "START_PENDING";
    case SERVICE_STOP_PENDING:
        return "STOP_PENDING";
    case SERVICE_RUNNING:
        return "RUNNING";
    case SERVICE_CONTINUE_PENDING:
        return "CONTINUE_PENDING";
    case SERVICE_PAUSE_PENDING:
        return "PAUSE_PENDING";
    case SERVICE_PAUSED:
        return "PAUSED";
    default:
        return "UNKNOWN";
    }
}

static const char *service_start_name(DWORD start_type)
{
    switch (start_type) {
    case SERVICE_BOOT_START:
        return "boot";
    case SERVICE_SYSTEM_START:
        return "system";
    case SERVICE_AUTO_START:
        return "auto";
    case SERVICE_DEMAND_START:
        return "demand";
    case SERVICE_DISABLED:
        return "disabled";
    default:
        return "unknown";
    }
}

static int file_exists(const char *path)
{
    DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

/* Directory of the running executable, without trailing backslash. */
static void exe_directory(char *out, size_t out_size)
{
    char path[MAX_PATH];
    char *slash;
    DWORD len = GetModuleFileNameA(NULL, path, sizeof(path));

    if (len == 0 || len >= sizeof(path)) {
        snprintf(out, out_size, ".");
        return;
    }
    slash = strrchr(path, '\\');
    if (!slash) {
        snprintf(out, out_size, ".");
        return;
    }
    *slash = '\0';
    snprintf(out, out_size, "%s", path);
}

static void check_bundle_files(const char *dir)
{
    char path[MAX_PATH];
    const char *sys_name =
        (sizeof(void *) == 8) ? "WinDivert64.sys" : "WinDivert32.sys";
    const char *other_sys_name =
        (sizeof(void *) == 8) ? "WinDivert32.sys" : "WinDivert64.sys";

    snprintf(path, sizeof(path), "%s\\WinDivert.dll", dir);
    if (file_exists(path))
        report("OK", "WinDivert.dll next to executable", path);
    else
        report("FAIL", "WinDivert.dll missing next to executable", path);

    snprintf(path, sizeof(path), "%s\\%s", dir, sys_name);
    if (file_exists(path))
        report("OK", "WinDivert driver file", path);
    else
        report("FAIL", "WinDivert driver file missing (the kernel driver "
                       "is loaded from the copy next to WinDivert.dll)",
               path);

    snprintf(path, sizeof(path), "%s\\%s", dir, other_sys_name);
    if (file_exists(path))
        report("INFO", "other-architecture driver file also present", path);
}

static void check_elevation(void)
{
    HANDLE token = NULL;
    TOKEN_ELEVATION elevation;
    DWORD size = 0;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        report("WARN", "could not check elevation", NULL);
        return;
    }
    if (GetTokenInformation(token, TokenElevation, &elevation,
                            sizeof(elevation), &size) &&
        elevation.TokenIsElevated)
        report("OK", "running with administrator privileges", NULL);
    else
        report("FAIL", "not elevated; the program needs administrator "
                       "privileges to load the driver", NULL);
    CloseHandle(token);
}

static void check_service(SC_HANDLE scm, const char *name, int required,
                          const char *missing_note)
{
    SC_HANDLE svc;
    SERVICE_STATUS status;
    char detail[1024];

    svc = OpenServiceA(scm, name, SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    if (!svc) {
        if (GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST) {
            report(required ? "FAIL" : "INFO", name, missing_note);
        } else {
            snprintf(detail, sizeof(detail), "OpenService error %lu",
                     (unsigned long)GetLastError());
            report("WARN", name, detail);
        }
        return;
    }
    memset(&status, 0, sizeof(status));
    if (QueryServiceStatus(svc, &status)) {
        snprintf(detail, sizeof(detail), "%s (win32 exit %lu)",
                 service_state_name(status.dwCurrentState),
                 (unsigned long)status.dwWin32ExitCode);
        report(status.dwWin32ExitCode != 0 && status.dwCurrentState == SERVICE_STOPPED
                   ? "WARN"
                   : "OK",
               name, detail);
    } else {
        snprintf(detail, sizeof(detail), "QueryServiceStatus error %lu",
                 (unsigned long)GetLastError());
        report("WARN", name, detail);
    }
    {
        BYTE buf[2048];
        DWORD needed = 0;
        QUERY_SERVICE_CONFIGA *cfg =
            (QUERY_SERVICE_CONFIGA *)buf;
        if (QueryServiceConfigA(svc, cfg, sizeof(buf), &needed) &&
            cfg->lpBinaryPathName && cfg->lpBinaryPathName[0]) {
            snprintf(detail, sizeof(detail),
                     "start=%s account=%s path: %s",
                     service_start_name(cfg->dwStartType),
                     cfg->lpServiceStartName ? cfg->lpServiceStartName : "?",
                     cfg->lpBinaryPathName);
            report("INFO", name, detail);
        }
    }
    CloseServiceHandle(svc);
}

typedef LONG (WINAPI *pfn_rtl_get_version)(OSVERSIONINFOEXW *);

static void check_os_version(void)
{
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    OSVERSIONINFOEXW info;
    pfn_rtl_get_version get_version = NULL;
    char detail[128];

    memset(&info, 0, sizeof(info));
    info.dwOSVersionInfoSize = sizeof(info);
    if (ntdll)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
        get_version = (pfn_rtl_get_version)GetProcAddress(ntdll, "RtlGetVersion");
#pragma GCC diagnostic pop
    if (get_version && get_version(&info) == 0) {
        snprintf(detail, sizeof(detail), "Windows build %lu.%lu.%lu",
                 (unsigned long)info.dwMajorVersion,
                 (unsigned long)info.dwMinorVersion,
                 (unsigned long)info.dwBuildNumber);
        report("INFO", "operating system", detail);
    } else {
        report("INFO", "operating system", "version unavailable");
    }
}

static int registry_dword(HKEY root, const char *subkey, const char *value,
                          DWORD *out)
{
    HKEY key;
    DWORD type = 0, size = sizeof(DWORD);
    int ok = FALSE;

    if (RegOpenKeyExA(root, subkey, 0, KEY_READ, &key) != ERROR_SUCCESS)
        return FALSE;
    if (RegQueryValueExA(key, value, NULL, &type, (BYTE *)out, &size) ==
            ERROR_SUCCESS &&
        type == REG_DWORD)
        ok = TRUE;
    RegCloseKey(key);
    return ok;
}

static void check_security_flags(void)
{
    DWORD value = 0;

    if (registry_dword(HKEY_LOCAL_MACHINE,
                       "SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State",
                       "UEFISecureBootEnabled", &value)) {
        report(value ? "INFO" : "WARN", "Secure Boot",
               value ? "enabled; only correctly signed drivers load"
                     : "disabled");
    } else {
        report("INFO", "Secure Boot", "state unknown (not a UEFI boot?)");
    }

    if (registry_dword(HKEY_LOCAL_MACHINE,
                       "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
                       "Enabled", &value) &&
        value) {
        report("WARN", "Memory integrity (HVCI) enabled",
               "the Microsoft vulnerable driver blocklist applies; "
               "driver load error 1275 usually comes from this");
    } else {
        report("INFO", "Memory integrity (HVCI)", "not enabled");
    }
}

static void check_dns_servers(void)
{
    IP_ADAPTER_ADDRESSES *addrs = NULL;
    IP_ADAPTER_ADDRESSES *a;
    ULONG size = 0;
    DWORD rc;

    rc = GetAdaptersAddresses(AF_UNSPEC, 0, NULL, NULL, &size);
    if (rc == ERROR_BUFFER_OVERFLOW) {
        addrs = (IP_ADAPTER_ADDRESSES *)malloc(size);
        if (addrs)
            rc = GetAdaptersAddresses(AF_UNSPEC, 0, NULL, addrs, &size);
    }
    if (rc != ERROR_SUCCESS || !addrs) {
        report("INFO", "adapter DNS servers", "could not be enumerated");
        free(addrs);
        return;
    }
    for (a = addrs; a; a = a->Next) {
        IP_ADAPTER_DNS_SERVER_ADDRESS *d;
        char desc[128];
        char list[512];
        size_t off = 0;

        if (!a->FirstDnsServerAddress)
            continue;
        desc[0] = '\0';
        WideCharToMultiByte(CP_ACP, 0, a->Description, -1,
                            desc, sizeof(desc) - 1, NULL, NULL);
        desc[sizeof(desc) - 1] = '\0';
        list[0] = '\0';
        for (d = a->FirstDnsServerAddress; d; d = d->Next) {
            char ip[64];
            struct sockaddr *sa = d->Address.lpSockaddr;
            if (!sa)
                continue;
            if (sa->sa_family == AF_INET) {
                struct sockaddr_in sin4;
                memcpy(&sin4, sa, sizeof(sin4));
                inet_ntop(AF_INET, &sin4.sin_addr, ip, sizeof(ip));
            } else if (sa->sa_family == AF_INET6) {
                struct sockaddr_in6 sin6;
                memcpy(&sin6, sa, sizeof(sin6));
                inet_ntop(AF_INET6, &sin6.sin6_addr, ip, sizeof(ip));
            }
            else
                continue;
            off += (size_t)snprintf(list + off, sizeof(list) - off,
                                     "%s%s", off ? ", " : "", ip);
            if (off >= sizeof(list) - 1)
                break;
        }
        if (list[0])
            report("INFO", desc, list);
    }
    free(addrs);
}

static void check_instance(const char *instance_name)
{
    char clean[INSTANCE_NAME_MAX + 1];
    instance_sanitize_name(instance_name, clean, sizeof(clean));
    if (instance_is_running(clean))
        report("FAIL", "another GoodbyeDPI instance is already running",
               clean);
    else
        report("OK", "no other running instance", clean);
}

int doctor_run(const char *instance_name)
{
    char dir[MAX_PATH];
    SC_HANDLE scm;

    failures = 0;
    printf("GoodbyeDPI --doctor (read-only checks, nothing is changed)\n\n");

    exe_directory(dir, sizeof(dir));
    check_bundle_files(dir);
    check_elevation();
    check_os_version();
    check_security_flags();
    check_dns_servers();
    check_instance(instance_name);

    scm = OpenSCManagerA(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) {
        char detail[128];
        snprintf(detail, sizeof(detail), "OpenSCManager error %lu",
                 (unsigned long)GetLastError());
        report("FAIL", "service manager", detail);
    } else {
        check_service(scm, "BFE", 1, "missing; WinDivert needs it (error 1753)");
        check_service(scm, "WinDivert", 0,
                      "not installed (normal; installs on first filter open)");
        check_service(scm, "WinDivert1.4", 0,
                      "not installed (legacy name from older versions)");
        check_service(scm, "GoodbyeDPI", 0,
                      "not installed (normal for console mode)");
        CloseServiceHandle(scm);
    }

    printf("\n%s\n", failures ? "Doctor found problems, see FAIL lines above."
                              : "Doctor found no critical problems.");
    return failures ? 1 : 0;
}

static int unload_one_driver(SC_HANDLE scm, const char *name)
{
    SC_HANDLE svc;
    SERVICE_STATUS status;
    int waited = 0;

    svc = OpenServiceA(scm, name,
                      SERVICE_STOP | SERVICE_QUERY_STATUS | DELETE);
    if (!svc) {
        if (GetLastError() == ERROR_SERVICE_DOES_NOT_EXIST) {
            printf("%s: not installed, nothing to do.\n", name);
            return 0;
        }
        printf("%s: cannot open service (error %lu). Run as administrator.\n",
               name, (unsigned long)GetLastError());
        return 1;
    }

    memset(&status, 0, sizeof(status));
    if (QueryServiceStatus(svc, &status) &&
        status.dwCurrentState != SERVICE_STOPPED) {
        printf("%s: stopping...\n", name);
        if (!ControlService(svc, SERVICE_CONTROL_STOP, &status) &&
            GetLastError() != ERROR_SERVICE_NOT_ACTIVE) {
            printf("%s: stop failed (error %lu).\n", name,
                   (unsigned long)GetLastError());
        }
        while (waited < 10000) {
            if (!QueryServiceStatus(svc, &status))
                break;
            if (status.dwCurrentState == SERVICE_STOPPED)
                break;
            Sleep(250);
            waited += 250;
        }
    }

    memset(&status, 0, sizeof(status));
    if (QueryServiceStatus(svc, &status) &&
        status.dwCurrentState != SERVICE_STOPPED) {
        printf("%s: still %s after waiting; a running GoodbyeDPI instance "
               "may be holding it open. Close it first.\n",
               name, service_state_name(status.dwCurrentState));
        CloseServiceHandle(svc);
        return 1;
    }

    if (!DeleteService(svc)) {
        DWORD err = GetLastError();
        if (err == ERROR_SERVICE_MARKED_FOR_DELETE) {
            printf("%s: already marked for deletion.\n", name);
            CloseServiceHandle(svc);
            return 0;
        }
        printf("%s: delete failed (error %lu).\n", name,
               (unsigned long)err);
        CloseServiceHandle(svc);
        return 1;
    }
    printf("%s: stopped and deleted.\n", name);
    CloseServiceHandle(svc);
    return 0;
}

int driver_unload(const char *instance_name)
{
    SC_HANDLE scm;
    int rc = 0;

    if (instance_is_running(instance_name)) {
        printf("A GoodbyeDPI instance is still running. Close it (or stop "
               "the GoodbyeDPI service) first, then run --unload-driver "
               "again.\n");
        return 1;
    }

    scm = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!scm) {
        printf("Cannot open service manager with full access (error %lu). "
               "Run as administrator.\n",
               (unsigned long)GetLastError());
        return 1;
    }

    rc |= unload_one_driver(scm, "WinDivert");
    rc |= unload_one_driver(scm, "WinDivert1.4");
    CloseServiceHandle(scm);

    if (rc == 0)
        printf("Driver services removed. Games with kernel anti-cheat can "
               "now start without a loaded WinDivert driver.\n");
    else
        printf("Some driver services could not be removed; see lines above.\n");
    return rc ? 1 : 0;
}
