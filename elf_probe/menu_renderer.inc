/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.6: diagnostic overlay on the existing PUI ImageBox path.
 * This file is included only by the upstream renderer, inside its namespace.
 * No additional hooks, input capture, game addresses or game writes.
 */
struct bgh_menu_state g_bgh_menu{};
std::uint32_t g_bgh_handles[3]{};
float g_bgh_x=0.0f,g_bgh_y=0.0f,g_bgh_scale=1.0f;
constexpr const char* bgh_menu_ids[]={"id_bgh016_base","id_bgh016_selection","id_bgh016_detail"};
constexpr const char* bgh_menu_files[]={"base.png","selection.png","detail.png"};

void bgh_menu_remove(MonoObject* root) {
    for (auto& h:g_bgh_handles) remove_and_release_handle(root,h);
    bgh_menu_reset(&g_bgh_menu);
}

bool bgh_menu_assets_ready() {
    static int state=0;
    if (state!=0) return state==1;
    state=-1;
    // The verified upstream path writes its own sprites here already. Do not
    // use /data (upstream warns of a hang) or enlarge the tiny /system_tmp.
    if (!g_asset_dir || (std::strcmp(g_asset_dir,"/Temp")!=0 &&
                         std::strcmp(g_asset_dir,"/download")!=0)) {
        log_line("BGH016 menu assets unavailable: no suitable upstream asset directory");
        return false;
    }
    const unsigned char* data[]={bgh_png_base,bgh_png_selection,bgh_png_detail};
    const unsigned sizes[]={sizeof bgh_png_base,sizeof bgh_png_selection,sizeof bgh_png_detail};
    for (unsigned i=0;i<3;i++) {
        char path[192];
        std::snprintf(path,sizeof path,"%s/bgh016_%s",g_asset_dir,bgh_menu_files[i]);
        if (!write_file_once(path,data[i],sizes[i])) {
            log_line("BGH016 menu asset write failed index=%u",i);
            return false;
        }
    }
    state=1;
    return true;
}

bool bgh_menu_create(MonoObject* root) {
    if (!root || !g_set_vis || !g_set_x || !g_set_y) return false;
    if (managed_target(g_bgh_handles[0]) && managed_target(g_bgh_handles[1]) &&
        managed_target(g_bgh_handles[2])) return true;
    // Cleanup partial handles and same-name stale widgets before rebuilding.
    // Preserve the pure state of the chord that opened the menu.
    for (unsigned i=0;i<3;i++) {
        remove_and_release_handle(root,g_bgh_handles[i]);
        MonoObject* orphan=find_widget(root,bgh_menu_ids[i]);
        if (orphan && !remove_child(root,orphan)) return false;
    }
    if (!bgh_menu_assets_ready()) return false;
    float w=get_widget_float(root,"Width"),h=get_widget_float(root,"Height");
    // NaN and invalid/unreasonable scene sizes fail closed.
    if (!(w>=640.0f && w<=8192.0f && h>=360.0f && h<=8192.0f)) {
        log_line("BGH016 invalid scene size %.0fx%.0f",w,h);
        return false;
    }
    float sx=w*0.72f/BGH_MENU_W,sy=h*0.82f/BGH_MENU_H;
    g_bgh_scale=sx<sy?sx:sy;
    g_bgh_x=(w-BGH_MENU_W*g_bgh_scale)*0.5f;
    g_bgh_y=(h-BGH_MENU_H*g_bgh_scale)*0.5f;
    for (unsigned i=0;i<3;i++) {
        char uri[192];
        std::snprintf(uri,sizeof uri,"file://%s/bgh016_%s",g_asset_dir,bgh_menu_files[i]);
        const bool sel=i==1;
        float x=g_bgh_x+(sel?BGH_CARD_X*g_bgh_scale:0.0f);
        float y=g_bgh_y+(sel?BGH_CARD_Y*g_bgh_scale:0.0f);
        MonoObject* box=create_imagebox(bgh_menu_ids[i],x,y,
                         (sel?BGH_CARD_W:BGH_MENU_W)*g_bgh_scale,
                         (sel?BGH_CARD_H:BGH_MENU_H)*g_bgh_scale,uri,true);
        if (!box) { bgh_menu_remove(root); return false; }
        set_widget_visible(box,false);
        if (!append_child(root,box)) { bgh_menu_remove(root); return false; }
        if (!replace_managed_handle(g_bgh_handles[i],box)) {
            remove_child(root,box);bgh_menu_remove(root);return false;
        }
    }
    log_line("BGH016 menu widgets created: scene %.0fx%.0f scale=%.2f",w,h,g_bgh_scale);
    return true;
}

bool bgh_menu_show() {
    MonoObject* base=managed_target(g_bgh_handles[0]);
    MonoObject* sel=managed_target(g_bgh_handles[1]);
    MonoObject* detail=managed_target(g_bgh_handles[2]);
    if (!base || !sel || !detail || !g_set_vis || !g_set_x || !g_set_y) return false;
    const unsigned index=g_bgh_menu.selected;
    if (index>=BGH_MENU_ITEMS) return false;
    const bool grid=g_bgh_menu.visible && !g_bgh_menu.detail;
    if (grid) set_widget_xy(sel,
        g_bgh_x+(BGH_CARD_X+(index%BGH_MENU_COLS)*(BGH_CARD_W+BGH_CARD_GX))*g_bgh_scale,
        g_bgh_y+(BGH_CARD_Y+(index/BGH_MENU_COLS)*(BGH_CARD_H+BGH_CARD_GY))*g_bgh_scale);
    set_widget_visible(base,grid);
    set_widget_visible(sel,grid);
    set_widget_visible(detail,g_bgh_menu.visible && g_bgh_menu.detail);
    return true;
}

void bgh_forward_open() {
    // Same local, nonblocking socket and bounded event format as V0.1.4.
    // This signals widget setup/show, not independently verified pixels.
    if (g_receiver_fd<0) return;
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC,&ts)!=0 || ts.tv_sec<0) return;
    unsigned char event[BGH_EVENT_SIZE];
    bgh_event_encode(event,static_cast<std::uint64_t>(ts.tv_sec)*1000u+
                           static_cast<std::uint64_t>(ts.tv_nsec)/1000000u);
    sockaddr_in dest{};
    dest.sin_family=AF_INET;dest.sin_port=htons(BGH_BRIDGE_PORT);
    dest.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    (void)sendto(g_receiver_fd,event,sizeof event,MSG_DONTWAIT,
                 reinterpret_cast<const sockaddr*>(&dest),sizeof dest);
}

void bgh_menu_update(MonoObject* root,int connected,std::uint32_t buttons) {
    const auto action=bgh_menu_step(&g_bgh_menu,connected,buttons);
    if (action==BGH_NONE) return;
    if ((action==BGH_OPEN && !bgh_menu_create(root)) || !bgh_menu_show()) {
        log_line("BGH016 menu widget setup/show failed; closing diagnostic UI");
        bgh_menu_remove(root);
        return;
    }
    log_line("BGH016 menu action=%u selected=%u visible=%u detail=%u",
             static_cast<unsigned>(action),g_bgh_menu.selected,g_bgh_menu.visible,g_bgh_menu.detail);
    if (action==BGH_OPEN) bgh_forward_open();
}
