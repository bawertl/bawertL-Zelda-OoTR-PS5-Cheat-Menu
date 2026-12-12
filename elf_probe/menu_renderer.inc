/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.4.4: 16-item V0.4.3 home navigation and detail page preview
 * on the PUI ImageBox path. No additional hooks, game writes, or eboot edits.
 */
struct bgh_menu_state g_bgh_menu{};
constexpr unsigned BGH_HOME_SEL_WIDGETS = 4u;
constexpr unsigned BGH_WIDGET_COUNT = 2u + BGH_HOME_SEL_WIDGETS + 3u * BGH_DETAIL_PAGES;
std::uint32_t g_bgh_handles[BGH_WIDGET_COUNT]{};
constexpr unsigned bgh_page_slot(unsigned page) { return 2u + BGH_HOME_SEL_WIDGETS + 3u * page; }
unsigned g_bgh_page = BGH_DETAIL_PAGES;
std::uint32_t g_bgh_root_handle{};
struct bgh_status g_bgh_status{};
std::uint64_t g_bgh_session{}, g_bgh_last_poll{}, g_bgh_last_hb{};
int g_bgh_status_fd = -1;
unsigned g_bgh_status_bind_errors = 0;
bool g_bgh_hb_due = false;
float g_bgh_x = 0.0f, g_bgh_y = 0.0f, g_bgh_scale = 1.0f;

static unsigned bgh_home_sel_slot(unsigned selected) {
    if (selected < BGH_HOME_ITEMS) {
        unsigned kind = bgh_home_rects[selected].kind;
        if (kind == BGH_KIND_LANG_DE || kind == BGH_KIND_LANG_EN) return 3u;
        if (selected >= 8u && selected <= 13u) return 2u;
        if (selected == 14u || selected == 15u) return 4u;
    }
    return 1u;
}

void bgh_widget_id(unsigned i, char* id, size_t cap) {
    if (i == 0u) std::snprintf(id, cap, "id_bgh044_base");
    else if (i == 1u) std::snprintf(id, cap, "id_bgh044_sel_card");
    else if (i == 2u) std::snprintf(id, cap, "id_bgh044_sel_song");
    else if (i == 3u) std::snprintf(id, cap, "id_bgh044_sel_lang");
    else if (i == 4u) std::snprintf(id, cap, "id_bgh044_sel_foot");
    else {
        unsigned p = (i - 2u - BGH_HOME_SEL_WIDGETS) / 3u;
        unsigned sub = (i - 2u - BGH_HOME_SEL_WIDGETS) % 3u;
        std::snprintf(id, cap, "id_bgh044_p%u_%s", p, sub == 0u ? "body" : (sub == 1u ? "row" : "blocked"));
    }
}

unsigned bgh_cached_count() {
    unsigned n = 0;
    for (auto h : g_bgh_handles) if (h) ++n;
    return n;
}

void bgh_hide_widgets() {
    for (auto h : g_bgh_handles) if (auto* w = managed_target(h)) set_widget_visible(w, false);
}

void bgh_menu_remove(MonoObject*) {
    if (g_bgh_menu.visible) { log_line("BGH044 menu hidden; cached=%u", bgh_cached_count()); bgh_hide_widgets(); }
    g_bgh_page = BGH_DETAIL_PAGES;
    bgh_menu_reset(&g_bgh_menu);
}

void bgh_retire_root(MonoObject* replacement) {
    MonoObject* owner = managed_target(g_bgh_root_handle);
    if (!g_bgh_root_handle || !replacement || owner == replacement) return;
    bgh_menu_remove(nullptr);
    unsigned failed = 0, retained = 0;
    for (unsigned group = 0; group <= BGH_DETAIL_PAGES; group++) {
        const unsigned begin = group ? bgh_page_slot(group - 1) : 0u;
        const unsigned count = group ? 3u : (1u + BGH_HOME_SEL_WIDGETS);
        bool keep = false;
        for (unsigned j = begin + count; j > begin;) {
            auto& h = g_bgh_handles[--j];
            if (auto* w = managed_target(h)) {
                set_widget_visible(w, false);
                if (!keep && owner && !remove_child(owner, w)) { ++failed; keep = true; }
                if (keep) ++retained;
            }
            release_managed_handle(h);
        }
    }
    release_managed_handle(g_bgh_root_handle);
    log_line("BGH044 root retired owner=%p replacement=%p detach_failed=%u retained_hidden=%u",
             static_cast<void*>(owner), static_cast<void*>(replacement), failed, retained);
}

bool bgh_now_ms(std::uint64_t& ms) {
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0 || ts.tv_sec < 0) return false;
    ms = static_cast<std::uint64_t>(ts.tv_sec) * 1000u + static_cast<std::uint64_t>(ts.tv_nsec) / 1000000u;
    return true;
}

