/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BAWERTL_PROBE_CORE_H
#define BAWERTL_PROBE_CORE_H
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#define BGH_TITLE "PPSA93339"
#define BGH_PROBE_VERSION "0.1.0"
static inline int target_title(const char id[10]) {
    return memcmp(id,BGH_TITLE,9)==0 && id[9]=='\0';
}
static inline int record_ok(size_t remaining, size_t record, size_t required) {
    return required>0 && record>=required && record<=remaining;
}
static inline const char *image_kind(const unsigned char *h, size_t n) {
    if(n>=20 && h[0]==0x7f && h[1]=='E' && h[2]=='L' && h[3]=='F') {
        if(h[4]==2 && h[5]==1 && h[18]==62 && h[19]==0) return "ELF64 little-endian x86-64";
        return "ELF (other or unknown architecture)";
    }
    if(n>=4 && h[0]==0x4f && h[1]==0x15 && h[2]==0x3d && h[3]==0x1d) return "SELF-like magic (not decrypted)";
    return "Unknown/truncated header";
}
#endif
