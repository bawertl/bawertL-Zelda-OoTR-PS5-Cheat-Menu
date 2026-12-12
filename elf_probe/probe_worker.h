/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BGH_PROBE_WORKER_H
#define BGH_PROBE_WORKER_H
#ifdef __cplusplus
extern "C" {
#endif
/* Call once, then from the same resident controller loop. No internal sleep,
 * no second process or thread. Verbose observer stops after 120 seconds; target watchdog stays resident. */
/* Reserve the persistent watcher UDP source before any upstream work.
 * Return zero if another instance owns the port or binding fails. */
int bgh_probe_claim(void);
void bgh_probe_start(void);
void bgh_probe_tick(void);
#ifdef __cplusplus
}
#endif
#endif
