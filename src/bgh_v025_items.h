/* SPDX-License-Identifier: GPL-3.0-only */
/* Game-thread only; use the existing native pouch API, never edit save bytes. */
static void bgh25_fill_tokens(Ctx *c){
    const int have=bgh23_pouch_count(c,"Item_Token_Gold");
    if(have>=100){BGH_SET(bgh23_status,12);return;}
    if(have<0){BGH_SET(bgh23_status,-8);return;}
    const int result=bgh23_pouch_change(c,"Item_Token_Gold",100-have);
    const int after=result>=0?bgh23_pouch_count(c,"Item_Token_Gold"):-1;
    BGH_SET(bgh23_status,after>=100?12:result>=0?13:-8);
    hos_log("BGH V0.2.5: skulltula count %d -> %d, event status %d",have,after,result);
}
