/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.9: local, diagnostic-only RIGHT+R3 menu-open event.
 * No arbitrary buttons, credentials, game addresses or commands are sent.
 */
#ifndef BGH_PAD_BRIDGE_H
#define BGH_PAD_BRIDGE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define BGH_BRIDGE_PORT 39143u
#define BGH_OVERLAY_PORT 39028u
#define BGH_STATUS_PORT 39144u
#define BGH_STATUS_SOURCE_PORT 39145u
#define BGH_STATUS_SIZE 24u
#define BGH_STATUS_MAX_AGE_MS 3000u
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
    memcpy(p,"BGH019C1",8);
    for(unsigned i=0;i<8;i++)p[8+i]=(unsigned char)(ms>>(8*i));
}
static inline int bgh_event_valid(const unsigned char *p,size_t n,uint64_t now,uint64_t since){
    if(n!=BGH_EVENT_SIZE||memcmp(p,"BGH019C1",8)!=0)return 0;
    uint64_t ts=0;for(unsigned i=0;i<8;i++)ts|=(uint64_t)p[8+i]<<(8*i);
    return ts>=since&&ts<=now&&now-ts<=BGH_EVENT_AGE_MS;
}
/* Monotonic sender timestamp and target-session token (zero = inactive).
 * Local lifecycle metadata only, never a game command. */
static inline void bgh_status_encode(unsigned char *p,uint64_t ms,uint64_t session){
    memcpy(p,"BGH019S1",8);
    for(unsigned i=0;i<8;i++){p[8+i]=(unsigned char)(ms>>(8*i));p[16+i]=(unsigned char)(session>>(8*i));}
}
struct bgh_status { uint64_t stamp,session; unsigned seen; };
static inline int bgh_status_accept(struct bgh_status *s,const unsigned char *p,size_t n,uint64_t now){
    if(n!=BGH_STATUS_SIZE||memcmp(p,"BGH019S1",8)!=0)return 0;
    uint64_t ts=0,id=0;for(unsigned i=0;i<8;i++){ts|=(uint64_t)p[8+i]<<(8*i);id|=(uint64_t)p[16+i]<<(8*i);}
    if(ts>now||now-ts>BGH_STATUS_MAX_AGE_MS||(s->seen&&ts<=s->stamp))return 0;
    s->stamp=ts;s->session=id;s->seen=1;return 1;
}
static inline uint64_t bgh_status_live(const struct bgh_status *s,uint64_t now){
    return s->seen&&now>=s->stamp&&now-s->stamp<=BGH_STATUS_MAX_AGE_MS?s->session:0;
}
#endif
