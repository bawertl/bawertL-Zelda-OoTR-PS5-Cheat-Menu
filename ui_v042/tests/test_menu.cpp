#include "../menu.hpp"
#include <cassert>
#include <set>
#include <queue>
#include <cstdio>
#include <iostream>
using namespace ui040;
int main(int argc,char** argv){assert(argc==2);for(int i=0;i<16;++i){std::set<int> seen{i};std::queue<int> q;q.push(i);while(!q.empty()){int k=q.front();q.pop();for(int d=0;d<4;++d){int j=next_focus(k,static_cast<Direction>(d));assert(j>=0&&j<16);if(seen.insert(j).second)q.push(j);}}assert(seen.size()==16);const auto r=tiles[i].rect;assert(r.x>=0&&r.y>=0&&r.x+r.w<=1080&&r.y+r.h<=604);for(int j=0;j<i;++j){auto a=tiles[j].rect;assert(r.x>=a.x+a.w||a.x>=r.x+r.w||r.y>=a.y+a.h||a.y>=r.y+r.h);}}
 State s;assert(s.language==Language::German);s.focus=6;assert(activate(s)==Action::Locked&&s.page==Page::Home);s.focus=5;assert(activate(s)==Action::Locked&&s.page==Page::Home);s.focus=15;assert(activate(s)==Action::Locked);
 for(int k=8;k<14;++k){s.focus=k;assert(activate(s)==Action::Locked&&s.page==Page::Home);}s.focus=1;assert(activate(s)==Action::LanguageChanged);assert(save_language(s,argv[1]));State t;assert(load_language(t,argv[1])&&t.language==Language::English);std::remove(argv[1]);
 s.focus=14;assert(activate(s)==Action::Locked&&s.page==Page::Home&&s.request==Request::Shop);
 for(auto id:{2,3,4,7}){s.focus=id;assert(activate(s)==Action::Opened);assert(count(s.page)>0);for(int i=0;i<count(s.page);++i){assert(!row_label(s.page,i).de.empty()&&!row_label(s.page,i).en.empty());assert(activate(s)==Action::Locked);move(s,Direction::Down);}assert(s.row==0);assert(back(s)==Action::Back&&s.focus==id);}
 assert(count(Page::Travel)==31&&count(Page::Shop)==19);for(auto lang:{Language::German,Language::English}){s.language=lang;for(int i=0;i<16;++i){s.focus=i;auto draws=render(s);assert(!draws.empty());bool found=false;for(auto& d:draws){auto r=tiles[i].rect;if(d.kind==Kind::Outline&&d.rect.x==r.x&&d.rect.y==r.y&&d.rect.w==r.w&&d.rect.h==r.h)found=true;;}assert(found);}}
 toggle(s);assert(render(s).empty());toggle(s);assert(!render(s).empty());std::cout<<"PASS: 16 targets, 64 edges, reachability, no overlap, DE/EN persistence, direct locked actions, submenu navigation and aligned focus geometry.\n";
}
