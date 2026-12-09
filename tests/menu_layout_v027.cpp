#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <vector>
#include <string>
#include <cassert>
#include <utility>
#define __PROSPERO__ 1
enum {HOS_PAD_LSTICK,HOS_PAD_RSTICK,HOS_PAD_UP,HOS_PAD_DOWN,HOS_PAD_LEFT,HOS_PAD_RIGHT,HOS_PAD_SOUTH,HOS_PAD_EAST};
using ImU32=uint32_t;
struct ImVec2{float x,y;ImVec2(float a,float b):x(a),y(b){}};
struct ImFont{};
struct Draw {void AddRectFilled(ImVec2,ImVec2,ImU32,float){} void AddRect(ImVec2,ImVec2,ImU32,float){} void AddLine(ImVec2,ImVec2,ImU32,float){} void AddCircleFilled(ImVec2,float,ImU32){}};
struct Text{float x,y;std::string value;};
static std::vector<Text> texts;
namespace ui {
struct Ctx{float s=1,w=1920,h=1080;Draw* d;struct {ImFont* strong;ImFont* body;} f;};
static ImU32 rgba(int,int,int,int){return 0;}
static void text_mid(Ctx&,ImFont*,float,float x,float y,ImU32,const char* s){texts.push_back({x,y,s});}
static void text_mid_centre(Ctx& c,ImFont* f,float z,float x,float y,ImU32 col,const char* s){text_mid(c,f,z,x,y,col,s);}
static void text_mid_right(Ctx& c,ImFont* f,float z,float x,float y,ImU32 col,const char* s){text_mid(c,f,z,x,y,col,s);}
}
static int64_t prof_now(){static int64_t t=1000000000;return t+=16000000;}
static int selection=13, page=0, choice=0, edit=13, de=1, result=0, save_error=0;
extern "C" int bgh_menu_visible(){return 1;}
extern "C" int bgh_menu_value(int i){return i==13?10:0;}
extern "C" int bgh_menu_selection(){return selection;}
extern "C" int bgh23_page(){return page;}
extern "C" int bgh23_editing(){return edit;}
extern "C" int bgh23_destination(){return choice;}
extern "C" int bgh23_result(){return result;}
extern "C" int bgh26_language(){return de;}
extern "C" int bgh26_language_error(){return save_error;}
extern "C" void bgh_menu_tick(unsigned,int){}
#include "../src/bgh_v027_menu.inc"
int main(){
 setenv("BGH_REDUCED_MOTION","1",1);Draw d;ImFont f;ui::Ctx ctx;ctx.d=&d;ctx.f={&f,&f};
 bgh_overlay_input(0,false);assert(bgh_overlay_visible());bgh_overlay_draw(ctx);
 std::vector<std::string> labels={"Unendlich Rubine","Super Jump","Unendlich Leben","Unendlich Magie","Kein Fallschaden","Unendlich Tauchen","Erhöhte Tauchtiefe (20)","Unendlich Bomben","Unendlich Pfeile","Maximale Geldbörse","Teleportation","Alter wechseln","One Hit Kill","Schadensmultiplikator","Unendlich Steinschleuder-Munition","100 Skulltula-Symbole","Easy Mode"};
 std::vector<std::pair<float,float>> coords;
 for(const auto& l:labels){int count=0;for(auto& t:texts)if(t.value==l){++count;coords.push_back({t.x,t.y});assert(t.y<900);}assert(count==1);}
 for(size_t i=0;i<coords.size();i++)for(size_t j=0;j<i;j++)assert(coords[i]!=coords[j]);
 for(auto& t:texts){assert(t.value.find("Test")==std::string::npos);assert(t.value.find("Herzen")==std::string::npos);}
 assert(std::count_if(texts.begin(),texts.end(),[](auto& t){return t.value=="10x";})==1);
 assert(coords[2].second<coords[0].second);
 assert(coords[10].second>coords[13].second && coords[10].first>coords[11].first && coords[11].first>coords[16].first);
 auto has=[](const char* l){return std::any_of(texts.begin(),texts.end(),[&](const auto& t){return t.value==l;});};
 assert(has("DE")&&has("EN")&&has("V0.2.7-dev1  |  PS5"));
 static const char* const english[]={"Infinite Rupees","Super Jump","Infinite Health","Infinite Magic","No Fall Damage","Infinite Diving","Increased Dive Depth (20)","Infinite Bombs","Infinite Arrows","Maximum Wallet","Teleportation","Switch Age","One Hit Kill","Damage Multiplier","Infinite Slingshot Ammo","100 Gold Skulltula Tokens","Easy Mode"};
 de=0;texts.clear();bgh_overlay_draw(ctx);for(auto l:english)assert(has(l));assert(has("DE")&&has("EN")&&has("1 / 12 active"));assert(!has("Unendlich Leben"));assert(has("Unlock")&&!has("Freischalten"));
 const char* const dest_en[]={"Kokiri Forest","Hyrule Field","Kakariko Village","Market","Hyrule Castle / Ganon","Lost Woods","Sacred Forest Meadow","Lake Hylia","Graveyard","Death Mountain Trail","Death Mountain Crater","Goron City","Zora River","Zora's Domain","Zora's Fountain","Gerudo Valley","Gerudo Fortress","Haunted Wasteland","Desert Colossus","Deku Tree","Dodongo's Cavern","Jabu-Jabu's Belly","Forest Temple","Fire Temple","Water Temple","Shadow Temple","Spirit Temple","Bottom of the Well","Ice Cavern","Gerudo Training Ground","Ganon's Castle"};
 const char* const dest_de[]={"Kokiri-Wald","Hyrule-Ebene","Kakariko","Marktplatz","Schloss Hyrule / Ganon","Verlorene Wälder","Heilige Lichtung","Hylia-See","Friedhof","Todesberg-Pfad","Todesberg-Krater","Goronia","Zora-Fluss","Zoras Reich","Zoras Quelle","Gerudo-Tal","Gerudo-Festung","Gespensterwüste","Wüstenkoloss","Deku-Baum","Dodongos Höhle","Jabu-Jabus Bauch","Waldtempel","Feuertempel","Wassertempel","Schattentempel","Geistertempel","Grund des Brunnens","Eishöhle","Gerudo-Trainingsarena","Ganons Schloss"};
 for(de=0;de<2;de++)for(choice=0;choice<31;choice++){page=1;texts.clear();bgh_overlay_draw(ctx);int count=0;for(auto& t:texts)if(t.value==(de?"Reisen":"Travel"))++count;assert(count==std::min(7,31-(choice/7)*7));assert(has(de?dest_de[choice]:dest_en[choice]));}
 page=0;de=0;selection=18;save_error=1;texts.clear();bgh_overlay_draw(ctx);assert(has("Language active – saving failed"));
 de=1;texts.clear();bgh_overlay_draw(ctx);assert(has("Sprache aktiv – Speichern fehlgeschlagen"));
 selection=2;result=10;texts.clear();bgh_overlay_draw(ctx);assert(has("Easy Mode an – Schaden 2x, Inventar vorgemerkt"));de=0;texts.clear();bgh_overlay_draw(ctx);assert(has("Easy Mode on – damage 2x, inventory queued"));
 for(de=0;de<2;de++){page=0;texts.clear();bgh_overlay_draw(ctx);assert(has(de?"Tageszeit":"Time Control"));for(choice=0;choice<4;choice++){page=2;texts.clear();bgh_overlay_draw(ctx);assert(has(de?"Morgen 06:00":"Morning 06:00"));assert(has(de?"Mitternacht 00:00":"Midnight 00:00"));assert(std::count_if(texts.begin(),texts.end(),[](auto& t){return t.value==(de?"Setzen":"Set");})==4);}}
 puts("PASS: both menu languages, 17 cheat/action elements, both language selectors, 31 destinations in each language, status and error feedback");
}
