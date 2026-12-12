// SPDX-License-Identifier: GPL-3.0-only
#include "menu.hpp"
#include <iostream>
#include <iomanip>
using namespace ui040;
void emit(const State& s,const std::string& name,bool& first){
 if(!first)std::cout<<",";
 first=false;std::cout<<"{\"name\":"<<std::quoted(name)<<",\"draws\":[";
 bool f=true;for(const auto& d:render(s)){
  if(!f)std::cout<<",";
  f=false;std::cout<<"["<<int(d.kind)<<","<<d.rect.x<<","<<d.rect.y<<","<<d.rect.w<<","<<d.rect.h<<","<<d.color.r<<","<<d.color.g<<","<<d.color.b<<","<<d.color.a<<","<<d.detail<<","<<std::quoted(d.text)<<","<<(d.centered?"true":"false")<<","<<(d.bold?"true":"false")<<"]";
 }std::cout<<"]}";
}
int main(){bool first=true;std::cout<<"[";for(auto lang:{Language::German,Language::English}){
 State s;s.language=lang;std::string suffix=lang==Language::German?"de":"en";
 for(int i=-1;i<16;++i){s.focus=i;emit(s,"home_"+suffix+"_"+std::to_string(i),first);}
 for(int id:{2,3,4,7}){s.focus=id;activate(s);for(int row=0;row<count(s.page);++row){s.row=row;emit(s,"list_"+suffix+"_"+std::to_string(id)+"_"+std::to_string(row),first);}back(s);}
 s.focus=5;activate(s);emit(s,"locked_"+suffix,first);
 s.persistence_failed=true;emit(s,"unsaved_"+suffix,first);
 s.persistence_failed=false;s.age=Age::Adult;s.easy=Confirmed::On;s.confirmed_active={"test"};emit(s,"confirmed_fixture_"+suffix,first);
 }std::cout<<"]\n";
}
