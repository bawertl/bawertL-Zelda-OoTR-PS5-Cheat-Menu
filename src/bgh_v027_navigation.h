/* SPDX-License-Identifier: GPL-3.0-only */
static const int bgh27_bar[4]={16,11,19,10};
static int bgh27_navigate(int i,unsigned edge){
    if(i==17||i==18){if(edge&8)return bgh25_grid[i==18][0];if(edge&4)return i==17?16:10;if(edge&16)return 17;if(edge&32)return 18;return i;}
    for(int k=0;k<4;k++)if(i==bgh27_bar[k]){
        if(edge&4)return bgh25_grid[k>=2][6];if(edge&8)return bgh25_grid[k>=2][0];
        if(edge&16)return bgh27_bar[(k+3)%4];if(edge&32)return bgh27_bar[(k+1)%4];return i;
    }
    if(edge&4){if(i==bgh25_grid[0][0])return 17;if(i==bgh25_grid[1][0])return 18;}
    return bgh25_navigate(i,edge);
}
