/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.4.6: Category 1 (Player) live AN/AUS & ON/OFF green toggle badges,
 * live active/total cheat counter (0..8+), bilingual DE/EN, and extended Player log output.
 */
struct bgh_menu_state g_bgh_menu{};
constexpr unsigned BGH_CNT_STATES = 9u;
constexpr unsigned BGH_HOME_BASE_WIDGETS = 6u + 2u * BGH_CNT_STATES;
constexpr unsigned BGH_HOME_SEL_WIDGETS = 4u;
constexpr unsigned BGH_HOME_WIDGETS = BGH_HOME_BASE_WIDGETS + BGH_HOME_SEL_WIDGETS;
constexpr unsigned BGH_P0_BADGE_WIDGETS = 16u;
constexpr unsigned BGH_PAGE_WIDGET_STRIDE = 5u;
constexpr unsigned BGH_WIDGET_COUNT = BGH_HOME_WIDGETS + BGH_P0_BADGE_WIDGETS + BGH_PAGE_WIDGET_STRIDE * BGH_DETAIL_PAGES;
std::uint32_t g_bgh_handles[BGH_WIDGET_COUNT]{};

constexpr unsigned bgh_cnt_slot(unsigned cnt, bool en) {
    unsigned clamped = cnt < BGH_CNT_STATES ? cnt : (BGH_CNT_STATES - 1u);
    return 6u + clamped * 2u + (en ? 1u : 0u);
}
constexpr unsigned bgh_p0_badge_slot(unsigned row_idx, bool en) {
    return BGH_HOME_WIDGETS + row_idx * 2u + (en ? 1u : 0u);
}
constexpr unsigned bgh_page_slot(unsigned page) {
    return BGH_HOME_WIDGETS + BGH_P0_BADGE_WIDGETS + BGH_PAGE_WIDGET_STRIDE * page;
}

unsigned g_bgh_page = BGH_DETAIL_PAGES;
std::uint32_t g_bgh_root_handle{};
struct bgh_status g_bgh_status{};
std::uint64_t g_bgh_session{}, g_bgh_last_poll{}, g_bgh_last_hb{};
int g_bgh_status_fd = -1;
unsigned g_bgh_status_bind_errors = 0;
bool g_bgh_hb_due = false;
float g_bgh_x = 0.0f, g_bgh_y = 0.0f, g_bgh_scale = 1.0f;

static const char* bgh_player_cheat_label(unsigned row_idx, bool en) {
    static const char* const de_names[BGH_PLAYER_ROWS] = {
        "Unendlich Leben",
        "Unendlich Magie",
        "Kein Fallschaden",
        "Unendlich tauchen",
        "Erhoehte Tauchtiefe (20)",
        "Supersprung",
        "Supertempo",
        "Noclip & Flugmodus"
    };
    static const char* const en_names[BGH_PLAYER_ROWS] = {
        "Infinite Health",
        "Infinite Magic",
        "No Fall Damage",
        "Infinite Diving",
        "Increased Dive Depth (20)",
        "Super Jump",
        "Super Speed",
        "Noclip & Fly Mode"
    };
    if (row_idx >= BGH_PLAYER_ROWS) return "Unknown";
    return en ? en_names[row_idx] : de_names[row_idx];
}

static unsigned bgh_home_sel_slot(unsigned selected) {
    if (selected < BGH_HOME_ITEMS) {
        unsigned kind = bgh_home_rects[selected].kind;
        if (kind == BGH_KIND_LANG_DE || kind == BGH_KIND_LANG_EN) return 26u;
        if (selected >= 8u && selected <= 13u) return 25u;
        if (selected == 14u || selected == 15u) return 27u;
    }
    return 24u;
}

