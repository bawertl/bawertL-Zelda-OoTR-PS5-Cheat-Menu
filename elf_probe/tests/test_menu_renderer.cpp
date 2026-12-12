/* SPDX-License-Identifier: GPL-3.0-only
 * Host mock of V0.4.5 renderer, not a substitute for PS5/PUI hardware testing. */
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

struct MonoObject {
    char name[48]{};
    char uri[192]{};
    MonoObject* owner = nullptr;
    bool visible = false;
    float x = 0, y = 0, w = 0, h = 0;
    unsigned order = 0;
};

static MonoObject objects[256]{};
static MonoObject* pinned_root = nullptr;
static unsigned n_objects = 0, files = 0, fail_at = 0, append_fail_at = 0, handle_fail_at = 0, remove_calls = 0, append_calls = 0, order = 0;
static bool remove_fails = true, asset_fail_once = false, append_after_attach = false;
static const char* remove_fail_name = nullptr;
static int g_receiver_fd = -1;
static const char* g_asset_dir = "/Temp";
static uint64_t fake_ms = 10000;
static int mock_clock(clockid_t, timespec* ts) {
    ts->tv_sec = fake_ms / 1000;
    ts->tv_nsec = (fake_ms % 1000) * 1000000;
    return 0;
}
static bool g_set_vis = true, g_set_x = true, g_set_y = true;
static float screen_w = 1920, screen_h = 1080;
static void log_line(const char*, ...) {}
static bool write_file_once(const char* path, const unsigned char* bytes, unsigned len) {
    assert(std::strncmp(path, "/Temp/bgh045_", 13) == 0);
    assert(len > 8 && bytes[0] == 0x89);
    if (asset_fail_once) { asset_fail_once = false; return false; }
    files++;
    return true;
}
static MonoObject* managed_target(std::uint32_t h) {
    return h == 1000 ? pinned_root : (h && h <= n_objects ? &objects[h - 1] : nullptr);
}
static bool remove_child(MonoObject* root, MonoObject* o) {
    ++remove_calls;
    assert(root && o && o->owner == root);
    if (remove_fails || (remove_fail_name && !std::strcmp(remove_fail_name, o->name))) return false;
    o->owner = nullptr;
    o->visible = false;
    return true;
}
static MonoObject* find_widget(MonoObject* root, const char* name) {
    MonoObject* found = nullptr;
    for (unsigned i = 0; i < n_objects; i++) {
        if (objects[i].owner == root && !std::strcmp(objects[i].name, name)) {
            assert(!found);
            found = &objects[i];
        }
    }
    return found;
}
static float get_widget_float(MonoObject*, const char* key) {
    return !std::strcmp(key, "Width") ? screen_w : screen_h;
}
static MonoObject* create_imagebox(const char* name, float x, float y, float w, float h, const char* uri, bool strict) {
    assert(strict && std::strncmp(uri, "file:///Temp/bgh045_", 19) == 0);
    assert(n_objects < 256);
    if (fail_at == n_objects + 1) return nullptr;
    auto& o = objects[n_objects++];
    std::snprintf(o.name, sizeof o.name, "%s", name);
    std::snprintf(o.uri, sizeof o.uri, "%s", uri);
    o.x = x; o.y = y; o.w = w; o.h = h;
    return &o;
}
static void set_widget_visible(MonoObject* o, bool v) { assert(o); o->visible = v; }
static void set_widget_xy(MonoObject* o, float x, float y) { assert(o); o->x = x; o->y = y; }
static bool append_child(MonoObject* root, MonoObject* o) {
    ++append_calls;
    assert(!o->owner && !find_widget(root, o->name));
    if (append_fail_at == append_calls && !append_after_attach) return false;
    o->owner = root;
    o->order = ++order;
    return append_fail_at != append_calls;
}
static void release_managed_handle(std::uint32_t& h) { if (h == 1000) pinned_root = nullptr; h = 0; }
static bool replace_managed_handle(std::uint32_t& h, MonoObject* o) {
    for (unsigned i = 0; i < n_objects; i++) if (o == &objects[i]) { if (handle_fail_at == i + 1) return false; h = i + 1; return true; }
    pinned_root = o;
    h = 1000;
    return true;
}

