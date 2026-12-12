/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.2.7 Etappe 3: local RIGHT+R3 menu-open event and full ELF action IDs.
 * No arbitrary buttons, credentials, game addresses or arbitrary commands are sent.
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
    memcpy(p,"BGH023C1",8);
    for(unsigned i=0;i<8;i++)p[8+i]=(unsigned char)(ms>>(8*i));
}
static inline int bgh_event_valid(const unsigned char *p,size_t n,uint64_t now,uint64_t since){
    if(n!=BGH_EVENT_SIZE||memcmp(p,"BGH023C1",8)!=0)return 0;
    uint64_t ts=0;for(unsigned i=0;i<8;i++)ts|=(uint64_t)p[8+i]<<(8*i);
    return ts>=since&&ts<=now&&now-ts<=BGH_EVENT_AGE_MS;
}
/* Monotonic sender timestamp and target-session token (zero = inactive).
 * Local lifecycle metadata only, never a game command. */
static inline void bgh_status_encode(unsigned char *p,uint64_t ms,uint64_t session){
    memcpy(p,"BGH023S1",8);
    for(unsigned i=0;i<8;i++){p[8+i]=(unsigned char)(ms>>(8*i));p[16+i]=(unsigned char)(session>>(8*i));}
}
struct bgh_status { uint64_t stamp,session; unsigned seen; };
static inline int bgh_status_accept(struct bgh_status *s,const unsigned char *p,size_t n,uint64_t now){
    if(n!=BGH_STATUS_SIZE||memcmp(p,"BGH023S1",8)!=0)return 0;
    uint64_t ts=0,id=0;for(unsigned i=0;i<8;i++){ts|=(uint64_t)p[8+i]<<(8*i);id|=(uint64_t)p[16+i]<<(8*i);}
    if(ts>now||now-ts>BGH_STATUS_MAX_AGE_MS||(s->seen&&ts<=s->stamp))return 0;
    s->stamp=ts;s->session=id;s->seen=1;return 1;
}
static inline uint64_t bgh_status_live(const struct bgh_status *s,uint64_t now){
    return s->seen&&now>=s->stamp&&now-s->stamp<=BGH_STATUS_MAX_AGE_MS?s->session:0;
}
/* Fixed, local action IDs. No address, value, PID or native call in packet. */
#define BGH_ACTION_SIZE 32u
#define BGH_ACTION_COUNT 16u
enum bgh_cheat_id {
    BGH_HEALTH=1,
    BGH_MAGIC=2,
    BGH_BOMBS=3,
    BGH_EASY=4,
    BGH_AGE=5,
    BGH_ARROWS=6,
    BGH_SEEDS=7,
    BGH_RUPEES=8,
    BGH_FALL=9,
    BGH_DIVE=10,
    BGH_DEPTH=11,
    BGH_JUMP=12,
    BGH_SPEED=13,
    BGH_NOCLIP=14,
    BGH_OHK=15,
    BGH_DMG_MULT=16
};
static inline unsigned bgh_action_id(unsigned category,unsigned row){
    if(category==0){
        if(row==0)return BGH_HEALTH;
        if(row==1)return BGH_MAGIC;
        if(row==2)return BGH_FALL;
        if(row==3)return BGH_DIVE;
        if(row==4)return BGH_DEPTH;
        if(row==5)return BGH_JUMP;
        if(row==6)return BGH_SPEED;
        if(row==7)return BGH_NOCLIP;
    }
    if(category==1){
        if(row==0)return BGH_RUPEES;
        if(row==1)return BGH_BOMBS;
        if(row==2)return BGH_ARROWS;
        if(row==3)return BGH_SEEDS;
        if(row==6)return BGH_OHK;
        if(row==7)return BGH_DMG_MULT;
    }
    if(category==3&&row==0)return BGH_AGE;
    if(category==4&&row==0)return BGH_EASY;
    return 0;
}
static inline void bgh_action_encode(unsigned char *p,uint64_t now,uint64_t session,unsigned id){
    memset(p,0,BGH_ACTION_SIZE);memcpy(p,"BGH023A1",8);
    for(unsigned i=0;i<8;i++){p[8+i]=(unsigned char)(now>>(8*i));p[16+i]=(unsigned char)(session>>(8*i));}
    p[24]=(unsigned char)id;
}
static inline unsigned bgh_action_accept(const unsigned char *p,size_t n,uint64_t now,uint64_t session,uint64_t *last){
    if(n!=BGH_ACTION_SIZE||memcmp(p,"BGH023A1",8)||!session)return 0;
    uint64_t ts=0,s=0;for(unsigned i=0;i<8;i++){ts|=(uint64_t)p[8+i]<<(8*i);s|=(uint64_t)p[16+i]<<(8*i);}
    if(s!=session||ts<session||ts>now||now-ts>BGH_EVENT_AGE_MS||ts<=*last)return 0;
    for(unsigned i=25;i<BGH_ACTION_SIZE;i++)if(p[i])return 0;
    if(!p[24]||p[24]>BGH_ACTION_COUNT)return 0;
    *last=ts;return p[24];
}
#endif
