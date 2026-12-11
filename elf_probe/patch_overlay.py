#!/usr/bin/env python3
"""Apply a narrow, source-verified diagnostic extension to DualSense Overlay v1.0.1.
No changes to upstream loader, hooks, offsets, memory access, or graphics.
"""
import argparse
import hashlib
from pathlib import Path

REL = Path('src/ps5/shellui_payload/commonfps_shellui.cpp')
EXPECTED = '33062f4ae5617ab856aa8edaae4ee6c37562451c'

def git_blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()

def transform(text):
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError(f'Unexpected anchor count for {old!r}')
        text = text.replace(old, new, 1)
    replace('#include "pad_assets_640.c"', '#include "pad_assets_640.c"\n#include "bgh_pad_bridge.h"\n#include <time.h>')
    replace('struct pad_state_t {\n', '''/* bawertL diagnostic extension, 2026-12-11. The existing overlay remains visible.
 * Only a chord edge is forwarded; no general-purpose input stream or remote listener.
 * The original loopback socket is reused; send never blocks the UI thread.
 */
struct bgh_chord g_bgh_chord{};
void bgh_forward_chord(int connected, std::uint32_t buttons) {
    if (!bgh_chord_step(&g_bgh_chord, connected, buttons) || g_receiver_fd < 0)
        return;
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0 || ts.tv_sec < 0)
        return;
    unsigned char event[BGH_EVENT_SIZE];
    bgh_event_encode(event, static_cast<std::uint64_t>(ts.tv_sec) * 1000u +
                    static_cast<std::uint64_t>(ts.tv_nsec) / 1000000u);
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(BGH_BRIDGE_PORT);
    dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    (void)sendto(g_receiver_fd, event, sizeof event, MSG_DONTWAIT,
                 reinterpret_cast<const sockaddr*>(&dest), sizeof dest);
}
struct pad_state_t {
    bool bgh_connected;
''')
    replace('    s->valid = false;\n', '    s->valid = false;\n    s->bgh_connected = false;\n')
    replace('    s->buttons = buttons;\n', '    s->bgh_connected = true;\n    s->buttons = buttons;\n')
    replace('void reset_overlay_caches() {\n', 'void reset_overlay_caches() {\n    g_bgh_chord.armed = 0;\n')
    replace('    if (!refresh_game_scene()) {\n        if (g_sprites_built) {', '    if (!refresh_game_scene()) {\n        g_bgh_chord.armed = 0;\n        if (g_sprites_built) {')
    replace('    if (!root) {\n        g_sprites_built = false;', '    if (!root) {\n        g_bgh_chord.armed = 0;\n        g_sprites_built = false;')
    replace('    if (!pad_read(&p) || !p.valid)\n        return;\n', '''    if (!pad_read(&p) || !p.valid) {
        g_bgh_chord.armed = 0;
        return;
    }
    bgh_forward_chord(p.bgh_connected ? 1 : 0, p.buttons);
''')
    return text

def main():
    p = argparse.ArgumentParser()
    p.add_argument('upstream', type=Path)
    args = p.parse_args()
    target = args.upstream / REL
    raw = target.read_bytes()
    if git_blob(raw) != EXPECTED:
        raise SystemExit('Refusing patch: upstream renderer blob differs from tested v1.0.1 source')
    result = transform(raw.decode('utf-8'))
    header = Path(__file__).with_name('pad_bridge.h').read_bytes()
    dest = target.with_name('bgh_pad_bridge.h')
    if dest.exists():
        raise SystemExit('Refusing patch: header already exists')
    target.write_bytes(result.encode('utf-8'))
    dest.write_bytes(header)
    print('Applied bounded chord-only diagnostic extension to verified upstream source')

if __name__ == '__main__':
    main()