#define clock_gettime mock_clock
#include "../menu_renderer.inc"
#undef clock_gettime

int main() {
    MonoObject root{};
    MonoObject* current = &root;
    g_receiver_fd = socket(AF_INET, SOCK_DGRAM, 0); assert(g_receiver_fd >= 0);
    int dst = socket(AF_INET, SOCK_DGRAM, 0); assert(dst >= 0);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(BGH_OVERLAY_PORT); assert(bind(g_receiver_fd, (sockaddr*)&a, sizeof a) == 0);
    a.sin_port = htons(BGH_BRIDGE_PORT); assert(bind(dst, (sockaddr*)&a, sizeof a) == 0);
    unsigned char b[17]{};

    auto tap = [&](uint32_t buttons) { bgh_menu_update(current, 1, 0); bgh_menu_update(current, 1, buttons); };
    int status_src = socket(AF_INET, SOCK_DGRAM, 0); assert(status_src >= 0);
    a.sin_port = htons(BGH_STATUS_SOURCE_PORT); assert(bind(status_src, (sockaddr*)&a, sizeof a) == 0);
    a.sin_port = htons(BGH_STATUS_PORT);
    auto send_status = [&](uint64_t token) {
        fake_ms += 1000;
        uint64_t now = 0;
        assert(bgh_now_ms(now));
        unsigned char packet[BGH_STATUS_SIZE];
        bgh_status_encode(packet, now, token);
        assert(sendto(status_src, packet, sizeof packet, 0, (sockaddr*)&a, sizeof a) == sizeof packet);
        g_bgh_last_poll = 0;
        bgh_poll_status();
    };
    bgh_poll_status();
    send_status(1);

    tap(BGH_MENU_CHORD);
    assert(g_bgh_menu.visible && recv(dst, b, sizeof b, MSG_DONTWAIT) == 16);
    assert(managed_target(g_bgh_handles[0])->visible);
    assert(!managed_target(g_bgh_handles[1])->visible);
    assert(managed_target(g_bgh_handles[6])->visible); /* 0 / 79 aktiv */

    /* Select EN (item 1) -> switches entire menu to English */
    tap(BGH_UP); tap(BGH_RIGHT); assert(g_bgh_menu.selected == 1u);
    tap(BGH_CROSS);
    assert(!managed_target(g_bgh_handles[0])->visible);
    assert(managed_target(g_bgh_handles[1])->visible);
    assert(managed_target(g_bgh_handles[8])->visible); /* 0 / 79 active */

    /* Toggle Easy Mode (item 6) -> green tile + counter 1 / 79 active */
    g_bgh_menu.selected = 6u;
    tap(BGH_CROSS);
    assert(managed_target(g_bgh_handles[3])->visible); /* easy_on_en */
    assert(managed_target(g_bgh_handles[9])->visible); /* cnt_1_en */

    /* Toggle Switch Age (item 5) -> Adult overlay visible without submenu */
    g_bgh_menu.selected = 5u;
    tap(BGH_CROSS);
    assert(!g_bgh_menu.detail && managed_target(g_bgh_handles[5])->visible); /* age_adult_en */

    /* Open Spieler detail page in English -> body_en visible, body_de hidden */
    g_bgh_menu.selected = 2u;
    tap(BGH_CROSS);
    assert(g_bgh_menu.detail);
    unsigned p0 = bgh_page_slot(0u);
    assert(!managed_target(g_bgh_handles[p0 + 0u])->visible);
    assert(managed_target(g_bgh_handles[p0 + 1u])->visible);

    /* Switch back to DE inside home -> body_de visible on detail page */
    tap(BGH_CIRCLE);
    g_bgh_menu.selected = 0u;
    tap(BGH_CROSS);
    g_bgh_menu.selected = 2u;
    tap(BGH_CROSS);
    assert(managed_target(g_bgh_handles[p0 + 0u])->visible);
    assert(!managed_target(g_bgh_handles[p0 + 1u])->visible);

    send_status(0);
    close(status_src); close(g_bgh_status_fd); close(dst); close(g_receiver_fd);
    puts("V0.4.5 mock renderer passed: bilingual DE/EN home & submenus, Easy Mode green toggle, Switch Age toggle, active/total counter");
    return 0;
}
