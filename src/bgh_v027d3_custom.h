/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BGH29_SCARECROW_FILE
#define BGH29_SCARECROW_FILE "/data/homebrew/PPSA93339/bgh_scarecrow.txt"
#endif
static uint32_t bgh29_custom;
/* Exactly eight guest notes L R A Y X, whitespace ignored. No save edits. */
static uint32_t bgh29_parse_custom(const char *s,size_t n){
    const char *notes="LRAYX";uint32_t packed=0;unsigned count=0;
    for(size_t i=0;i<n;i++){unsigned char ch=s[i];if(ch==' '||ch=='\t'||ch=='\r'||ch=='\n')continue;
        if(ch>='a'&&ch<='z')ch-=32;
        const char *v=ch?strchr(notes,ch):0;if(!v||count>=8)return 0;
        packed|=(uint32_t)(v-notes)<<(3*count++);
    }return count==8?(packed|(1u<<24)):0;
}
static int bgh29_load_scarecrow(void){
    char buf[64];FILE *f=fopen(BGH29_SCARECROW_FILE,"rb");if(!f)return 0;
    size_t n=fread(buf,1,sizeof buf,f);int ok=!ferror(f)&&n<sizeof buf;fclose(f);
    uint32_t v=ok?bgh29_parse_custom(buf,n):0;BGH_SET(bgh29_custom,v);return v!=0;
}
