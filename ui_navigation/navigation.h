#ifndef MENU_NAVIGATION_H
#define MENU_NAVIGATION_H
/* Standalone UI geometry; no platform or game access. */
#define NAV_COUNT 16
typedef struct { int x,y,w,h; } NavRect;
static const NavRect nav_rect[NAV_COUNT] = {
 {834,37,105,31},{947,37,105,31},
 {28,100,504,80},{548,100,504,80},{28,191,504,80},{548,191,504,80},{28,282,504,80},{548,282,504,80},
 {28,416,330,80},{374,416,330,80},{720,416,330,80},{28,506,330,80},{374,506,330,80},{720,506,330,80},
 {28,595,80,68},{972,595,80,68}
};
/* direction: up, down, left, right; edges stay in place */
static const unsigned char nav_next[NAV_COUNT][4] = {
 {0,3,0,1},{1,3,0,1}, {0,4,2,3},{1,5,2,3}, {2,6,4,5},{3,7,4,5}, {4,8,6,7},{5,10,6,7},
 {6,11,8,9},{6,12,8,10},{7,13,9,10},{8,14,11,12},{9,14,11,13},{10,15,12,13},{11,14,14,15},{13,15,14,15}
};
static inline int nav_move(int focus,int direction) { if(focus<0||focus>=NAV_COUNT) return 2; if(direction<0||direction>3) return focus; return nav_next[focus][direction]; }
#endif
