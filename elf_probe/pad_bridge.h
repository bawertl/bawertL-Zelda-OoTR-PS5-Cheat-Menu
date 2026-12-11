/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.6: local, diagnostic-only RIGHT+R3 menu-open event.
 * No arbitrary buttons, credentials, game addresses or commands are sent.
 */
#ifndef BGH_PAD_BRIDGE_H
#define BGH_PAD_BRIDGE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define BGH_BRIDGE_PORT 39143u
#define BGH_OVERLAY_PORT 39028u
#define BGH_EVENT_SIZE 16u
#define BGH_EVENT_AGE_MS 1500u
#define BGH_MENU_CHORD 0x24u
struct bgh_chord { unsigned armed; };
static inline int bgh_chord_step(struct bgh_chord *s,int connected,uint32_t buttons){
    if(!connected){s->armed=0;return 0;}
    if((buttons&BGH_MENU_CHORD)==0){s->armed=1;return 0;}
    if((buttons&BGH_MENU_CHORD)==BGH_MENU_CHORD&&s->armed){s->armed=0;return 1;}
    return 0;
}
static inline void bgh_event_encode(unsigned char *p,uint64_t ms){
    memcpy(p,"BGH016C1",8);
    for(unsigned i=0;i<8;i++)p[8+i]=(unsigned char)(ms>>(8*i));
}
static inline int bgh_event_valid(const unsigned char *p,size_t n,uint64_t now,uint64_t since){
    if(n!=BGH_EVENT_SIZE||memcmp(p,"BGH016C1",8)!=0)return 0;
    uint64_t ts=0;for(unsigned i=0;i<8;i++)ts|=(uint64_t)p[8+i]<<(8*i);
    return ts>=since&&ts<=now&&now-ts<=BGH_EVENT_AGE_MS;
}
#endif
