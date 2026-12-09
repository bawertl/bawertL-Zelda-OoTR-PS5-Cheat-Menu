/* Native drawing stub. Unlike dev1 this fails if any upstream translation wrapper is used. */
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cfloat>
#include <vector>
#include <string>
#include <cassert>
#define __PROSPERO__ 1
enum {HOS_PAD_LSTICK,HOS_PAD_RSTICK,HOS_PAD_UP,HOS_PAD_DOWN,HOS_PAD_LEFT,HOS_PAD_RIGHT,HOS_PAD_SOUTH,HOS_PAD_EAST};
using ImU32=uint32_t;
struct ImVec2{float x,y;ImVec2(float a,float b):x(a),y(b){}};
struct Baked{float Ascent=15;};
struct ImFont{Baked baked;Baked* GetFontBaked(float x){baked.Ascent=x*.8f;return &baked;}ImVec2 CalcTextSizeA(float px,float,float,const char* s){return ImVec2(strlen(s)*px*.48f,px);}};
struct Text{float x,y;std::string value;};static std::vector<Text> texts;static int lines,rectangles;
struct Draw {void AddRectFilled(ImVec2 a,ImVec2 b,ImU32,float){assert(a.x<=b.x&&a.y<=b.y);rectangles++;}void AddRect(ImVec2,ImVec2,ImU32,float){}void AddLine(ImVec2,ImVec2,ImU32,float){lines++;}void AddCircleFilled(ImVec2,float,ImU32){}void AddText(ImFont*,float,ImVec2 p,ImU32,const char* s,const char*,float){texts.push_back({p.x,p.y,s});}};
namespace ui {struct Ctx{float s=1,w=1920,h=1080;Draw* d;struct {ImFont* strong;ImFont* body;} f;};static ImU32 rgba(int,int,int,int){return 0;}}
static int64_t prof_now(){static int64_t t=1000000000;return t+=16000000;}
static int shop_choice=0;
extern "C" int bgh30_shop_choice(){return shop_choice;}
extern "C" int bgh30_shop_amount(){return 5;}
static int selection=20,page=0,choice=0,edit=0,de=1,result=0,save_error=0,speed=100;
extern "C" int bgh_menu_visible(){return 1;}
extern "C" int bgh_menu_value(int i){return i==13?10:i==28?speed:0;}
extern "C" int bgh_menu_selection(){return selection;}
extern "C" int bgh23_page(){return page;}
extern "C" int bgh23_editing(){return edit;}
extern "C" int bgh23_destination(){return choice;}
extern "C" int bgh23_result(){return result;}
extern "C" int bgh26_language(){return de;}
extern "C" int bgh26_language_error(){return save_error;}
extern "C" void bgh_menu_tick(unsigned,int){}
#include "../src/bgh_v027d4_menu.inc"
int main(){
 setenv("BGH_REDUCED_MOTION","1",1);Draw d;ImFont f;ui::Ctx ctx;ctx.d=&d;ctx.f={&f,&f};
 auto has=[](const char* l){return std::any_of(texts.begin(),texts.end(),[&](const auto& t){return t.value==l;});};
 auto draw=[&](){texts.clear();bgh_overlay_draw(ctx);for(auto&t:texts)assert(t.x>=0&&t.x<ctx.w&&t.y>=0&&t.y<ctx.h);};
 const char* home_de[]={"Spieler","Ausrüstung & Kampf","Tageszeit","Alter wechseln","Easy Mode","Teleportation","Zeldas Wiegenlied","Vogelscheuchenlied","Salias Lied","Hymne der Sonne","Hymne der Zeit","Hymne des Sturms"};
 const char* home_en[]={"Player","Equipment & Combat","Time Control","Switch Age","Easy Mode","Teleportation","Zelda's Lullaby","Scarecrow's Song","Saria's Song","Sun's Song","Song of Time","Song of Storms"};
 for(de=0;de<2;de++){
  page=0;selection=20;draw();auto names=de?home_de:home_en;for(int i=0;i<12;i++)assert(has(names[i]));assert(has("DE")&&has("EN")&&has("V0.2.7-dev4  |  PS5"));assert(!has("Maximum Wallet")&&!has("Maximale Geldbörse"));
  for(int i=0;i<12;i++){auto a=std::find_if(texts.begin(),texts.end(),[&](auto&t){return t.value==names[i];});for(int j=0;j<i;j++){auto b=std::find_if(texts.begin(),texts.end(),[&](auto&t){return t.value==names[j];});assert(a->x!=b->x||a->y!=b->y);if(i>=6&&j<6)assert(a->y>b->y);}}
  assert(lines>15&&rectangles>100);selection=23;draw();assert(has("Epona")&&has("Shop"));
  page=3;selection=28;speed=150;draw();assert(has(de?"Laufgeschwindigkeit":"Super Speed"));assert(has(de?"1,5x":"1.5x"));assert(has(de?"Noclip & Flugmodus":"Noclip & Fly Mode"));assert(has(de?"Unendlich Leben":"Infinite Health"));assert(!has(de?"Unendlich Rubine":"Infinite Rupees"));assert(!has(de?"Noclip (ohne Flug)":"Noclip (without flight)"));
  page=4;selection=9;draw();assert(has(de?"Maximale Geldbörse":"Maximum Wallet"));assert(has(de?"Freischalten":"Unlock"));assert(!has(de?"Unlock":"Freischalten"));assert(has(de?"Unendlich Rubine":"Infinite Rupees"));assert(!has(de?"Unendlich Leben":"Infinite Health"));
  #define TEST_ITEM(g,e,key,kind,icon,tint) {g,e},
  static const char* goods[][2]={BGH30_ITEMS(TEST_ITEM)};
  #undef TEST_ITEM
  page=5;for(shop_choice=0;shop_choice<BGH30_COUNT;shop_choice++){draw();assert(has(goods[shop_choice][de?0:1]));assert(has(de?"X: Holen":"X: Get"));}
  page=0;selection=30;result=17;draw();assert(has(de?"Gegenstand erhalten – Inventar prüfen":"Item received – check inventory"));result=0;
  page=2;choice=0;draw();assert(has(de?"Morgen 06:00":"Morning 06:00"));assert(has(de?"Mitternacht 00:00":"Midnight 00:00"));
  page=1;for(int i=0;i<31;i++){choice=i;draw();}assert(has(de?"Ganons Schloss":"Ganon's Castle"));
 }
 puts("PASS: bilingual home, footer Shop/Epona, both categories, 19 shop rows, received status, speed, time, travel");
}
