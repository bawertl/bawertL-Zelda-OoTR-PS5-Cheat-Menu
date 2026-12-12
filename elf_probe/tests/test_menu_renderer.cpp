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
struct MonoObject {char name[48]{};char uri[192]{};MonoObject* owner=nullptr;bool visible=false;float x=0,y=0,w=0,h=0;unsigned order=0;};
static MonoObject objects[1024]{};static MonoObject* pinned_root=nullptr;
static unsigned n_objects=0,files=0,fail_at=0,append_fail_at=0,handle_fail_at=0,remove_calls=0,append_calls=0,order=0;
static bool remove_fails=true,asset_fail_once=true,append_after_attach=false;static const char* remove_fail_name=nullptr;
static int g_receiver_fd=-1;
static const char* g_asset_dir="/Temp";
static uint64_t fake_ms=10000;
static int mock_clock(clockid_t, timespec* ts){ts->tv_sec=fake_ms/1000;ts->tv_nsec=(fake_ms%1000)*1000000;return 0;}
static bool g_set_vis=true,g_set_x=true,g_set_y=true;
static float screen_w=1920,screen_h=1080;
static void log_line(const char*,...) {}
static bool write_file_once(const char* path,const unsigned char* bytes,unsigned len){assert(std::strncmp(path,"/Temp/bgh026_",13)==0);assert(len>8&&bytes[0]==0x89);if(asset_fail_once){asset_fail_once=false;return false;}files++;return true;}
static MonoObject* managed_target(std::uint32_t h){return h==1000?pinned_root:h&&h<=n_objects?&objects[h-1]:nullptr;}
static bool remove_child(MonoObject* root,MonoObject* o){++remove_calls;assert(root&&o&&o->owner==root);if(remove_fails||(remove_fail_name&&!std::strcmp(remove_fail_name,o->name)))return false;o->owner=nullptr;o->visible=false;return true;}
static MonoObject* find_widget(MonoObject* root,const char* name){MonoObject* found=nullptr;for(unsigned i=0;i<n_objects;i++)if(objects[i].owner==root&&!std::strcmp(objects[i].name,name)){assert(!found);found=&objects[i];}return found;}
static float get_widget_float(MonoObject*,const char* key){return !std::strcmp(key,"Width")?screen_w:screen_h;}
static MonoObject* create_imagebox(const char* name,float x,float y,float w,float h,const char* uri,bool strict){
    assert(strict&&std::strncmp(uri,"file:///Temp/bgh026_",19)==0);assert(n_objects<1024);if(fail_at==n_objects+1)return nullptr;
    auto& o=objects[n_objects++];std::snprintf(o.name,sizeof o.name,"%s",name);std::snprintf(o.uri,sizeof o.uri,"%s",uri);o.x=x;o.y=y;o.w=w;o.h=h;return &o;
}
static void set_widget_visible(MonoObject* o,bool v){assert(o);o->visible=v;}
static void set_widget_xy(MonoObject* o,float x,float y){assert(o);o->x=x;o->y=y;}
static bool append_child(MonoObject* root,MonoObject* o){++append_calls;assert(!o->owner&&!find_widget(root,o->name));if(append_fail_at==append_calls&&!append_after_attach)return false;o->owner=root;o->order=++order;return append_fail_at!=append_calls;}
static void release_managed_handle(std::uint32_t& h){if(h==1000)pinned_root=nullptr;h=0;}
static bool replace_managed_handle(std::uint32_t& h,MonoObject* o){
    for(unsigned i=0;i<n_objects;i++)if(o==&objects[i]){if(handle_fail_at==i+1)return false;h=i+1;return true;}
    pinned_root=o;h=1000;return true;
}
#define clock_gettime mock_clock
#include "../menu_renderer.inc"
#undef clock_gettime
static unsigned present(MonoObject* root){unsigned n=0;for(unsigned i=0;i<n_objects;i++)n+=objects[i].owner==root;return n;}
static unsigned visible(){unsigned n=0;for(unsigned i=0;i<n_objects;i++)n+=objects[i].visible;return n;}
static void assert_page(unsigned p,bool blocked=false){
    assert(g_bgh_page==p&&g_bgh_menu.visible&&g_bgh_menu.detail);
    const unsigned i=bgh_page_slot(p);auto* body=managed_target(g_bgh_handles[i]);auto* row=managed_target(g_bgh_handles[i+1]);auto* msg=managed_target(g_bgh_handles[i+2]);
    assert(body&&row&&msg&&body->visible&&row->visible&&msg->visible==blocked);
    assert(body->order<row->order&&row->order<msg->order);
    unsigned selected_on=0;
    for(unsigned j=0;j<BGH_ROWS_PER_PAGE;j++){
        const unsigned r=(g_bgh_menu.row/BGH_ROWS_PER_PAGE)*BGH_ROWS_PER_PAGE+j;
        bool on=r<bgh_row_counts[g_bgh_menu.selected]&&g_bgh_menu.switches[g_bgh_menu.selected][r];
        auto* sw=managed_target(g_bgh_handles[i+3+j]);
        assert(!on||(sw&&sw->visible&&sw->owner==body->owner));
        if(sw)assert(sw->visible==on);
        selected_on+=on;
    }
    assert(body->owner==row->owner&&row->owner==msg->owner&&visible()==2u+blocked+selected_on);
    char path[32];std::snprintf(path,sizeof path,"page%u.png",p);assert(std::strstr(body->uri,path));
}
int main(){
    MonoObject root{},root2{};MonoObject* current=&root;
    g_receiver_fd=socket(AF_INET,SOCK_DGRAM,0);assert(g_receiver_fd>=0);
    int dst=socket(AF_INET,SOCK_DGRAM,0);assert(dst>=0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    a.sin_port=htons(BGH_OVERLAY_PORT);assert(bind(g_receiver_fd,(sockaddr*)&a,sizeof a)==0);
    a.sin_port=htons(BGH_BRIDGE_PORT);assert(bind(dst,(sockaddr*)&a,sizeof a)==0);
    unsigned char b[17]{};
    auto tap=[&](uint32_t buttons){bgh_menu_update(current,1,0);bgh_menu_update(current,1,buttons);};
    auto opened=[&](){assert(g_bgh_menu.visible&&recv(dst,b,sizeof b,MSG_DONTWAIT)==16);uint64_t ms=0;assert(bgh_now_ms(ms)&&bgh_event_valid(b,16,ms,0));};
    auto no_event=[&](){assert(recv(dst,b,sizeof b,MSG_DONTWAIT)<0);};
    tap(BGH_MENU_CHORD);assert(n_objects==0); // fail closed without status
    int status_src=socket(AF_INET,SOCK_DGRAM,0);assert(status_src>=0);
    a.sin_port=htons(BGH_STATUS_SOURCE_PORT);assert(bind(status_src,(sockaddr*)&a,sizeof a)==0);
    a.sin_port=htons(BGH_STATUS_PORT);
    auto send_status=[&](uint64_t token){fake_ms+=1000;uint64_t now=0;assert(bgh_now_ms(now));unsigned char packet[BGH_STATUS_SIZE];bgh_status_encode(packet,now,token);assert(sendto(status_src,packet,sizeof packet,0,(sockaddr*)&a,sizeof a)==sizeof packet);g_bgh_last_poll=0;bgh_poll_status();};
    bgh_poll_status();assert(g_bgh_status_fd>=0);
    send_status(1);assert(g_bgh_session==1);
    tap(6);assert(n_objects==0);
    // Hardware regression: RemoveChild ALWAYS fails. No removal in any
    // navigation, error retry, close, disconnect, or target loss path.
    tap(BGH_MENU_CHORD);assert(!g_bgh_menu.visible&&n_objects==0&&files==0);no_event();
    fail_at=2;tap(BGH_MENU_CHORD);assert(!g_bgh_menu.visible&&n_objects==1&&present(&root)==1&&visible()==0&&remove_calls==0);no_event();fail_at=0;
    tap(BGH_MENU_CHORD);opened();assert(n_objects==2&&files==5+BGH_DETAIL_PAGES);
    auto *base=managed_target(g_bgh_handles[0]),*sel=managed_target(g_bgh_handles[1]);
    assert(base->visible&&sel->visible&&present(&root)==2&&visible()==2);
    assert(base->x>=0&&base->y>=0&&base->x+base->w<=screen_w&&base->y+base->h<=screen_h);
    float oldx=sel->x;bgh_menu_update(&root,1,BGH_MENU_CHORD);no_event();
    tap(BGH_RIGHT);assert(sel->x>oldx&&g_bgh_menu.selected==1);
    tap(BGH_CROSS);assert_page(1);auto* row=managed_target(g_bgh_handles[bgh_page_slot(1)+1]);float oldy=row->y;
    tap(BGH_DOWN);assert(row->y>oldy);tap(BGH_CROSS);assert_page(1,false);no_event();
    {unsigned char packet[BGH_ACTION_SIZE];uint64_t last=0,now=0;assert(bgh_now_ms(now));assert(recv(status_src,packet,sizeof packet,MSG_DONTWAIT)==sizeof packet);assert(bgh_action_accept(packet,sizeof packet,now,g_bgh_session,&last)==BGH_BOMBS);}
    tap(BGH_UP);assert_page(1);tap(BGH_CIRCLE);assert(visible()==2&&base->visible&&sel->visible);
    tap(BGH_DOWN);tap(BGH_DOWN);assert(g_bgh_menu.selected==5);tap(BGH_CROSS);assert_page(5);
    // Exact real-console failure: DOWN from zero-based row 7 to 8.
    for(unsigned j=0;j<7;j++)tap(BGH_DOWN);
    assert(g_bgh_menu.row==7);tap(BGH_DOWN);assert(g_bgh_menu.row==8);assert_page(6);assert(remove_calls==0);
    tap(BGH_UP);assert_page(5);tap(BGH_DOWN);assert_page(6);tap(BGH_CROSS);assert_page(6,true);no_event();
    tap(BGH_LEFT);assert_page(5);
    for(unsigned j=0;j<3;j++){tap(BGH_RIGHT);}assert_page(8);tap(BGH_CROSS);assert_page(8,true);tap(BGH_CROSS);assert_page(8,true);
    for(unsigned j=0;j<3;j++){tap(BGH_LEFT);}assert_page(5);
    unsigned created=n_objects,appended=append_calls;
    for(unsigned cycle=0;cycle<30;cycle++){
        for(unsigned j=0;j<3;j++)tap(BGH_RIGHT);
        assert_page(8);tap(BGH_CROSS);assert_page(8,true);no_event();
        for(unsigned j=0;j<3;j++)tap(BGH_LEFT);
        assert_page(5);assert(n_objects==created&&append_calls==appended&&remove_calls==0);
    }
    tap(BGH_MENU_CHORD);assert(visible()==0);tap(BGH_MENU_CHORD);opened();assert(n_objects==created);
    // Partial page build: handle failure on row, then append failure on
    // row. The body stays hidden and reused on a successful retry.
    handle_fail_at=n_objects+2;tap(BGH_CROSS);assert(!g_bgh_menu.visible&&visible()==0&&remove_calls==0);no_event();handle_fail_at=0;
    auto* cached_body=managed_target(g_bgh_handles[bgh_page_slot(0)]);assert(cached_body&&cached_body->owner==&root);
    tap(BGH_MENU_CHORD);opened();append_fail_at=append_calls+1;tap(BGH_CROSS);assert(!g_bgh_menu.visible&&visible()==0&&remove_calls==0);append_fail_at=0;
    tap(BGH_MENU_CHORD);opened();append_after_attach=true;append_fail_at=append_calls+1;tap(BGH_CROSS);assert(!g_bgh_menu.visible&&visible()==0&&remove_calls==0);append_fail_at=0;append_after_attach=false;
    auto* cached_row=managed_target(g_bgh_handles[bgh_page_slot(0)+1]);assert(cached_row&&cached_row->owner==&root);
    tap(BGH_MENU_CHORD);opened();tap(BGH_CROSS);assert_page(0);assert(managed_target(g_bgh_handles[bgh_page_slot(0)])==cached_body&&managed_target(g_bgh_handles[bgh_page_slot(0)+1])==cached_row);
    tap(BGH_CIRCLE);
    // Every category and page, while the RemoveChild mock still fails.
    unsigned detail_cats=0;
    for(unsigned cat=0;cat<BGH_MENU_ITEMS;cat++){
        tap(BGH_MENU_CHORD);tap(BGH_MENU_CHORD);opened();
        for(unsigned j=0;j<cat/2;j++)tap(BGH_DOWN);
        if(cat%2)tap(BGH_RIGHT);
        assert(g_bgh_menu.selected==cat);
        if(bgh_is_one_push_tile(cat)){
            const bool before=g_bgh_menu.switches[cat][0];
            for(unsigned pass=0;pass<2;pass++){
                tap(BGH_CROSS);assert(!g_bgh_menu.detail&&g_bgh_menu.visible&&visible()==2);no_event();
                assert(g_bgh_menu.switches[cat][0]==(pass?before:!before));
                unsigned char packet[BGH_ACTION_SIZE];assert(recv(status_src,packet,sizeof packet,MSG_DONTWAIT)==sizeof packet);
            }
            continue;
        }
        detail_cats++;
        tap(BGH_CROSS);
        for(unsigned r=0;r<bgh_row_counts[cat];r++){
            assert(g_bgh_menu.row==r);
            unsigned page=bgh_page_starts[cat]+r/BGH_ROWS_PER_PAGE;
            const unsigned id=bgh_action_id(cat,r);
            const bool before=g_bgh_menu.switches[cat][r];
            for(unsigned pass=0;pass<2;pass++){
                tap(BGH_CROSS);assert_page(page,!id);no_event();
                assert(g_bgh_menu.switches[cat][r]==(pass?before:!before));
                if(id){unsigned char packet[BGH_ACTION_SIZE];assert(recv(status_src,packet,sizeof packet,MSG_DONTWAIT)==sizeof packet);}
                else {unsigned char packet[BGH_ACTION_SIZE];assert(recv(status_src,packet,sizeof packet,MSG_DONTWAIT)<0);}
            }
            if(r+1<bgh_row_counts[cat])tap(BGH_DOWN);
        }
        tap(BGH_CIRCLE);assert(visible()==2);
    }
    const unsigned full_cached=bgh_cached_count();assert(full_cached>=2&&full_cached<=BGH_WIDGET_COUNT&&present(&root)==full_cached&&remove_calls==0);
    created=n_objects;appended=append_calls;
    bgh_menu_update(&root,0,0);assert(visible()==0&&!g_bgh_menu.visible);
    tap(BGH_MENU_CHORD);opened();bgh_menu_remove(nullptr);assert(visible()==0&&g_bgh_root_handle);
    tap(BGH_MENU_CHORD);opened();fake_ms+=BGH_STATUS_MAX_AGE_MS+1;g_bgh_last_poll=0;bgh_poll_status();
    assert(!g_bgh_session&&!g_bgh_menu.visible&&visible()==0&&present(&root)==full_cached&&g_bgh_root_handle);
    tap(BGH_MENU_CHORD);no_event();send_status(2);
    // Held chord after new session must not reopen until released.
    bgh_menu_update(&root,1,BGH_MENU_CHORD);assert(!g_bgh_menu.visible);
    tap(BGH_MENU_CHORD);opened();send_status(0);assert(visible()==0&&!g_bgh_session);
    send_status(3);tap(BGH_MENU_CHORD);opened();assert(n_objects==created&&append_calls==appended&&remove_calls==0);
    // Actual root change: all detaches fail, old widgets hidden. Returning
    // to the old root adopts them, never duplicates or reorders them.
    current=&root2;bgh_menu_update(current,1,0);assert(!g_bgh_root_handle&&visible()==0&&present(&root)==full_cached);
    assert(remove_calls==1+(BGH_DETAIL_PAGES-(BGH_MENU_ITEMS-detail_cats)));tap(BGH_MENU_CHORD);opened();tap(BGH_CROSS);assert_page(0);
    current=&root;bgh_menu_update(current,1,0);assert(visible()==0);created=n_objects;
    tap(BGH_MENU_CHORD);opened();tap(BGH_CROSS);assert_page(0);assert(n_objects==created&&present(&root)==full_cached);
    // Mixed cleanup: reverse order preserves surviving prefix of each group.
    remove_fails=false;remove_fail_name="id_bgh026_p0_row";
    current=&root2;bgh_menu_update(current,1,0);assert(visible()==0);
    assert(find_widget(&root,"id_bgh026_p0_body")&&find_widget(&root,"id_bgh026_p0_row")&&!find_widget(&root,"id_bgh026_p0_blocked"));
    current=&root;bgh_menu_update(current,1,0);tap(BGH_MENU_CHORD);opened();tap(BGH_CROSS);assert_page(0);
    send_status(0);assert(visible()==0);close(status_src);close(g_bgh_status_fd);close(dst);close(g_receiver_fd);
    puts("Mock renderer passed: hardware RemoveChild failure, 7->8 boundary, all 79 ON/OFF rows, all 13 pages, 30 cycles, stable cache, local previews, partial create/handle/append failures, root adoption and status expiry/restart");
}