void bgh_poll_status() {
    std::uint64_t now = 0;
    if (!bgh_now_ms(now)) { if (g_bgh_session) bgh_menu_remove(nullptr); g_bgh_session = 0; return; }
    g_bgh_hb_due = now >= g_bgh_last_hb && now - g_bgh_last_hb >= 5000u;
    if (g_bgh_hb_due) {
        g_bgh_last_hb = now;
        log_line("BGH_HB enter session=%llu visible=%u detail=%u page=%u",
                 static_cast<unsigned long long>(g_bgh_session), g_bgh_menu.visible, g_bgh_menu.detail, g_bgh_page);
    }
    if (now >= g_bgh_last_poll && now - g_bgh_last_poll >= 100u) {
        g_bgh_last_poll = now;
        if (g_bgh_status_fd < 0) {
            const int fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (fd >= 0) {
                sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(BGH_STATUS_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
                if (bind(fd, reinterpret_cast<const sockaddr*>(&a), sizeof a) == 0) g_bgh_status_fd = fd;
                else { close(fd); if (++g_bgh_status_bind_errors <= 5) log_line("BGH044 status bind failed"); }
            }
        }
        if (g_bgh_status_fd >= 0) for (unsigned i = 0; i < 16; ++i) {
            unsigned char b[BGH_STATUS_SIZE + 1]; sockaddr_in src{}; socklen_t nsrc = sizeof src;
            const auto n = recvfrom(g_bgh_status_fd, b, sizeof b, MSG_DONTWAIT, reinterpret_cast<sockaddr*>(&src), &nsrc);
            if (n < 0) break;
            if (nsrc >= sizeof src && src.sin_family == AF_INET && src.sin_addr.s_addr == htonl(INADDR_LOOPBACK) && src.sin_port == htons(BGH_STATUS_SOURCE_PORT))
                (void)bgh_status_accept(&g_bgh_status, b, static_cast<size_t>(n), now);
        }
    }
    const auto session = bgh_status_live(&g_bgh_status, now);
    if (session != g_bgh_session) {
        log_line("BGH044 target gate old=%llu new=%llu", static_cast<unsigned long long>(g_bgh_session), static_cast<unsigned long long>(session));
        bgh_menu_remove(nullptr);
        g_bgh_session = session;
    }
}

void bgh_heartbeat(MonoObject* root, int pad_ok, int valid, int conn, std::uint32_t buttons) {
    if (g_bgh_hb_due) {
        log_line("BGH_HB root=%p pad_ok=%d valid=%d conn=%d btn=0x%x vis=%u det=%u page=%u cached=%u",
                 static_cast<void*>(root), pad_ok, valid, conn, buttons, g_bgh_menu.visible, g_bgh_menu.detail, g_bgh_page, bgh_cached_count());
    }
}

bool bgh_menu_assets_ready() {
    static bool ready = false;
    if (ready) return true;
    if (!g_asset_dir || (std::strcmp(g_asset_dir, "/Temp") != 0 && std::strcmp(g_asset_dir, "/download") != 0)) {
        log_line("BGH044 menu assets unavailable: no suitable upstream asset directory");
        return false;
    }
    for (const auto& a : bgh_assets) {
        char path[192]; std::snprintf(path, sizeof path, "%s/bgh044_%s", g_asset_dir, a.name);
        if (!write_file_once(path, a.bytes, a.size)) { log_line("BGH044 menu asset write failed: %s", a.name); return false; }
    }
    ready = true;
    return true;
}

bool bgh_widget(MonoObject* root, unsigned i, const char* file, float x, float y, float w, float h) {
    if (i >= BGH_WIDGET_COUNT) return false;
    if (managed_target(g_bgh_handles[i])) return true;
    char id[48]; bgh_widget_id(i, id, sizeof id);
    if (auto* existing = find_widget(root, id)) {
        set_widget_visible(existing, false);
        if (!replace_managed_handle(g_bgh_handles[i], existing)) {
            release_managed_handle(g_bgh_handles[i]);
            return false;
        }
        log_line("BGH044 adopted widget index=%u", i);
        return true;
    }
    char uri[192]; std::snprintf(uri, sizeof uri, "file://%s/bgh044_%s", g_asset_dir, file);
    MonoObject* box = create_imagebox(id, g_bgh_x + x * g_bgh_scale, g_bgh_y + y * g_bgh_scale,
                                      w * g_bgh_scale, h * g_bgh_scale, uri, true);
    if (!box) { log_line("BGH044 create_imagebox failed index=%u", i); return false; }
    set_widget_visible(box, false);
    if (!replace_managed_handle(g_bgh_handles[i], box)) {
        log_line("BGH044 handle failed index=%u", i);
        release_managed_handle(g_bgh_handles[i]);
        return false;
    }
    if (!append_child(root, box)) {
        log_line("BGH044 append failed index=%u", i);
        if (find_widget(root, id) != box) release_managed_handle(g_bgh_handles[i]);
        return false;
    }
    return true;
}

bool bgh_menu_create(MonoObject* root) {
    if (!root || !g_set_vis || !g_set_x || !g_set_y) return false;
    if (!g_bgh_root_handle && !replace_managed_handle(g_bgh_root_handle, root)) {
        release_managed_handle(g_bgh_root_handle);
        return false;
    }
    if (managed_target(g_bgh_root_handle) != root) return false;
    if (managed_target(g_bgh_handles[0]) && managed_target(g_bgh_handles[1]) &&
        managed_target(g_bgh_handles[2]) && managed_target(g_bgh_handles[3]) && managed_target(g_bgh_handles[4])) return true;
    if (!bgh_menu_assets_ready()) return false;
    float w = get_widget_float(root, "Width"), h = get_widget_float(root, "Height");
    if (!(w >= 640.0f && w <= 8192.0f && h >= 360.0f && h <= 8192.0f)) {
        log_line("BGH044 invalid scene size %.0fx%.0f", w, h);
        return false;
    }
    float sx = w * 0.76f / BGH_MENU_W, sy = h * 0.86f / BGH_MENU_H;
    g_bgh_scale = sx < sy ? sx : sy;
    g_bgh_x = (w - BGH_MENU_W * g_bgh_scale) * 0.5f;
    g_bgh_y = (h - BGH_MENU_H * g_bgh_scale) * 0.5f;
    if (!bgh_widget(root, 0u, "base.png", 0.0f, 0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
        !bgh_widget(root, 1u, "selection.png", 28.0f, 100.0f, 504.0f, 80.0f) ||
        !bgh_widget(root, 2u, "selection.png", 28.0f, 416.0f, 330.0f, 80.0f) ||
        !bgh_widget(root, 3u, "selection.png", 834.0f, 37.0f, 105.0f, 31.0f) ||
        !bgh_widget(root, 4u, "selection.png", 36.0f, 596.0f, 64.0f, 68.0f)) return false;
    log_line("BGH044 menu widgets ready: scene %.0fx%.0f scale=%.2f", w, h, g_bgh_scale);
    return true;
}

bool bgh_page_create(MonoObject* root, unsigned page) {
    const unsigned i = bgh_page_slot(page);
    if (managed_target(g_bgh_handles[i]) && managed_target(g_bgh_handles[i + 1]) && managed_target(g_bgh_handles[i + 2])) return true;
    char file[32]; std::snprintf(file, sizeof file, "page%u.png", page);
    if (!bgh_widget(root, i, file, 0.0f, 0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
        !bgh_widget(root, i + 1u, "row.png", (float)BGH_ROW_X, (float)BGH_ROW_Y, (float)BGH_ROW_W, (float)BGH_ROW_H) ||
        !bgh_widget(root, i + 2u, "blocked.png", (float)BGH_MSG_X, (float)BGH_MSG_Y, (float)BGH_MSG_W, (float)BGH_MSG_H)) return false;
    log_line("BGH044 cached page=%u widgets=%u/%u", page, bgh_cached_count(), BGH_WIDGET_COUNT);
    return true;
}

static void bgh_hide_home_selections() {
    for (unsigned s = 1u; s <= BGH_HOME_SEL_WIDGETS; ++s) {
        if (auto* w = managed_target(g_bgh_handles[s])) set_widget_visible(w, false);
    }
}

bool bgh_menu_show(MonoObject* root) {
    MonoObject* base = managed_target(g_bgh_handles[0]);
    if (!base || !g_set_vis || !g_set_x || !g_set_y) return false;
    if (g_bgh_menu.selected >= BGH_HOME_ITEMS) return false;
    const bool grid = g_bgh_menu.visible && !g_bgh_menu.detail;
    const bool detail = g_bgh_menu.visible && g_bgh_menu.detail;
    if (!detail) {
        if (g_bgh_page < BGH_DETAIL_PAGES) {
            unsigned i = bgh_page_slot(g_bgh_page);
            for (unsigned j = i; j < i + 3; j++) if (auto* w = managed_target(g_bgh_handles[j])) set_widget_visible(w, false);
        }
        g_bgh_page = BGH_DETAIL_PAGES;
        bgh_hide_home_selections();
        if (grid) {
            const unsigned sel_idx = g_bgh_menu.selected;
            const unsigned slot = bgh_home_sel_slot(sel_idx);
            MonoObject* sel = managed_target(g_bgh_handles[slot]);
            if (!sel) return false;
            set_widget_xy(sel,
                          g_bgh_x + bgh_home_rects[sel_idx].x * g_bgh_scale,
                          g_bgh_y + bgh_home_rects[sel_idx].y * g_bgh_scale);
            set_widget_visible(sel, true);
        }
        set_widget_visible(base, grid);
        return true;
    }
    unsigned cat = bgh_home_rects[g_bgh_menu.selected].category;
    if (cat >= BGH_MENU_ITEMS || g_bgh_menu.row >= bgh_row_counts[cat]) return false;
    const unsigned page = bgh_page_starts[cat] + g_bgh_menu.row / BGH_ROWS_PER_PAGE;
    if (page >= BGH_DETAIL_PAGES || !bgh_page_create(root, page)) return false;
    if (g_bgh_page != page && g_bgh_page < BGH_DETAIL_PAGES) {
        unsigned old = bgh_page_slot(g_bgh_page);
        for (unsigned j = old; j < old + 3; j++) if (auto* w = managed_target(g_bgh_handles[j])) set_widget_visible(w, false);
    }
    const unsigned i = bgh_page_slot(page);
    auto* body = managed_target(g_bgh_handles[i]);
    auto* row = managed_target(g_bgh_handles[i + 1u]);
    auto* msg = managed_target(g_bgh_handles[i + 2u]);
    if (!body || !row || !msg) return false;
    set_widget_visible(base, false);
    bgh_hide_home_selections();
    set_widget_xy(row,
                  g_bgh_x + BGH_ROW_X * g_bgh_scale,
                  g_bgh_y + (BGH_ROW_Y + (g_bgh_menu.row % BGH_ROWS_PER_PAGE) * (BGH_ROW_H + BGH_ROW_GY)) * g_bgh_scale);
    set_widget_visible(body, true);
    set_widget_visible(row, true);
    set_widget_visible(msg, g_bgh_menu.blocked != 0);
    g_bgh_page = page;
    return true;
}

void bgh_forward_open() {
    if (g_receiver_fd < 0) return;
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0 || ts.tv_sec < 0) return;
    unsigned char event[BGH_EVENT_SIZE];
    bgh_event_encode(event, static_cast<std::uint64_t>(ts.tv_sec) * 1000u + static_cast<std::uint64_t>(ts.tv_nsec) / 1000000u);
    sockaddr_in dest{}; dest.sin_family = AF_INET; dest.sin_port = htons(BGH_BRIDGE_PORT); dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    (void)sendto(g_receiver_fd, event, sizeof event, MSG_DONTWAIT, reinterpret_cast<const sockaddr*>(&dest), sizeof dest);
}

void bgh_menu_update(MonoObject* root, int connected, std::uint32_t buttons) {
    if (!root) { if (g_bgh_menu.visible) bgh_menu_remove(nullptr); return; }
    bgh_retire_root(root);
    if (!g_bgh_session) { if (g_bgh_menu.visible) bgh_menu_remove(root); return; }
    const auto action = bgh_menu_step(&g_bgh_menu, connected, buttons);
    if (action == BGH_NONE) return;
    log_line("BGH044 action begin=%u selected=%u detail=%u row=%u",
             static_cast<unsigned>(action), g_bgh_menu.selected, g_bgh_menu.detail, g_bgh_menu.row);
    if ((action == BGH_OPEN && !bgh_menu_create(root)) || !bgh_menu_show(root)) {
        log_line("BGH044 menu widget setup/show failed; hiding preview; cache retained for retry");
        bgh_hide_widgets();
        bgh_menu_remove(root);
        return;
    }
    log_line("BGH044 menu action=%u selected=%u visible=%u detail=%u row=%u blocked=%u lang=%u",
             static_cast<unsigned>(action), g_bgh_menu.selected, g_bgh_menu.visible, g_bgh_menu.detail,
             g_bgh_menu.row, g_bgh_menu.blocked, g_bgh_menu.lang);
    if (action == BGH_OPEN) bgh_forward_open();
    if (action == BGH_REQUEST) {
        std::uint64_t now = 0;
        unsigned cat = bgh_home_rects[g_bgh_menu.selected].category;
        unsigned id = (cat < BGH_MENU_ITEMS) ? bgh_action_id(cat, g_bgh_menu.row) : 0u;
        if (g_receiver_fd >= 0 && id && bgh_now_ms(now) && bgh_status_live(&g_bgh_status, now) == g_bgh_session) {
            unsigned char packet[BGH_ACTION_SIZE];
            bgh_action_encode(packet, now, g_bgh_session, id);
            sockaddr_in dest{}; dest.sin_family = AF_INET; dest.sin_port = htons(BGH_STATUS_SOURCE_PORT); dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            const auto sent = sendto(g_receiver_fd, packet, sizeof packet, MSG_DONTWAIT, reinterpret_cast<const sockaddr*>(&dest), sizeof dest);
            log_line("BGH044 refill request id=%u sent=%d (not execution proof)", id, sent == sizeof packet ? 1 : 0);
        } else {
            log_line("BGH044 refill request rejected: no fresh target or socket");
        }
    }
}
