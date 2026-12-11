#ifndef SERVICE_H
#define SERVICE_H

int service_register(int argc, char *argv[]);
void service_main(int argc, char *argv[]);
DWORD WINAPI service_controlhandler_ex(DWORD control, DWORD event_type, LPVOID event_data, LPVOID context);
/* Called by main once packet filters are active. No-op when the
 * process is not running as a service. */
void service_notify_running(void);
#endif /* SERVICE_H */
