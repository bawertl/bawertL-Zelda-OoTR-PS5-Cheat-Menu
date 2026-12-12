/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BAWERTL_PROBE_CORE_H
#define BAWERTL_PROBE_CORE_H
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#define BGH_PATH "/data/homebrew/PPSA93339/eboot.bin"
#define BGH_TITLE "PPSA93339"
#define BGH_PROBE_VERSION "0.2.7 Etappe 3"
static inline int target_title(const char *id) {
    return strcmp(id,BGH_TITLE)==0 || strcmp(id,"93339")==0;
}
/* ASCII-only, independent of locale. Names are clues, not identity. */
static inline unsigned char ascii_lower(unsigned char c) {
    return c>='A' && c<='Z' ? (unsigned char)(c+('a'-'A')) : c;
}
static inline int contains_ci(const char *text, const char *needle) {
    if (!*needle) return 1;
    for (;*text;text++) {
        const char *a=text,*b=needle;
        while (*a && *b && ascii_lower((unsigned char)*a)==ascii_lower((unsigned char)*b)) {a++;b++;}
        if (!*b) return 1;
    }
    return 0;
}
enum { MATCH_TITLE=1u, MATCH_PATH=2u, MATCH_FOLDER=4u, MATCH_NAME=8u, MATCH_EBOOT=16u };
static inline unsigned match_flags(const char *id, const char *cmd, const char *path) {
    unsigned f=target_title(id)?MATCH_TITLE:0;
    if(strcmp(path,BGH_PATH)==0) f|=MATCH_PATH;
    if(contains_ci(path,"/PPSA93339/") || contains_ci(cmd,"PPSA93339")) f|=MATCH_FOLDER;
    static const char *const terms[]={"Zelda","Hookshot","Longshot","Oberon","OoTR","Ocarina"};
    for(size_t i=0;i<sizeof terms/sizeof terms[0];i++)
        if(contains_ci(cmd,terms[i])||contains_ci(path,terms[i])) f|=MATCH_NAME;
    const char *base=strrchr(path,'/');base=base?base+1:path;
    if((strlen(base)==9&&contains_ci(base,"eboot.bin")) || (strlen(cmd)==9&&contains_ci(cmd,"eboot.bin"))) f|=MATCH_EBOOT;
    return f;
}
static inline int strong_match(unsigned f) {return (f&(MATCH_TITLE|MATCH_PATH))!=0;}
/* Metadata match only, never proof of a guest build ID. */
static inline int target_candidate(const char *title,const char *cmd,int app_rc,uint32_t app_id) {
    return app_rc==0 && app_id!=0 && target_title(title) && strcmp(cmd,"eboot.bin")==0;
}
/* Longshot v3.0.0 ps5/build.py COMMON overrides the generic a64.h default. */
#define BGH_HOST_BASE UINT64_C(0x1000000000)
#define BGH_GUEST_IMAGE (BGH_HOST_BASE+UINT64_C(0x80000000))
#define BGH_GUEST_DATA (BGH_HOST_BASE+UINT64_C(0x84c9e898))
static inline int range_contains(uint64_t start,uint64_t end,uint64_t address) {
    return start<=address && address<end;
}
/* Bounded metadata allocation; no game memory bytes are accessed. */
#define BGH_VM_CAP (32u*1024u*1024u)
#define BGH_VM_TOP 15u
static inline size_t vm_capacity(size_t n) {
    if(!n||n>BGH_VM_CAP)return 0;
    return n+(n/2>BGH_VM_CAP-n?BGH_VM_CAP-n:n/2);
}
struct vm_region { uint64_t start,end; unsigned prot; int type; };
static inline void vm_top_insert(struct vm_region *top,size_t *count,struct vm_region item){
    if(item.end<=item.start)return;
    uint64_t size=item.end-item.start;
    size_t i=0;
    while(i<*count && top[i].end-top[i].start>=size)i++;
    if(i>=BGH_VM_TOP)return;
    if(*count<BGH_VM_TOP)(*count)++;
    for(size_t j=*count-1;j>i;j--)top[j]=top[j-1];
    top[i]=item;
}
static inline int user_usable(int rc,int32_t id){return rc==0&&id!=0&&id!=-1;}
/* DualSense native button masks: R3 = 0x4, RIGHT = 0x20. */
#define BGH_COMBO UINT32_C(0x24)
struct combo_state { int released; int fired; };
static inline int combo_update(struct combo_state *s,int valid,uint32_t buttons) {
    if(!valid){s->released=0;return 0;}
    if((buttons&BGH_COMBO)!=BGH_COMBO){s->released=1;return 0;}
    if(s->released&&!s->fired){s->fired=1;return 1;}
    return 0;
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
