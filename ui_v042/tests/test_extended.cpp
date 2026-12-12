// SPDX-License-Identifier: GPL-3.0-only
#include "../menu.hpp"
#include "../easy_profile.hpp"
#include <cassert>
#include <fstream>
#include <set>
#include <iostream>
using namespace ui040;
int main(int argc,char** argv){
 assert(argc==2);assert(easy_profile_labels.size()==9);for(auto l:easy_profile_labels)assert(!l.de.empty()&&!l.en.empty());assert(planned_damage_multiplier==2&&planned_damage_multiplier_max==5);State s;assert(configure_language(s,argv[1]));s.focus=1;activate(s);
 State restored;assert(configure_language(restored,argv[1]));assert(restored.language==Language::English);
 s.focus=0;activate(s);assert(configure_language(restored,argv[1]));assert(restored.language==Language::German);
 {std::ofstream f(argv[1]);f<<"invalid";}assert(configure_language(restored,argv[1]));assert(restored.language==Language::German);
 assert(!configure_language(restored,std::string(argv[1])+"/missing/config"));assert(restored.persistence_failed);
 for(auto lang:{Language::German,Language::English})for(int id:{2,3,4,7}){
  s=State{};s.language=lang;s.focus=id;activate(s);const Page page=s.page;int n=count(page);
  for(int row=0;row<n;++row){s.row=row;auto r=row_rect(row);bool outline=false;
   for(auto d:render(s))if(d.kind==Kind::Outline&&d.rect.x==r.x&&d.rect.y==r.y&&d.rect.w==r.w&&d.rect.h==r.h)outline=true;
   assert(outline);assert(activate(s)==Action::Locked);assert(s.request==Request::Entry&&s.requested_page==page&&s.requested_row==row);
  }
  s.row=0;move(s,Direction::Right);assert(s.row==std::min(7,n-1));move(s,Direction::Left);assert(s.row==0);
  move(s,Direction::Up);assert(s.row==n-1);move(s,Direction::Down);assert(s.row==0);
  back(s);assert(s.focus==id&&s.page==Page::Home);
 }
 std::set<Request> unique;
 for(int id:{5,6,8,9,10,11,12,13,14,15}){s=State{};s.focus=id;activate(s);assert(unique.insert(s.request).second);assert(s.visible&&s.age==Age::Unknown&&s.easy==Confirmed::Unknown&&s.confirmed_active.empty());}
 for(int id:{8,9,10,11,12,13,15}){s=State{};s.focus=id;assert(simulate_song(s)==Action::Simulated);assert(!s.visible&&s.confirmed_active.empty());}
 s=State{};s.focus=6;assert(simulate_song(s)==Action::None);
 Input combo;combo.right=true;combo.r3=true;input(s,combo);assert(!s.visible&&s.focus==6);input(s,combo);assert(!s.visible);input(s,{});input(s,combo);assert(s.visible&&s.focus==6);input(s,{});
 Input x;x.cross=true;s.focus=7;input(s,x);assert(s.page==Page::Travel);input(s,x);assert(s.last==Action::Opened);input(s,{});
 Input circle;circle.circle=true;input(s,circle);assert(s.focus==7&&s.page==Page::Home);input(s,{});input(s,circle);assert(!s.visible);input(s,x);assert(!s.visible);
 s=State{};s.age=Age::Adult;s.easy=Confirmed::On;s.confirmed_active={"magic","magic","bombs"};s.focus=6;activate(s);assert(s.easy==Confirmed::On&&s.age==Age::Adult);
 bool count=false;for(auto d:render(s))if(d.text=="2 aktiv")count=true;assert(count);
 std::cout<<"PASS persistence reload/failure/corruption, 102 localized list rows, paging, action identity, explicit song simulation, chord edges, confirmed state isolation.\n";
}
