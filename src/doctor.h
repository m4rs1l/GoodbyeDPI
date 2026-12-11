/*
 * System checks (--doctor) and driver unload (--unload-driver).
 *
 * doctor_run() only reads system state: files next to the executable,
 * service states, registry flags. It changes nothing and never loads
 * the WinDivert driver, so it is safe to run for diagnosis.
 *
 * driver_unload() is the separate, explicit step: it stops and deletes
 * the WinDivert and WinDivert1.4 driver services. Nothing calls it
 * except a direct user request on the command line.
 */

#ifndef DOCTOR_H
#define DOCTOR_H

/* Returns 0 when no critical problem was found, 1 otherwise. */
int doctor_run(const char *instance_name);

/* Returns 0 when both driver services are gone or were removed. */
int driver_unload(const char *instance_name);

#endif
