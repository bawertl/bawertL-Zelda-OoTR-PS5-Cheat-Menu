/* SPDX-License-Identifier: GPL-3.0-only */
/* Logical IDs preserved. Pages: 0 home, 1 travel, 2 time, 3 player, 4 equipment. */
static const int bgh28_home[]={20,21,19,11,16,10};
static const int bgh28_player[]={2,3,4,5,6,1,28,29};
static const int bgh28_equipment[]={0,7,8,14,9,15,12,13};
static int bgh28_navigate(int page,int i,unsigned edge){
    if(page==3||page==4){
        const int *ids=page==3?bgh28_player:bgh28_equipment;
        int k=0;while(k<7&&ids[k]!=i)++k;
        if(edge&4)k=(k+7)%8;else if(edge&8)k=(k+1)%8;
        return ids[k];
    }
    if(i==17||i==18){if(edge&8)return i==17?20:21;if(edge&4)return i==17?25:27;if(edge&16)return 17;if(edge&32)return 18;return i;}
    for(int k=0;k<6;k++)if(i==bgh28_home[k]){
        int row=k/2,col=k%2;
        if(edge&16)col=0;else if(edge&32)col=1;
        if(edge&4){if(row==0)return col?18:17;--row;}
        else if(edge&8){if(row==2)return col?24:22;++row;}
        return bgh28_home[row*2+col];
    }
    if(i>=22&&i<=27){
        int k=i-22,row=k/3,col=k%3;
        if(edge&16)col=(col+2)%3;else if(edge&32)col=(col+1)%3;
        if(edge&4){if(!row)return col==2?10:16;--row;}
        else if(edge&8){if(row)return col==2?18:17;++row;}
        return 22+row*3+col;
    }
    return 20;
}
