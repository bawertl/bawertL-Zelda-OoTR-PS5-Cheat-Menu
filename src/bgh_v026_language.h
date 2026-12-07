/* SPDX-License-Identifier: GPL-3.0-only */
/* Private menu preference; never changes the game's save or Longshot options. */
#ifndef BGH26_LANG_FILE
#define BGH26_LANG_FILE "/data/homebrew/PPSA93339/bgh_language.txt"
#endif
static int bgh26_de, bgh26_loaded, bgh26_save_failed;
int bgh26_language(void){return BGH_GET(bgh26_de);}
int bgh26_language_error(void){return BGH_GET(bgh26_save_failed);}
static void bgh26_load(void){
    if(bgh26_loaded)return;
    bgh26_loaded=1;
    FILE *f=fopen(BGH26_LANG_FILE,"rb");
    if(!f)return;
    char buf[8]={0};size_t n=fread(buf,1,sizeof buf-1,f);int ok=!ferror(f);fclose(f);
    if(ok && n>=2 && buf[0]=='D' && buf[1]=='E' && (n==2 || buf[2]=='\n' || buf[2]=='\r'))BGH_SET(bgh26_de,1);
}
static void bgh26_select(int de){
    BGH_SET(bgh26_de,de);
    FILE *f=fopen(BGH26_LANG_FILE ".tmp","wb");
    int ok=0;
    if(f){
        ok=fputs(de?"DE\n":"EN\n",f)>=0 && fflush(f)==0 && !ferror(f);
        if(fclose(f)!=0)ok=0;
        if(ok)ok=rename(BGH26_LANG_FILE ".tmp",BGH26_LANG_FILE)==0;
        if(!ok)remove(BGH26_LANG_FILE ".tmp");
    }
    BGH_SET(bgh26_save_failed,!ok);
}
/* 17 = DE, 18 = EN. Direction alone moves focus, X chooses language. */
static int bgh26_navigate(int i,unsigned edge){
    if(i==17 || i==18){
        if(edge&8)return bgh25_grid[i==18][0];
        if(edge&4)return bgh25_bar[i==18?2:0];
        if(edge&16)return 17;
        if(edge&32)return 18;
        return i;
    }
    if(edge&4){if(i==bgh25_grid[0][0])return 17;if(i==bgh25_grid[1][0])return 18;}
    return bgh25_navigate(i,edge);
}
