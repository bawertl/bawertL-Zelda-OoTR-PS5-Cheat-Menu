#include "navigation.h"
#include <assert.h>
#include <stdio.h>
int main(void){for(int s=0;s<NAV_COUNT;s++){unsigned seen=1u<<s; for(int p=0;p<NAV_COUNT;p++) for(int i=0;i<NAV_COUNT;i++) if(seen&(1u<<i)) for(int d=0;d<4;d++){int t=nav_move(i,d);assert(t>=0&&t<NAV_COUNT);seen|=1u<<t;}assert(seen==65535u);} puts("16/16 start positions reach all 16 elements; 64 directional transitions valid");}
