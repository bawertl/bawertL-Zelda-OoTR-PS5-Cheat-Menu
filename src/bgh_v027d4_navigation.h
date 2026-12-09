/* SPDX-License-Identifier: GPL-3.0-only */
static const int bgh28_home[]={20,21,19,11,16,10};
static const int bgh28_player[]={2,3,4,5,6,1,28,29};
static const int bgh28_equipment[]={0,7,8,14,9,15,12,13};
static const int bgh29_cards[]={22,31,24,25,26,27};
static int bgh28_navigate(int page,int i,unsigned edge){
    if(page==3||page==4){
        const int *ids=page==3?bgh28_player:bgh28_equipment;int n=8;
        int k=0;while(k<n-1&&ids[k]!=i)++k;
        if(edge&4)k=(k+n-1)%n;else if(edge&8)k=(k+1)%n;
        return ids[k];
    }
    if(i==23){if(edge&4)return 27;if(edge&16)return 30;if(edge&8)return 18;return i;}
    if(i==30){if(edge&4)return 25;if(edge&32)return 23;if(edge&8)return 17;return i;}
    if(i==17||i==18){if(edge&8)return i==17?20:21;if(edge&4)return i==17?30:23;if(edge&16)return 17;if(edge&32)return 18;return i;}
    for(int k=0;k<6;k++)if(i==bgh28_home[k]){
        int row=k/2,col=k%2;
        if(edge&16)col=0;else if(edge&32)col=1;
        if(edge&4){if(row==0)return col?18:17;--row;}
        else if(edge&8){if(row==2)return col?24:22;++row;}
        return bgh28_home[row*2+col];
    }
    for(int k=0;k<6;k++)if(i==bgh29_cards[k]){
        int row=k/3,col=k%3;
        if(edge&16)col=(col+2)%3;else if(edge&32)col=(col+1)%3;
        if(edge&4){if(!row)return col==2?10:16;--row;}
        else if(edge&8){if(row)return col==2?23:30;++row;}
        return bgh29_cards[row*3+col];
    }
    return 20;
}
