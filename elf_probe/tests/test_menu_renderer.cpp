/* SPDX-License-Identifier: GPL-3.0-only
 * Host mock of the exact added renderer, not a substitute for PS5/PUI testing. */
#include "../menu_state.h"
#include "../menu_assets.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <ctime>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
struct MonoObject {char name[48]{}; bool present=false,visible=false;float x=0,y=0,w=0,h=0;};
static MonoObject objects[32]{};static unsigned n_objects=0,files=0,fail_at=0;
static int g_receiver_fd=-1;
static const char* g_asset_dir="/Temp";
static bool g_set_vis=true,g_set_x=true,g_set_y=true;
static float screen_w=1920,screen_h=1080;
static void log_line(const char*,...) {}
static bool write_file_once(const char* path,const unsigned char* bytes,unsigned len){assert(std::strncmp(path,"/Temp/bgh015_",13)==0);assert(len>8&&bytes[0]==0x89);files++;return true;}
static MonoObject* managed_target(std::uint32_t h){return h&&h<=n_objects?&objects[h-1]:nullptr;}
static bool remove_child(MonoObject*,MonoObject* o){o->present=false;o->visible=false;return true;}
static void remove_and_release_handle(MonoObject* root,std::uint32_t& h){if(root&&h)remove_child(root,managed_target(h));h=0;}
static MonoObject* find_widget(MonoObject*,const char* name){for(unsigned i=0;i<n_objects;i++)if(objects[i].present&&!std::strcmp(objects[i].name,name))return &objects[i];return nullptr;}
static float get_widget_float(MonoObject*,const char* key){return !std::strcmp(key,"Width")?screen_w:screen_h;}
static MonoObject* create_imagebox(const char* name,float x,float y,float w,float h,const char* uri,bool strict){
    assert(strict&&std::strncmp(uri,"file:///Temp/bgh015_",19)==0);assert(n_objects<32);if(fail_at==n_objects+1)return nullptr;
    auto& o=objects[n_objects++];std::snprintf(o.name,sizeof o.name,"%s",name);o.x=x;o.y=y;o.w=w;o.h=h;return &o;
}
static void set_widget_visible(MonoObject* o,bool v){assert(o);o->visible=v;}
static void set_widget_xy(MonoObject* o,float x,float y){assert(o);o->x=x;o->y=y;}
static bool append_child(MonoObject*,MonoObject* o){o->present=true;return true;}
static bool replace_managed_handle(std::uint32_t& h,MonoObject* o){h=static_cast<std::uint32_t>(o-objects)+1;return true;}
#include "../menu_renderer.inc"
int main(){
    MonoObject root{};
    g_receiver_fd=socket(AF_INET,SOCK_DGRAM,0);assert(g_receiver_fd>=0);
    int dst=socket(AF_INET,SOCK_DGRAM,0);assert(dst>=0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    a.sin_port=htons(BGH_OVERLAY_PORT);assert(bind(g_receiver_fd,(sockaddr*)&a,sizeof a)==0);
    a.sin_port=htons(BGH_BRIDGE_PORT);assert(bind(dst,(sockaddr*)&a,sizeof a)==0);
    unsigned char b[17]{};
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,6);assert(n_objects==0);bgh_menu_update(&root,1,0);
    // Partial creation failure: no event and no dangling visible widget.
    fail_at=2;bgh_menu_update(&root,1,BGH_MENU_CHORD);assert(!g_bgh_menu.visible&&n_objects==1&&!objects[0].present);
    assert(recv(dst,b,sizeof b,MSG_DONTWAIT)<0);fail_at=0;
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_MENU_CHORD);
    assert(g_bgh_menu.visible&&n_objects==4&&files==3);
    assert(recv(dst,b,sizeof b,MSG_DONTWAIT)==16);
    timespec ts{};assert(clock_gettime(CLOCK_MONOTONIC,&ts)==0);auto ms=(uint64_t)ts.tv_sec*1000u+(uint64_t)ts.tv_nsec/1000000u;
    assert(bgh_event_valid(b,16,ms,0));
    auto *base=managed_target(g_bgh_handles[0]),*sel=managed_target(g_bgh_handles[1]),*detail=managed_target(g_bgh_handles[2]);
    assert(base->visible&&sel->visible&&!detail->visible);
    assert(base->x>=0&&base->y>=0&&base->x+base->w<=screen_w&&base->y+base->h<=screen_h);
    float oldx=sel->x;bgh_menu_update(&root,1,BGH_MENU_CHORD);assert(recv(dst,b,sizeof b,MSG_DONTWAIT)<0);
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_RIGHT);assert(sel->x>oldx&&g_bgh_menu.selected==1);
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_CROSS);assert(!base->visible&&!sel->visible&&detail->visible);
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_CIRCLE);assert(base->visible&&sel->visible&&!detail->visible);
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_MENU_CHORD);assert(!base->visible&&!sel->visible&&!detail->visible);
    bgh_menu_update(&root,1,0);bgh_menu_update(&root,1,BGH_MENU_CHORD);assert(base->visible&&recv(dst,b,sizeof b,MSG_DONTWAIT)==16);
    bgh_menu_update(&root,0,0);assert(!base->visible&&!g_bgh_menu.visible);
    bgh_menu_remove(&root);assert(!base->present&&!sel->present&&!detail->present&&g_bgh_handles[0]==0);
    close(dst);close(g_receiver_fd);
    puts("Mock renderer passed: failed setup, real local open event, independent chord, visible state, navigation, detail, close, reopen and scene cleanup");
}
