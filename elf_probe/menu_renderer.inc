/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.7: catalog preview on the proven PUI ImageBox path.
 * No additional hooks, input capture, game addresses or game writes.
 */
struct bgh_menu_state g_bgh_menu{};
std::uint32_t g_bgh_handles[5]{};
unsigned g_bgh_page=BGH_DETAIL_PAGES;
float g_bgh_x=0.0f,g_bgh_y=0.0f,g_bgh_scale=1.0f;
constexpr const char* bgh_menu_ids[]={"id_bgh017_base","id_bgh017_selection","id_bgh017_detail","id_bgh017_row","id_bgh017_blocked"};

void bgh_menu_remove(MonoObject* root) {
    for(auto& h:g_bgh_handles) remove_and_release_handle(root,h);
    g_bgh_page=BGH_DETAIL_PAGES;bgh_menu_reset(&g_bgh_menu);
}
bool bgh_menu_assets_ready() {
    static int state=0;
    if(state!=0)return state==1;
    state=-1;
    if(!g_asset_dir||(std::strcmp(g_asset_dir,"/Temp")!=0&&std::strcmp(g_asset_dir,"/download")!=0)){
        log_line("BGH017 menu assets unavailable: no suitable upstream asset directory");return false;
    }
    for(const auto& a:bgh_assets){
        char path[192];std::snprintf(path,sizeof path,"%s/bgh017_%s",g_asset_dir,a.name);
        if(!write_file_once(path,a.bytes,a.size)){log_line("BGH017 menu asset write failed: %s",a.name);return false;}
    }
    state=1;return true;
}
bool bgh_widget(MonoObject* root,unsigned i,const char* file,float x,float y,float w,float h){
    remove_and_release_handle(root,g_bgh_handles[i]);
    MonoObject* orphan=find_widget(root,bgh_menu_ids[i]);
    if(orphan&&!remove_child(root,orphan))return false;
    char uri[192];std::snprintf(uri,sizeof uri,"file://%s/bgh017_%s",g_asset_dir,file);
    MonoObject* box=create_imagebox(bgh_menu_ids[i],g_bgh_x+x*g_bgh_scale,g_bgh_y+y*g_bgh_scale,w*g_bgh_scale,h*g_bgh_scale,uri,true);
    if(!box)return false;
    set_widget_visible(box,false);
    if(!append_child(root,box))return false;
    if(!replace_managed_handle(g_bgh_handles[i],box)){remove_child(root,box);return false;}
    return true;
}
bool bgh_menu_create(MonoObject* root){
    if(!root||!g_set_vis||!g_set_x||!g_set_y)return false;
    if(managed_target(g_bgh_handles[0])&&managed_target(g_bgh_handles[1]))return true;
    if(!bgh_menu_assets_ready())return false;
    float w=get_widget_float(root,"Width"),h=get_widget_float(root,"Height");
    if(!(w>=640.0f&&w<=8192.0f&&h>=360.0f&&h<=8192.0f)){log_line("BGH017 invalid scene size %.0fx%.0f",w,h);return false;}
    float sx=w*0.76f/BGH_MENU_W,sy=h*0.86f/BGH_MENU_H;
    g_bgh_scale=sx<sy?sx:sy;g_bgh_x=(w-BGH_MENU_W*g_bgh_scale)*0.5f;g_bgh_y=(h-BGH_MENU_H*g_bgh_scale)*0.5f;
    // Main widgets only. Subpage assets are loaded lazily, one page at a time.
    if(!bgh_widget(root,0,"base.png",0,0,BGH_MENU_W,BGH_MENU_H)||
       !bgh_widget(root,1,"selection.png",BGH_CARD_X,BGH_CARD_Y,BGH_CARD_W,BGH_CARD_H))return false;
    log_line("BGH017 menu widgets created: scene %.0fx%.0f scale=%.2f",w,h,g_bgh_scale);return true;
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
        for(unsigned i=2;i<5;i++)remove_and_release_handle(root,g_bgh_handles[i]);
        g_bgh_page=BGH_DETAIL_PAGES;return true;
    }
    if(g_bgh_menu.row>=bgh_row_counts[g_bgh_menu.selected])return false;
    const unsigned page=bgh_menu_page(&g_bgh_menu);
    if(page>=BGH_DETAIL_PAGES)return false;
    if(page!=g_bgh_page||!managed_target(g_bgh_handles[2])){
        for(unsigned i=2;i<5;i++)remove_and_release_handle(root,g_bgh_handles[i]);
        char file[32];std::snprintf(file,sizeof file,"page%u.png",page);
        if(!bgh_widget(root,2,file,0,0,BGH_MENU_W,BGH_MENU_H)||
           !bgh_widget(root,3,"row.png",BGH_ROW_X,BGH_ROW_Y,BGH_ROW_W,BGH_ROW_H)||
           !bgh_widget(root,4,"blocked.png",BGH_MSG_X,BGH_MSG_Y,BGH_MSG_W,BGH_MSG_H))return false;
        g_bgh_page=page;
    }
    auto* body=managed_target(g_bgh_handles[2]);auto* row=managed_target(g_bgh_handles[3]);auto* msg=managed_target(g_bgh_handles[4]);
    if(!body||!row||!msg)return false;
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
    const auto action=bgh_menu_step(&g_bgh_menu,connected,buttons);
    if(action==BGH_NONE)return;
    if((action==BGH_OPEN&&!bgh_menu_create(root))||!bgh_menu_show(root)){
        log_line("BGH017 menu widget setup/show failed; closing preview");bgh_menu_remove(root);return;
    }
    log_line("BGH017 menu action=%u selected=%u visible=%u detail=%u row=%u blocked=%u",static_cast<unsigned>(action),g_bgh_menu.selected,g_bgh_menu.visible,g_bgh_menu.detail,g_bgh_menu.row,g_bgh_menu.blocked);
    if(action==BGH_OPEN)bgh_forward_open();
}
