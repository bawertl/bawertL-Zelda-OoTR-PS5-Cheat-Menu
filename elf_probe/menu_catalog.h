/* SPDX-License-Identifier: GPL-3.0-only; generated UI geometry */
#ifndef BGH_MENU_CATALOG_H
#define BGH_MENU_CATALOG_H
#define BGH_MENU_ITEMS 8u
#define BGH_ROWS_PER_PAGE 8u
#define BGH_DETAIL_PAGES 13u
#define BGH_FOCUS_ITEMS 16u
static const unsigned bgh_row_counts[]={8,8,4,1,1,31,7,19};
static const unsigned bgh_page_starts[]={0,1,2,3,4,5,9,10};
struct bgh_focus_box { unsigned x,y,w,h,slot; int category; };
static const struct bgh_focus_box bgh_focus_boxes[]={
{28,100,504,80,1,0},
{548,100,504,80,1,1},
{28,191,504,80,1,2},
{548,191,504,80,1,-1},
{28,282,504,80,1,-1},
{548,282,504,80,1,5},
{28,416,330,80,2,-1},
{374,416,330,80,2,-1},
{720,416,330,80,2,-1},
{28,506,330,80,2,-1},
{374,506,330,80,2,-1},
{720,506,330,80,2,-1},
{28,593,100,75,4,-1},
{952,593,100,75,4,-1},
{834,37,105,31,3,-1},
{947,37,105,31,3,-1},
};
static const unsigned bgh_focus_nav[BGH_FOCUS_ITEMS][4]={
{14,2,0,1},
{15,3,0,1},
{0,4,2,3},
{1,5,2,3},
{2,6,4,5},
{3,8,4,5},
{4,9,6,7},
{4,10,6,8},
{5,11,7,8},
{6,12,9,10},
{7,12,9,11},
{8,13,10,11},
{9,14,12,13},
{11,15,12,13},
{12,0,14,15},
{13,1,14,15},
};
#endif