void bgh_widget_id(unsigned i, char* id, size_t cap) {
    if (i == 0u) std::snprintf(id, cap, "id_bgh048_base_de");
    else if (i == 1u) std::snprintf(id, cap, "id_bgh048_base_en");
    else if (i == 2u) std::snprintf(id, cap, "id_bgh048_easy_on_de");
    else if (i == 3u) std::snprintf(id, cap, "id_bgh048_easy_on_en");
    else if (i == 4u) std::snprintf(id, cap, "id_bgh048_age_adult_de");
    else if (i == 5u) std::snprintf(id, cap, "id_bgh048_age_adult_en");
    else if (i >= 6u && i < 6u + 2u * BGH_CNT_STATES) {
        unsigned rel = i - 6u;
        std::snprintf(id, cap, "id_bgh048_cnt_%u_%s", rel / 2u, (rel % 2u) ? "en" : "de");
    } else if (i == 24u) std::snprintf(id, cap, "id_bgh048_sel_card");
    else if (i == 25u) std::snprintf(id, cap, "id_bgh048_sel_song");
    else if (i == 26u) std::snprintf(id, cap, "id_bgh048_sel_lang");
    else if (i == 27u) std::snprintf(id, cap, "id_bgh048_sel_foot");
    else if (i >= BGH_HOME_WIDGETS && i < BGH_HOME_WIDGETS + BGH_P0_BADGE_WIDGETS) {
        unsigned rel = i - BGH_HOME_WIDGETS;
        std::snprintf(id, cap, "id_bgh048_p0_on_%u_%s", rel / 2u, (rel % 2u) ? "en" : "de");
    } else {
        unsigned rel = i - (BGH_HOME_WIDGETS + BGH_P0_BADGE_WIDGETS);
        unsigned p = rel / BGH_PAGE_WIDGET_STRIDE;
        unsigned sub = rel % BGH_PAGE_WIDGET_STRIDE;
        static const char* const sub_names[BGH_PAGE_WIDGET_STRIDE] = {
            "body_de", "body_en", "row", "blocked_de", "blocked_en"
        };
        std::snprintf(id, cap, "id_bgh048_p%u_%s", p, sub_names[sub]);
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
    if (g_bgh_menu.visible) { log_line("BGH048 menu hidden; cached=%u", bgh_cached_count()); bgh_hide_widgets(); }
    g_bgh_page = BGH_DETAIL_PAGES;
    bgh_menu_reset(&g_bgh_menu);
}

void bgh_retire_root(MonoObject* replacement) {
    MonoObject* owner = managed_target(g_bgh_root_handle);
    if (!g_bgh_root_handle || !replacement || owner == replacement) return;
    bgh_menu_remove(nullptr);
    unsigned failed = 0, retained = 0;
    for (unsigned j = BGH_WIDGET_COUNT; j > 0u;) {
        auto& h = g_bgh_handles[--j];
        if (auto* w = managed_target(h)) {
            set_widget_visible(w, false);
            if (owner && !remove_child(owner, w)) { ++failed; ++retained; }
        }
        release_managed_handle(h);
    }
    release_managed_handle(g_bgh_root_handle);
    log_line("BGH048 root retired owner=%p replacement=%p detach_failed=%u retained_hidden=%u",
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
        log_line("BGH_HB enter session=%llu visible=%u detail=%u page=%u active=%u",
                 static_cast<unsigned long long>(g_bgh_session), g_bgh_menu.visible, g_bgh_menu.detail,
                 g_bgh_page, bgh_active_cheat_count(&g_bgh_menu));
    }
    if (now >= g_bgh_last_poll && now - g_bgh_last_poll >= 100u) {
        g_bgh_last_poll = now;
        if (g_bgh_status_fd < 0) {
            const int fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (fd >= 0) {
                sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(BGH_STATUS_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
                if (bind(fd, reinterpret_cast<const sockaddr*>(&a), sizeof a) == 0) g_bgh_status_fd = fd;
                else { close(fd); if (++g_bgh_status_bind_errors <= 5) log_line("BGH048 status bind failed"); }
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
        log_line("BGH048 target gate old=%llu new=%llu", static_cast<unsigned long long>(g_bgh_session), static_cast<unsigned long long>(session));
        bgh_menu_remove(nullptr);
        g_bgh_session = session;
    }
}

void bgh_heartbeat(MonoObject* root, int pad_ok, int valid, int conn, std::uint32_t buttons) {
    if (g_bgh_hb_due) {
        log_line("BGH_HB root=%p pad_ok=%d valid=%d conn=%d btn=0x%x vis=%u det=%u page=%u active=%u cached=%u",
                 static_cast<void*>(root), pad_ok, valid, conn, buttons, g_bgh_menu.visible, g_bgh_menu.detail,
                 g_bgh_page, bgh_active_cheat_count(&g_bgh_menu), bgh_cached_count());
    }
}

bool bgh_menu_assets_ready() {
    static bool ready = false;
    if (ready) return true;
    if (!g_asset_dir || (std::strcmp(g_asset_dir, "/Temp") != 0 && std::strcmp(g_asset_dir, "/download") != 0)) {
        log_line("BGH048 menu assets unavailable: no suitable upstream asset directory");
        return false;
    }
    for (const auto& a : bgh_assets) {
        char path[192]; std::snprintf(path, sizeof path, "%s/bgh048_%s", g_asset_dir, a.name);
        if (!write_file_once(path, a.bytes, a.size)) { log_line("BGH048 menu asset write failed: %s", a.name); return false; }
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
        log_line("BGH048 adopted widget index=%u", i);
        return true;
    }
    char uri[192]; std::snprintf(uri, sizeof uri, "file://%s/bgh048_%s", g_asset_dir, file);
    MonoObject* box = create_imagebox(id, g_bgh_x + x * g_bgh_scale, g_bgh_y + y * g_bgh_scale,
                                      w * g_bgh_scale, h * g_bgh_scale, uri, true);
    if (!box) { log_line("BGH048 create_imagebox failed index=%u", i); return false; }
    set_widget_visible(box, false);
    if (!replace_managed_handle(g_bgh_handles[i], box)) {
        log_line("BGH048 handle failed index=%u", i);
        release_managed_handle(g_bgh_handles[i]);
        return false;
    }
    if (!append_child(root, box)) {
        log_line("BGH048 append failed index=%u", i);
        if (find_widget(root, id) != box) release_managed_handle(g_bgh_handles[i]);
        return false;
    }
    return true;
}

bool bgh_p0_badges_create(MonoObject* root) {
    bool ok = true;
    for (unsigned k = 0u; k < BGH_P0_BADGE_WIDGETS; ++k) {
        if (!managed_target(g_bgh_handles[BGH_HOME_WIDGETS + k])) { ok = false; break; }
    }
    if (ok) return true;
    for (unsigned r = 0u; r < BGH_PLAYER_ROWS; ++r) {
        float bx = (float)(BGH_ROW_X + BGH_ROW_W - 143);
        float by = (float)(BGH_ROW_Y + r * (BGH_ROW_H + BGH_ROW_GY) + 8);
        char f_de[32], f_en[32];
        std::snprintf(f_de, sizeof f_de, "p0_on_%u_de.png", r);
        std::snprintf(f_en, sizeof f_en, "p0_on_%u_en.png", r);
        if (!bgh_widget(root, bgh_p0_badge_slot(r, false), f_de, bx, by, 131.0f, 34.0f) ||
            !bgh_widget(root, bgh_p0_badge_slot(r, true),  f_en, bx, by, 131.0f, 34.0f)) return false;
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
    bool all_home = true;
    for (unsigned k = 0u; k < BGH_HOME_WIDGETS; ++k) {
        if (!managed_target(g_bgh_handles[k])) { all_home = false; break; }
    }
    if (all_home) return true;
    if (!bgh_menu_assets_ready()) return false;
    float w = get_widget_float(root, "Width"), h = get_widget_float(root, "Height");
    if (!(w >= 640.0f && w <= 8192.0f && h >= 360.0f && h <= 8192.0f)) {
        log_line("BGH048 invalid scene size %.0fx%.0f", w, h);
        return false;
    }
    float sx = w * 0.76f / BGH_MENU_W, sy = h * 0.86f / BGH_MENU_H;
    g_bgh_scale = sx < sy ? sx : sy;
    g_bgh_x = (w - BGH_MENU_W * g_bgh_scale) * 0.5f;
    g_bgh_y = (h - BGH_MENU_H * g_bgh_scale) * 0.5f;

    if (!bgh_widget(root, 0u, "base_de.png",       0.0f,   0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
        !bgh_widget(root, 1u, "base_en.png",       0.0f,   0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
        !bgh_widget(root, 2u, "easy_on_de.png",   28.0f, 282.0f, 504.0f, 80.0f) ||
        !bgh_widget(root, 3u, "easy_on_en.png",   28.0f, 282.0f, 504.0f, 80.0f) ||
        !bgh_widget(root, 4u, "age_adult_de.png", 548.0f, 191.0f, 504.0f, 80.0f) ||
        !bgh_widget(root, 5u, "age_adult_en.png", 548.0f, 191.0f, 504.0f, 80.0f)) return false;

    for (unsigned c = 0u; c < BGH_CNT_STATES; ++c) {
        char f_de[32], f_en[32];
        std::snprintf(f_de, sizeof f_de, "cnt_%u_de.png", c);
        std::snprintf(f_en, sizeof f_en, "cnt_%u_en.png", c);
        if (!bgh_widget(root, bgh_cnt_slot(c, false), f_de, 678.0f, 37.0f, 140.0f, 31.0f) ||
            !bgh_widget(root, bgh_cnt_slot(c, true),  f_en, 678.0f, 37.0f, 140.0f, 31.0f)) return false;
    }

    if (!bgh_widget(root, 24u, "selection.png",  28.0f, 100.0f, 504.0f, 80.0f) ||
        !bgh_widget(root, 25u, "selection.png",  28.0f, 416.0f, 330.0f, 80.0f) ||
        !bgh_widget(root, 26u, "selection.png", 834.0f,  37.0f, 105.0f, 31.0f) ||
        !bgh_widget(root, 27u, "selection.png",  36.0f, 596.0f,  64.0f, 68.0f)) return false;

    log_line("BGH048 menu widgets ready: scene %.0fx%.0f scale=%.2f active=%u/%u",
             w, h, g_bgh_scale, bgh_active_cheat_count(&g_bgh_menu), BGH_TOTAL_CHEATS);
    return true;
}

bool bgh_page_create(MonoObject* root, unsigned page) {
    const unsigned i = bgh_page_slot(page);
    bool ok = true;
    for (unsigned k = 0u; k < BGH_PAGE_WIDGET_STRIDE; ++k) {
        if (!managed_target(g_bgh_handles[i + k])) { ok = false; break; }
    }
    if (!ok) {
        char file_de[32], file_en[32];
        std::snprintf(file_de, sizeof file_de, "page%u_de.png", page);
        std::snprintf(file_en, sizeof file_en, "page%u_en.png", page);
        if (!bgh_widget(root, i + 0u, file_de,          0.0f, 0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
            !bgh_widget(root, i + 1u, file_en,          0.0f, 0.0f, (float)BGH_MENU_W, (float)BGH_MENU_H) ||
            !bgh_widget(root, i + 2u, "row.png",        (float)BGH_ROW_X, (float)BGH_ROW_Y, (float)BGH_ROW_W, (float)BGH_ROW_H) ||
            !bgh_widget(root, i + 3u, "blocked_de.png", (float)BGH_MSG_X, (float)BGH_MSG_Y, (float)BGH_MSG_W, (float)BGH_MSG_H) ||
            !bgh_widget(root, i + 4u, "blocked_en.png", (float)BGH_MSG_X, (float)BGH_MSG_Y, (float)BGH_MSG_W, (float)BGH_MSG_H)) return false;
    }
    if (page == 0u && !bgh_p0_badges_create(root)) return false;
    log_line("BGH048 cached page=%u widgets=%u/%u", page, bgh_cached_count(), BGH_WIDGET_COUNT);
    return true;
}

static void bgh_hide_home_all() {
    for (unsigned s = 0u; s < BGH_HOME_WIDGETS; ++s) {
        if (auto* w = managed_target(g_bgh_handles[s])) set_widget_visible(w, false);
    }
}

static void bgh_hide_p0_badges() {
    for (unsigned k = 0u; k < BGH_P0_BADGE_WIDGETS; ++k) {
        if (auto* w = managed_target(g_bgh_handles[BGH_HOME_WIDGETS + k])) set_widget_visible(w, false);
    }
}

bool bgh_menu_show(MonoObject* root) {
    MonoObject* base_de = managed_target(g_bgh_handles[0]);
    MonoObject* base_en = managed_target(g_bgh_handles[1]);
    if (!base_de || !base_en || !g_set_vis || !g_set_x || !g_set_y) return false;
    if (g_bgh_menu.selected >= BGH_HOME_ITEMS) return false;
    const bool en = (g_bgh_menu.lang != 0u);
    const bool grid = g_bgh_menu.visible && !g_bgh_menu.detail;
    const bool detail = g_bgh_menu.visible && g_bgh_menu.detail;
    if (!detail) {
        if (g_bgh_page < BGH_DETAIL_PAGES) {
            unsigned i = bgh_page_slot(g_bgh_page);
            for (unsigned j = i; j < i + BGH_PAGE_WIDGET_STRIDE; j++) {
                if (auto* w = managed_target(g_bgh_handles[j])) set_widget_visible(w, false);
            }
        }
        bgh_hide_p0_badges();
        g_bgh_page = BGH_DETAIL_PAGES;
        bgh_hide_home_all();
        if (grid) {
            set_widget_visible(en ? base_en : base_de, true);
            if (g_bgh_menu.easy_active) {
                if (auto* w = managed_target(g_bgh_handles[en ? 3u : 2u])) set_widget_visible(w, true);
            }
            if (g_bgh_menu.age_adult) {
                if (auto* w = managed_target(g_bgh_handles[en ? 5u : 4u])) set_widget_visible(w, true);
            }
            unsigned cnt = bgh_active_cheat_count(&g_bgh_menu);
            if (auto* w = managed_target(g_bgh_handles[bgh_cnt_slot(cnt, en)])) set_widget_visible(w, true);

            const unsigned sel_idx = g_bgh_menu.selected;
            const unsigned slot = bgh_home_sel_slot(sel_idx);
            MonoObject* sel = managed_target(g_bgh_handles[slot]);
            if (!sel) return false;
            set_widget_xy(sel,
                          g_bgh_x + bgh_home_rects[sel_idx].x * g_bgh_scale,
                          g_bgh_y + bgh_home_rects[sel_idx].y * g_bgh_scale);
            set_widget_visible(sel, true);
        }
        return true;
    }
    unsigned cat = bgh_home_rects[g_bgh_menu.selected].category;
    if (cat >= BGH_MENU_ITEMS || g_bgh_menu.row >= bgh_row_counts[cat]) return false;
    const unsigned page = bgh_page_starts[cat] + g_bgh_menu.row / BGH_ROWS_PER_PAGE;
    if (page >= BGH_DETAIL_PAGES || !bgh_page_create(root, page)) return false;
    if (g_bgh_page != page && g_bgh_page < BGH_DETAIL_PAGES) {
        unsigned old = bgh_page_slot(g_bgh_page);
        for (unsigned j = old; j < old + BGH_PAGE_WIDGET_STRIDE; j++) {
            if (auto* w = managed_target(g_bgh_handles[j])) set_widget_visible(w, false);
        }
    }
    const unsigned i = bgh_page_slot(page);
    auto* body_de = managed_target(g_bgh_handles[i + 0u]);
    auto* body_en = managed_target(g_bgh_handles[i + 1u]);
    auto* row     = managed_target(g_bgh_handles[i + 2u]);
    auto* msg_de  = managed_target(g_bgh_handles[i + 3u]);
    auto* msg_en  = managed_target(g_bgh_handles[i + 4u]);
    if (!body_de || !body_en || !row || !msg_de || !msg_en) return false;
    bgh_hide_home_all();
    bgh_hide_p0_badges();
    set_widget_xy(row,
                  g_bgh_x + BGH_ROW_X * g_bgh_scale,
                  g_bgh_y + (BGH_ROW_Y + (g_bgh_menu.row % BGH_ROWS_PER_PAGE) * (BGH_ROW_H + BGH_ROW_GY)) * g_bgh_scale);
    set_widget_visible(body_de, !en);
    set_widget_visible(body_en, en);
    set_widget_visible(row, true);
    if (page == 0u) {
        for (unsigned r = 0u; r < BGH_PLAYER_ROWS; ++r) {
            if (g_bgh_menu.player_toggles[r]) {
                unsigned bslot = bgh_p0_badge_slot(r, en);
                if (auto* bw = managed_target(g_bgh_handles[bslot])) set_widget_visible(bw, true);
            }
        }
    }
    set_widget_visible(msg_de, g_bgh_menu.blocked != 0 && !en);
    set_widget_visible(msg_en, g_bgh_menu.blocked != 0 && en);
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

static unsigned bgh048_player_mask(const struct bgh_menu_state* m) {
    unsigned mask = 0u;
    for (unsigned i = 0u; i < BGH_PLAYER_ROWS; ++i) {
        if (m->player_toggles[i]) mask |= (1u << i);
    }
    return mask;
}

static const char* bgh048_probe_domain(unsigned row) {
    switch (row) {
        case 0u: return "life_params(comp+0x2b8->+0x1c10/+0x1c18)";
        case 1u: return "magic_meter(comp+0x358 vt=0x84b6dfc0 +0x1bb0 key=0x76b18200)";
        case 2u: return "fall_state(entity+0x270->comp+0x320 move)";
        case 3u: return "dive_air(comp->water_air_meter)";
        case 4u: return "dive_depth_target20(comp->dive_depth_cap)";
        case 5u: return "jump_vel_y(wrapper=move-0x1d50 +0x1d50->vel_y)";
        case 6u: return "speed_vel_xz(wrapper=move-0x1d50 +0x1d50->vel_xz)";
        default: return "flight_noclip(entity+0x270->comp->pos_xyz)";
    }
}

static const char* bgh048_probe_action_hint(unsigned row, unsigned state_on) {
    if (row == 0u) return state_on ? "send_request_id=1_health_refill" : "clear_toggle_id=1_health";
    if (row == 1u) return state_on ? "send_request_id=2_magic_refill" : "clear_toggle_id=2_magic";
    if (!state_on) return "probe_disarmed_no_write";
    switch (row) {
        case 2u: return "probe_armed_read_fall_damage_flag";
        case 3u: return "probe_armed_read_dive_air_state";
        case 4u: return "probe_armed_read_dive_depth_target_20";
        case 5u: return "probe_armed_read_jump_y_velocity";
        case 6u: return "probe_armed_read_move_xz_speed";
        default: return "probe_armed_read_pos_xyz_noclip_state";
    }
}

void bgh_menu_update(MonoObject* root, int connected, std::uint32_t buttons) {
    if (!root) { if (g_bgh_menu.visible) bgh_menu_remove(nullptr); return; }
    bgh_retire_root(root);
    if (!g_bgh_session) { if (g_bgh_menu.visible) bgh_menu_remove(root); return; }
    const auto action = bgh_menu_step(&g_bgh_menu, connected, buttons);
    if (action == BGH_NONE) return;
    log_line("BGH048 action begin=%u selected=%u detail=%u row=%u active=%u/%u",
             static_cast<unsigned>(action), g_bgh_menu.selected, g_bgh_menu.detail, g_bgh_menu.row,
             bgh_active_cheat_count(&g_bgh_menu), BGH_TOTAL_CHEATS);
    if ((action == BGH_OPEN && !bgh_menu_create(root)) || !bgh_menu_show(root)) {
        log_line("BGH048 menu widget setup/show failed; hiding preview; cache retained for retry");
        bgh_hide_widgets();
        bgh_menu_remove(root);
        return;
    }
    const bool en = (g_bgh_menu.lang != 0u);
    if (g_bgh_menu.detail && bgh_home_rects[g_bgh_menu.selected].category == 0u && g_bgh_menu.row < BGH_PLAYER_ROWS) {
        unsigned r = g_bgh_menu.row;
        unsigned st = g_bgh_menu.player_toggles[r];
        const char* state_str = st ? (en ? "ON" : "AN") : (en ? "OFF" : "AUS");
        const unsigned pmask = bgh048_player_mask(&g_bgh_menu);
        std::uint64_t now_ms = 0;
        const int clock_ok = bgh_now_ms(now_ms) ? 1 : 0;
        const std::uint64_t live_sess = clock_ok ? bgh_status_live(&g_bgh_status, now_ms) : 0ull;
        const int sess_match = (g_bgh_session != 0ull && live_sess == g_bgh_session) ? 1 : 0;
        log_line("BGH048 PLAYER_DIAG row=%u name=\"%s\" state=%s(%u) pmask=0x%02x active_total=%u/%u session=%llu live_session=%llu sess_match=%d",
                 r, bgh_player_cheat_label(r, en), state_str, st, pmask,
                 bgh_active_cheat_count(&g_bgh_menu), BGH_TOTAL_CHEATS,
                 static_cast<unsigned long long>(g_bgh_session),
                 static_cast<unsigned long long>(live_sess), sess_match);
        const char* mode_str = (r == 0u || r == 1u) ? "REFILL_REQUEST" : "READ_PROBE_READY";
        log_line("BGH048 PLAYER_PROBE row=%u mode=%s state=%s domain=\"%s\" next_step=\"%s\" fd_ready=%d session=%llu",
                 r, mode_str, state_str, bgh048_probe_domain(r), bgh048_probe_action_hint(r, st),
                 (g_receiver_fd >= 0) ? 1 : 0, static_cast<unsigned long long>(g_bgh_session));
    }
    log_line("BGH048 menu action=%u selected=%u visible=%u detail=%u row=%u blocked=%u lang=%u easy=%u age=%u active=%u/%u",
             static_cast<unsigned>(action), g_bgh_menu.selected, g_bgh_menu.visible, g_bgh_menu.detail,
             g_bgh_menu.row, g_bgh_menu.blocked, g_bgh_menu.lang, g_bgh_menu.easy_active, g_bgh_menu.age_adult,
             bgh_active_cheat_count(&g_bgh_menu), BGH_TOTAL_CHEATS);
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
            log_line("BGH048 refill request id=%u sent=%d (not execution proof)", id, sent == sizeof packet ? 1 : 0);
        } else {
            log_line("BGH048 refill request rejected: no fresh target or socket");
        }
    }
}
