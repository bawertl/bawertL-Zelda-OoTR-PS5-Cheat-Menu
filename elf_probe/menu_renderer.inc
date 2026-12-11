/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.8: catalog preview on the proven PUI ImageBox path.
 * No additional hooks, input capture, game addresses or game writes.
 */
struct bgh_menu_state g_bgh_menu{};
std::uint32_t g_bgh_handles[5]{};
unsigned g_bgh_page=BGH_DETAIL_PAGES;
std::uint32_t g_bgh_root_handle{};
struct bgh_status g_bgh_status{};
std::uint64_t g_bgh_session{},g_bgh_last_poll{},g_bgh_last_hb{};
int g_bgh_status_fd=-1;
unsigned g_bgh_status_bind_errors=0;
bool g_bgh_hb_due=false;
float g_bgh_x=0.0f,g_bgh_y=0.0f,g_bgh_scale=1.0f;
constexpr const char* bgh_menu_ids[]={"id_bgh018_base","id_bgh018_selection","id_bgh018_detail","id_bgh018_row","id_bgh018_blocked"};

void bgh_menu_remove(MonoObject* root) {
    // Pin the owning root rather than retaining a raw managed pointer.
    // The supplied root can be null or refer to a replacement scene.
    MonoObject* owner=managed_target(g_bgh_root_handle);
    if(owner||g_bgh_menu.visible||g_bgh_handles[0]){
        log_line("BGH018 cleanup supplied=%p owner=%p",static_cast<void*>(root),static_cast<void*>(owner));
        for(auto& h:g_bgh_handles){
            if(auto* w=managed_target(h)){
                if(g_set_vis)set_widget_visible(w,false);
                if(owner&&!remove_child(owner,w))log_line("BGH018 cleanup RemoveChild failed; widget hidden");
            }
            release_managed_handle(h);
        }
        release_managed_handle(g_bgh_root_handle);
    }
    g_bgh_page=BGH_DETAIL_PAGES;bgh_menu_reset(&g_bgh_menu);
}
bool bgh_now_ms(std::uint64_t& ms){
    timespec ts{};if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0||ts.tv_sec<0)return false;
    ms=static_cast<std::uint64_t>(ts.tv_sec)*1000u+static_cast<std::uint64_t>(ts.tv_nsec)/1000000u;return true;
}
void bgh_poll_status(){
    std::uint64_t now=0;
    if(!bgh_now_ms(now)){if(g_bgh_session)bgh_menu_remove(nullptr);g_bgh_session=0;return;}
    g_bgh_hb_due=now>=g_bgh_last_hb&&now-g_bgh_last_hb>=5000u;
    if(g_bgh_hb_due){g_bgh_last_hb=now;log_line("BGH_HB enter session=%llu visible=%u detail=%u page=%u",static_cast<unsigned long long>(g_bgh_session),g_bgh_menu.visible,g_bgh_menu.detail,g_bgh_page);}
    if(now>=g_bgh_last_poll&&now-g_bgh_last_poll>=100u){
        g_bgh_last_poll=now;
        if(g_bgh_status_fd<0){
            const int fd=socket(AF_INET,SOCK_DGRAM,0);
            if(fd>=0){sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(BGH_STATUS_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
                if(bind(fd,reinterpret_cast<const sockaddr*>(&a),sizeof a)==0)g_bgh_status_fd=fd;
                else {close(fd);if(++g_bgh_status_bind_errors<=5)log_line("BGH018 status bind failed");}
            }
        }
        if(g_bgh_status_fd>=0)for(unsigned i=0;i<16;++i){
            unsigned char b[BGH_STATUS_SIZE+1];sockaddr_in src{};socklen_t nsrc=sizeof src;
            const auto n=recvfrom(g_bgh_status_fd,b,sizeof b,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&src),&nsrc);
            if(n<0)break;
            if(nsrc>=sizeof src&&src.sin_family==AF_INET&&src.sin_addr.s_addr==htonl(INADDR_LOOPBACK)&&src.sin_port==htons(BGH_STATUS_SOURCE_PORT))
                (void)bgh_status_accept(&g_bgh_status,b,static_cast<size_t>(n),now);
        }
    }
    const auto session=bgh_status_live(&g_bgh_status,now);
    if(session!=g_bgh_session){
        log_line("BGH018 target gate old=%llu new=%llu",static_cast<unsigned long long>(g_bgh_session),static_cast<unsigned long long>(session));
        bgh_menu_remove(nullptr);g_bgh_session=session;
    }
}
void bgh_heartbeat(MonoObject* root,int pad_ok,int valid,int conn,std::uint32_t buttons){
    if(g_bgh_hb_due)log_line("BGH_HB root=%p pad_ok=%d valid=%d conn=%d btn=0x%x vis=%u det=%u page=%u",static_cast<void*>(root),pad_ok,valid,conn,buttons,g_bgh_menu.visible,g_bgh_menu.detail,g_bgh_page);
}
bool bgh_menu_assets_ready() {
    static int state=0;
    if(state!=0)return state==1;
    state=-1;
    if(!g_asset_dir||(std::strcmp(g_asset_dir,"/Temp")!=0&&std::strcmp(g_asset_dir,"/download")!=0)){
        log_line("BGH018 menu assets unavailable: no suitable upstream asset directory");return false;
    }
    for(const auto& a:bgh_assets){
        char path[192];std::snprintf(path,sizeof path,"%s/bgh018_%s",g_asset_dir,a.name);
        if(!write_file_once(path,a.bytes,a.size)){log_line("BGH018 menu asset write failed: %s",a.name);return false;}
    }
    state=1;return true;
}
bool bgh_widget(MonoObject* root,unsigned i,const char* file,float x,float y,float w,float h){
    remove_and_release_handle(root,g_bgh_handles[i]);
    MonoObject* orphan=find_widget(root,bgh_menu_ids[i]);
    if(orphan&&!remove_child(root,orphan))return false;
    char uri[192];std::snprintf(uri,sizeof uri,"file://%s/bgh018_%s",g_asset_dir,file);
    MonoObject* box=create_imagebox(bgh_menu_ids[i],g_bgh_x+x*g_bgh_scale,g_bgh_y+y*g_bgh_scale,w*g_bgh_scale,h*g_bgh_scale,uri,true);
    if(!box){log_line("BGH018 create_imagebox failed index=%u",i);return false;}
    set_widget_visible(box,false);
    if(!append_child(root,box)){log_line("BGH018 append failed index=%u",i);return false;}
    if(!replace_managed_handle(g_bgh_handles[i],box)){log_line("BGH018 handle failed index=%u",i);remove_child(root,box);return false;}
    return true;
}
bool bgh_menu_create(MonoObject* root){
    if(!root||!g_set_vis||!g_set_x||!g_set_y)return false;
    if(!replace_managed_handle(g_bgh_root_handle,root))return false;
    if(managed_target(g_bgh_handles[0])&&managed_target(g_bgh_handles[1]))return true;
    if(!bgh_menu_assets_ready())return false;
    float w=get_widget_float(root,"Width"),h=get_widget_float(root,"Height");
    if(!(w>=640.0f&&w<=8192.0f&&h>=360.0f&&h<=8192.0f)){log_line("BGH018 invalid scene size %.0fx%.0f",w,h);return false;}
    float sx=w*0.76f/BGH_MENU_W,sy=h*0.86f/BGH_MENU_H;
    g_bgh_scale=sx<sy?sx:sy;g_bgh_x=(w-BGH_MENU_W*g_bgh_scale)*0.5f;g_bgh_y=(h-BGH_MENU_H*g_bgh_scale)*0.5f;
    // Main widgets only. Subpage assets are loaded lazily, one page at a time.
    if(!bgh_widget(root,0,"base.png",0,0,BGH_MENU_W,BGH_MENU_H)||
       !bgh_widget(root,1,"selection.png",BGH_CARD_X,BGH_CARD_Y,BGH_CARD_W,BGH_CARD_H))return false;
    log_line("BGH018 menu widgets created: scene %.0fx%.0f scale=%.2f",w,h,g_bgh_scale);return true;
}
bool bgh_menu_show(MonoObject* root){
    MonoObject* base=managed_target(g_bgh_handles[0]);MonoObject* sel=managed_target(g_bgh_handles[1]);
    if(!base||!sel||!g_set_vis||!g_set_x||!g_set_y)return false;
    if(g_bgh_menu.selected>=BGH_MENU_ITEMS)return false;
    const bool grid=g_bgh_menu.visible&&!g_bgh_menu.detail;
    const bool detail=g_bgh_menu.visible&&g_bgh_menu.detail;
    if(grid){
        const unsigned i=g_bgh_menu.selected;
        set_widget_xy(sel,g_bgh_x+(BGH_CARD_X+(i%BGH_MENU_COLS)*(BGH_CARD_W+BGH_CARD_GX))*g_bgh_scale,
                      g_bgh_y+(BGH_CARD_Y+(i/BGH_MENU_COLS)*(BGH_CARD_H+BGH_CARD_GY))*g_bgh_scale);
    }
    set_widget_visible(base,grid);set_widget_visible(sel,grid);
    if(!detail){
        // Preserve the last page and selection/status widgets while hidden.
        for(unsigned i=2;i<5;i++)if(auto* w=managed_target(g_bgh_handles[i]))set_widget_visible(w,false);
        return true;
    }
    if(g_bgh_menu.row>=bgh_row_counts[g_bgh_menu.selected])return false;
    const unsigned page=bgh_menu_page(&g_bgh_menu);
    if(page>=BGH_DETAIL_PAGES)return false;
    if(page!=g_bgh_page||!managed_target(g_bgh_handles[2])){
        // Keep row and message allocated, reattach them above the new body.
        // Hide before removal, and retain GC handles across the reordering.
        for(unsigned i=3;i<5;i++)if(auto* w=managed_target(g_bgh_handles[i])){
            set_widget_visible(w,false);
            if(!remove_child(root,w)){log_line("BGH018 reorder detach failed index=%u",i);return false;}
        }
        if(auto* old=managed_target(g_bgh_handles[2])){
            set_widget_visible(old,false);
            if(!remove_child(root,old)){log_line("BGH018 page detach failed");return false;}
            release_managed_handle(g_bgh_handles[2]);
        }
        char file[32];std::snprintf(file,sizeof file,"page%u.png",page);
        if(!bgh_widget(root,2,file,0,0,BGH_MENU_W,BGH_MENU_H))return false;
        for(unsigned i=3;i<5;i++){
            if(auto* w=managed_target(g_bgh_handles[i])){
                if(!append_child(root,w)){log_line("BGH018 reorder append failed index=%u",i);return false;}
            }else if(!bgh_widget(root,i,i==3?"row.png":"blocked.png",i==3?BGH_ROW_X:BGH_MSG_X,i==3?BGH_ROW_Y:BGH_MSG_Y,i==3?BGH_ROW_W:BGH_MSG_W,i==3?BGH_ROW_H:BGH_MSG_H))return false;
        }
        g_bgh_page=page;
    }
    auto* body=managed_target(g_bgh_handles[2]);auto* row=managed_target(g_bgh_handles[3]);auto* msg=managed_target(g_bgh_handles[4]);
    if(!body||!row||!msg){log_line("BGH018 missing detail handles");return false;}
    set_widget_xy(row,g_bgh_x+BGH_ROW_X*g_bgh_scale,g_bgh_y+(BGH_ROW_Y+(g_bgh_menu.row%BGH_ROWS_PER_PAGE)*(BGH_ROW_H+BGH_ROW_GY))*g_bgh_scale);
    set_widget_visible(body,true);set_widget_visible(row,true);set_widget_visible(msg,g_bgh_menu.blocked!=0);return true;
}
void bgh_forward_open(){
    // Only the existing local menu-open event. No command, action or button stream.
    if(g_receiver_fd<0)return;
    timespec ts{};if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0||ts.tv_sec<0)return;
    unsigned char event[BGH_EVENT_SIZE];bgh_event_encode(event,static_cast<std::uint64_t>(ts.tv_sec)*1000u+static_cast<std::uint64_t>(ts.tv_nsec)/1000000u);
    sockaddr_in dest{};dest.sin_family=AF_INET;dest.sin_port=htons(BGH_BRIDGE_PORT);dest.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    (void)sendto(g_receiver_fd,event,sizeof event,MSG_DONTWAIT,reinterpret_cast<const sockaddr*>(&dest),sizeof dest);
}
void bgh_menu_update(MonoObject* root,int connected,std::uint32_t buttons){
    if(!g_bgh_session){if(g_bgh_root_handle)bgh_menu_remove(root);return;}
    if(g_bgh_root_handle&&managed_target(g_bgh_root_handle)!=root)bgh_menu_remove(root);
    const auto action=bgh_menu_step(&g_bgh_menu,connected,buttons);
    if(action==BGH_NONE)return;
    log_line("BGH018 action begin=%u selected=%u detail=%u row=%u",static_cast<unsigned>(action),g_bgh_menu.selected,g_bgh_menu.detail,g_bgh_menu.row);
    if((action==BGH_OPEN&&!bgh_menu_create(root))||!bgh_menu_show(root)){
        log_line("BGH018 menu widget setup/show failed; closing preview");bgh_menu_remove(root);return;
    }
    log_line("BGH018 menu action=%u selected=%u visible=%u detail=%u row=%u blocked=%u",static_cast<unsigned>(action),g_bgh_menu.selected,g_bgh_menu.visible,g_bgh_menu.detail,g_bgh_menu.row,g_bgh_menu.blocked);
    if(action==BGH_OPEN)bgh_forward_open();
}
