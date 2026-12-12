#include "menu.hpp"
#include <algorithm>
#include <fstream>
#include <cmath>
#include <cstdio>
#include <set>
namespace ui040 {
// UI model only: all gameplay actions deliberately have no backend.
static std::string_view tr(const State& s,Label l){return s.language==Language::German?l.de:l.en;}
int next_focus(int id,Direction d){
 // up, down, left, right. The same IDs index the visible tile rectangles.
 static constexpr int edges[16][4]={
 {14,2,0,1},{15,3,0,1},{0,4,2,3},{1,5,2,3},
 {2,6,4,5},{3,7,4,5},{4,8,6,7},{5,10,6,7},
 {6,11,10,9},{6,12,8,10},{7,13,9,8},
 {8,14,13,12},{9,14,11,13},{10,15,12,11},
 {11,0,15,15},{13,1,14,14}};
 return id>=0&&id<16?edges[id][static_cast<int>(d)]:2;
}
int count(Page p){switch(p){case Page::Player:return player_labels.size();case Page::Equipment:return equipment_labels.size();case Page::Time:return time_labels.size();case Page::Travel:return travel_labels.size();case Page::Shop:return shop_labels.size();default:return 0;}}
Label row_label(Page p,int i){if(i<0||i>=count(p))return {"",""};switch(p){case Page::Player:return player_labels[i];case Page::Equipment:return equipment_labels[i];case Page::Time:return time_labels[i];case Page::Travel:return travel_labels[i];case Page::Shop:return shop_labels[i];default:return {"",""};}}
void move(State& s,Direction d){if(!s.visible)return;s.last=Action::None;if(s.page==Page::Home){s.focus=next_focus(s.focus,d);return;}int n=count(s.page);if(!n)return;int step=d==Direction::Up?-1:d==Direction::Down?1:d==Direction::Left?-7:7;s.row=(std::abs(step)==1)?(s.row+step+n)%n:std::clamp(s.row+step,0,n-1);}
Request request_for(int id) {
 if(id==5)return Request::Age;
 if(id==6)return Request::EasyMode;
 if(id==15)return Request::Epona;
 if(id==14)return Request::Shop;
 if(id>=8&&id<=13)return static_cast<Request>(static_cast<int>(Request::Zelda)+id-8);
 return Request::None;
}
Action simulate_song(State& s){
 if(!s.visible||s.page!=Page::Home||!((s.focus>=8&&s.focus<=13)||s.focus==15))return Action::None;
 s.request=request_for(s.focus);s.visible=false;return s.last=Action::Simulated;
}
Rect row_rect(int row){return {24,115+(row%7)*55,1032,48};}
Action activate(State& s){if(!s.visible)return Action::None;
 s.request=Request::None;s.requested_row=-1;
 if(s.page!=Page::Home){s.request=Request::Entry;s.requested_page=s.page;s.requested_row=s.row;return s.last=Action::Locked;}
 switch(s.focus){case 0:case 1:s.language=s.focus==0?Language::German:Language::English;s.persistence_failed=s.language_path.empty()||!save_language(s,s.language_path);return s.last=Action::LanguageChanged;
 case 2:s.page=Page::Player;break;case 3:s.page=Page::Equipment;break;case 4:s.page=Page::Time;break;case 7:s.page=Page::Travel;break;default:s.request=request_for(s.focus);return s.last=Action::Locked;}
 s.parent=s.focus;s.row=0;return s.last=Action::Opened;
}
Action back(State& s){if(!s.visible)return Action::None;if(s.page==Page::Home){s.visible=false;return s.last=Action::Closed;}s.page=Page::Home;s.focus=s.parent;s.row=0;return s.last=Action::Back;}
void toggle(State& s){s.visible=!s.visible;s.last=Action::None;}
bool load_language(State& s,const std::string& path){std::ifstream f(path);std::string value;if(!std::getline(f,value))return false;if(value=="DE")s.language=Language::German;else if(value=="EN")s.language=Language::English;else return false;return true;}
bool save_language(const State& s,const std::string& path){
 if(path.empty())return false;
 const auto temp=path+".tmp";
 {std::ofstream f(temp,std::ios::trunc);f<<(s.language==Language::German?"DE\n":"EN\n");f.flush();if(!f)return false;}
 if(std::rename(temp.c_str(),path.c_str())!=0){std::remove(temp.c_str());return false;}return true;
}
bool configure_language(State& s,const std::string& path){
 s.language_path=path;s.language=Language::German;
 if(load_language(s,path)){s.persistence_failed=false;return true;}
 s.persistence_failed=!save_language(s,path);return !s.persistence_failed;
}
void input(State& s,Input now){
 const auto old=s.previous_input;s.previous_input=now;
 if(now.right&&now.r3){if(!(old.right&&old.r3))toggle(s);return;}
 if(!s.visible)return;
 if(now.circle&&!old.circle){back(s);return;}
 if(now.cross&&!old.cross){activate(s);return;}
 if(now.up&&!old.up)move(s,Direction::Up);
 else if(now.down&&!old.down)move(s,Direction::Down);
 else if(now.left&&!old.left)move(s,Direction::Left);
 else if(now.right&&!old.right)move(s,Direction::Right);
}
std::vector<Draw> render(const State& s){std::vector<Draw> out;if(!s.visible)return out;
 constexpr Color white{248,249,252,255},soft{196,204,217,255},blue{119,185,255,255},green{53,136,94,240},tile{255,255,255,29},muted{166,177,194,255};
 auto fill=[&](Rect r,Color c,int radius){out.push_back({Kind::Fill,r,c,radius,{}});};
 auto outline=[&](Rect r,Color c,int radius){out.push_back({Kind::Outline,r,c,radius,{}});};
 auto text=[&](int x,int y,int size,Color c,std::string_view t,bool center=false){out.push_back({Kind::Text,{x,y,0,0},c,size,std::string(t),center,size>=18});};
 auto image=[&](Rect r,std::string name){out.push_back({Kind::Image,r,white,0,std::move(name)});};
 auto circle=[&](int x,int y,int r,Color c){out.push_back({Kind::Circle,{x-r,y-r,2*r,2*r},c,0,{}});};
 fill({0,0,1080,604},{34,34,40,239},24);outline({0,0,1080,604},{255,255,255,46},24);
 text(26,32,24,white,"bawertL Zelda OoTR Cheat Menu");text(26,57,14,soft,"V0.4.2 | UI-GRUNDGERÜST");
 fill({733,19,132,30},{255,255,255,15},15);text(799,34,14,soft,std::to_string(std::set<std::string>(s.confirmed_active.begin(),s.confirmed_active.end()).size())+std::string(tr(s,{" aktiv"," active"})),true);
 if(s.page==Page::Home){text(968,12,12,soft,"Language",true);fill({24,310,1032,1},{255,255,255,26},0);text(28,325,13,muted,tr(s,{"OKARINA-MELODIEN","OCARINA SONGS"}));
 for(int i=0;i<16;++i){const auto& t=tiles[i];const auto r=t.rect;bool sel=i==s.focus;
  if(i<2){fill(r,(i==0)==(s.language==Language::German)?green:tile,9);if(sel)outline(r,blue,9);image({r.x+9,r.y+9,23,14},i==0?"assets/de.png":"assets/en.png");text(r.x+56,r.y+16,14,white,tr(s,t.title),true);continue;}
  if(i>=14){if(sel){fill(r,{87,125,179,93},9);outline(r,blue,9);}image({r.x+24,r.y+4,32,32},i==14?"assets/shop.png":"assets/epona.png");text(r.x+r.w/2,r.y+51,13,sel?blue:white,tr(s,t.title),true);continue;}
  fill(r,tile,13);if(sel){fill(r,{87,125,179,93},13);outline(r,blue,13);}
  if(i<8){fill({r.x+13,r.y+12,40,40},{255,255,255,17},11);image({r.x+13,r.y+12,40,40},"assets/category"+std::to_string(i-1)+".png");text(r.x+69,r.y+26,21,white,tr(s,t.title));text(r.x+69,r.y+47,13,soft,i==5?tr(s,s.age==Age::Unknown?Label{"Zustand unbekannt","State unknown"}:s.age==Age::Child?Label{"Kind","Child"}:Label{"Erwachsen","Adult"}):i==6?tr(s,s.easy==Confirmed::On?Label{"AN · Bestätigt","ON · Confirmed"}:s.easy==Confirmed::Off?Label{"AUS · Bestätigt","OFF · Confirmed"}:Label{"Nicht bestätigt","Not confirmed"}):tr(s,t.subtitle));if(i==6){fill({r.x+r.w-80,r.y+17,60,30},s.easy==Confirmed::On?Color{46,198,119,255}:Color{75,82,96,255},15);circle(r.x+r.w-(s.easy==Confirmed::On?35:65),r.y+32,12,white);}else if(i==5){
   const int x=r.x+r.w-175;
   fill({x,r.y+18,158,28},{75,82,96,150},14);
   if(s.age!=Age::Unknown)fill({x+(s.age==Age::Adult?64:2),r.y+20,s.age==Age::Adult?92:60,24},{110,120,136,255},12);
   text(x+33,r.y+32,12,white,tr(s,{"Kind","Child"}),true);
   text(x+111,r.y+32,12,white,tr(s,{"Erwachsen","Adult"}),true);
  }else text(r.x+r.w-20,r.y+32,20,soft,">",true);}
  else{circle(r.x+51,r.y+44,31,{9,15,28,220});image({r.x+27,r.y+20,48,48},"assets/song"+std::to_string(i-7)+".png");text(r.x+94,r.y+35,18,white,tr(s,t.title));text(r.x+94,r.y+57,12,soft,tr(s,t.subtitle));}
 }
 }else{int n=count(s.page),start=(s.row/7)*7;text(24,92,21,white,tr(s,tiles[s.parent].title));for(int i=start;i<std::min(n,start+7);++i){Rect r=row_rect(i);fill(r,tile,10);if(i==s.row)outline(r,blue,10);text(40,r.y+24,18,white,tr(s,row_label(s.page,i)));text(935,r.y+24,14,muted,tr(s,{"NICHT VERFÜGBAR","UNAVAILABLE"}),true);}text(540,525,14,soft,std::string(tr(s,{"Seite ","Page "}))+std::to_string(s.row/7+1)+" / "+std::to_string((n+6)/7),true);}
 text(540,550,13,soft,tr(s,s.page==Page::Home?Label{"Steuerkreuz Auswahl   X Aktion   Kreis Schließen","D-pad Select   X Action   Circle Close"}:Label{"↑↓ Auswahl   ←→ Seite   X Aktion   Kreis Zurück","↑↓ Select   ←→ Page   X Action   Circle Back"}),true);
 text(540,569,12,soft,tr(s,{"RECHTS + R3 Öffnen / Schließen","RIGHT + R3 Open / Close"}),true);
 text(540,589,11,soft,s.persistence_failed?tr(s,{"Sprache nicht gespeichert","Language not saved"}):s.last==Action::Locked?tr(s,{"Nicht verfügbar – keine Spielanbindung","Unavailable – no game connection"}):tr(s,{"Layouttest · Keine Spielanbindung","Layout test · No game connection"}),true);
 return out;}
}
