/* SPDX-License-Identifier: GPL-3.0-only */
/* Stable logical IDs, independent display order. */
static const int bgh25_grid[2][7]={{2,0,3,4,5,6,1},{7,8,14,9,15,12,13}};
static const int bgh25_bar[3]={16,11,10};
static int bgh25_navigate(int i,unsigned edge) {
    int col=0,row=0,bar=-1;
    for(int k=0;k<3;k++)if(bgh25_bar[k]==i)bar=k;
    if(bar>=0){
        if(edge&16)bar=(bar+2)%3;
        if(edge&32)bar=(bar+1)%3;
        if(edge&4)return bgh25_grid[bar==2][6];
        if(edge&8)return bgh25_grid[bar==2][0];
        return bgh25_bar[bar];
    }
    for(int c=0;c<2;c++)for(int r=0;r<7;r++)if(bgh25_grid[c][r]==i){col=c;row=r;}
    if(edge&16)col=0;
    if(edge&32)col=1;
    if(edge&4){if(row==0)return bgh25_bar[col?2:0];--row;}
    if(edge&8){if(row==6)return bgh25_bar[col?2:0];++row;}
    return bgh25_grid[col][row];
}
static int bgh25_easy_on(void){
    return BGH_GET(bgh25_easy_enabled)&&BGH_GET(bgh_rupee_on)&&BGH_GET(bgh_magic_on)&&BGH_GET(bgh_fall_on)&&BGH_GET(bgh_dive_on)&&BGH_GET(bgh_depth_on)&&BGH_GET(bgh23_bombs)&&BGH_GET(bgh23_arrows)&&BGH_GET(bgh25_seeds)&&BGH_GET(bgh23_damage_mult)==2;
}
static void bgh25_easy_toggle(void){
    const int on=!bgh25_easy_on();
    BGH_SET(bgh25_easy_enabled,on);
    BGH_SET(bgh_rupee_on,on);BGH_SET(bgh_magic_on,on);BGH_SET(bgh_fall_on,on);BGH_SET(bgh_dive_on,on);BGH_SET(bgh_depth_on,on);BGH_SET(bgh23_bombs,on);BGH_SET(bgh23_arrows,on);BGH_SET(bgh25_seeds,on);
    BGH_SET(bgh23_damage_mult,on?2:1);
    if(on){BGH_SET(bgh23_wallet,1);BGH_SET(bgh25_tokens,1);BGH_SET(bgh23_status,10);}
    else {BGH_SET(bgh23_wallet,0);BGH_SET(bgh25_tokens,0);BGH_SET(bgh23_status,11);}
}
