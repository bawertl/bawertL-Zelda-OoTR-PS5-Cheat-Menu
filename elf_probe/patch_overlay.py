#!/usr/bin/env python3
"""Apply V0.2.1 single-start diagnostics to the exact DualSense Overlay v1.0.1 source.
Retain its original loader, controller read path, system hooks and offsets.
"""
import argparse
import hashlib
from pathlib import Path

REL = Path('src/ps5/shellui_payload/commonfps_shellui.cpp')
EXPECTED = '33062f4ae5617ab856aa8edaae4ee6c37562451c'
ADDED = ('pad_bridge.h', 'menu_state.h', 'menu_catalog.h', 'menu_assets.h', 'menu_renderer.inc')
CONTROLLER = Path('src/ps5/commonfps_ps5_main.cpp')
CMAKE = Path('ps5/CMakeLists.txt')
CONTROLLER_EXPECTED = '12ca2711c66e2a358589b2e71eaea65d4d3543cf'
CMAKE_EXPECTED = '661c0aba162e95dcd867fef17106f8ec0e807176'
WORKER_SOURCES = {'bgh_probe.c':'main.c', 'probe_core.h':'probe_core.h', 'pad_bridge.h':'pad_bridge.h', 'probe_worker.h':'probe_worker.h', 'game_read_probe.h':'game_read_probe.h', 'game_write_probe.h':'game_write_probe.h'}

def git_blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()

def transform(text):
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError(f'Unexpected anchor count for {old!r}')
        text = text.replace(old, new, 1)
    replace('#include "pad_assets_640.c"', '#include "pad_assets_640.c"\n#include "menu_state.h"\n#include "menu_assets.h"\n#include <time.h>')
    replace('struct pad_state_t {\n', 'struct pad_state_t {\n    bool bgh_connected;\n')
    replace('    s->valid = false;\n', '    s->valid = false;\n    s->bgh_connected = false;\n')
    replace('    s->buttons = buttons;\n', '    s->bgh_connected = true;\n    s->buttons = buttons;\n')
    replace('void release_all_sprite_handles(MonoObject* root) {\n', 'void bgh_menu_remove(MonoObject* root);\n\nvoid release_all_sprite_handles(MonoObject* root) {\n    bgh_menu_remove(root);\n')
    # Strict return is opt-in only for our own menu sprites. Original calls
    # retain the upstream default behavior.
    replace('    const char* uri) {\n\n    MonoClass* klass = mono_class_from_name_(\n        g_pui_image,\n        "Sce.PlayStation.PUI.UI2",\n        "ImageBox");', '    const char* uri, bool bgh_strict = false) {\n\n    MonoClass* klass = mono_class_from_name_(\n        g_pui_image,\n        "Sce.PlayStation.PUI.UI2",\n        "ImageBox");')
    replace('             name, ok, static_cast<void*>(exception), uri);\n    return box;', '             name, ok, static_cast<void*>(exception), uri);\n    return (!bgh_strict || (ok && !exception)) ? box : nullptr;')
    replace('void draw_pad_overlay() {\n', '#include "menu_renderer.inc"\n\nvoid draw_pad_overlay() {\n')
    replace('        cleanup_orphan_sprites(root);', '        bgh_menu_remove(root);\n        cleanup_orphan_sprites(root);')
    replace('    ++calls;\n', '    ++calls;\n    bgh_poll_status();\n')
    replace('    if (!refresh_game_scene()) {\n        if (g_sprites_built) {', '    if (!refresh_game_scene()) {\n        bgh_menu_remove(nullptr);\n        bgh_heartbeat(nullptr,0,0,0,0);\n        if (g_sprites_built) {')
    replace('    if (!root) {\n        g_sprites_built = false;', '    if (!root) {\n        bgh_menu_remove(nullptr);\n        bgh_heartbeat(nullptr,0,0,0,0);\n        g_sprites_built = false;')
    replace('    if (!pad_read(&p) || !p.valid)\n        return;\n', '''    const bool bgh_pad_ok=pad_read(&p);
    bgh_heartbeat(root,bgh_pad_ok,bgh_pad_ok&&p.valid,bgh_pad_ok&&p.valid&&p.bgh_connected,bgh_pad_ok&&p.valid?p.buttons:0);
    if (!bgh_pad_ok || !p.valid) {
        bgh_menu_update(root,0,0);
        return;
    }
    bgh_menu_update(root,p.bgh_connected ? 1 : 0,p.buttons);
''')
    # Hide the controller at creation; the existing hidden widgets and assets
    # retain the validated upstream lifecycle and renderer verifier markers.
    # The pad_read call and menu update remain independent of sprite visibility.
    replace('true, kBaseOpacity);', 'false, kBaseOpacity);')
    replace('w, h, true, kSpriteOpacity);', 'w, h, false, kSpriteOpacity);')
    # Do not execute the old per-frame controller painting at all. Retain its
    # source for provenance and the original upstream helpers. Exact source
    # hash/anchor checks in the patch driver prevent applying to other versions.
    replace('    if (p.buttons != g_last_buttons) {',
            '    if (false) { // BGH021: disable only controller sprite painting.\n    if (p.buttons != g_last_buttons) {')
    replace('\n}\n\nvoid application_update_hook(MonoObject* instance) {', '\n    } // BGH021 controller painting only\n}\n\nvoid application_update_hook(MonoObject* instance) {')
    return text

def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError(f'Unexpected integration anchor count for {old!r}')
    return text.replace(old, new, 1)

def transform_controller(text):
    text=replace_once(text, '#include "state_sender.hpp"', '#include "state_sender.hpp"\n#include "probe_worker.h"')
    text=replace_once(text, 'extern "C" int main() {\n    run_tracked_worker();', 'extern "C" int main() {\n    if (!bgh_probe_claim()) return 1;\n    run_tracked_worker();')
    text=replace_once(text, '    const common_fps::OverlayConfig overlay_config{};', '    const common_fps::OverlayConfig overlay_config{};\n    bgh_probe_start();')
    return replace_once(text, '        platform.sleep_ms(50);', '        bgh_probe_tick();\n        platform.sleep_ms(50);')

def transform_cmake(text):
    text=replace_once(text, 'target_sources(common_fps_controller PRIVATE\n', 'target_sources(common_fps_controller PRIVATE\n    "${ROOT}/src/ps5/bgh_probe.c"\n')
    return replace_once(text, 'target_compile_definitions(common_fps_controller PRIVATE\n', 'target_compile_definitions(common_fps_controller PRIVATE\n    BGH_EMBEDDED_PROBE=1\n')

def main():
    p=argparse.ArgumentParser();p.add_argument('upstream',type=Path);args=p.parse_args()
    root=args.upstream
    # Verify all three blobs and transformations before writing any file.
    edits={}
    for rel,expected,fn in [(REL,EXPECTED,transform),(CONTROLLER,CONTROLLER_EXPECTED,transform_controller),(CMAKE,CMAKE_EXPECTED,transform_cmake)]:
        target=root/rel;raw=target.read_bytes()
        if git_blob(raw)!=expected:
            raise SystemExit(f'Refusing patch: upstream blob differs from tested v1.0.1 source: {rel}')
        edits[target]=fn(raw.decode('utf-8')).encode('utf-8')
    sources={root/REL.parent/name:Path(__file__).with_name(name).read_bytes() for name in ADDED}
    sources.update({root/CONTROLLER.parent/dst:Path(__file__).with_name(src).read_bytes() for dst,src in WORKER_SOURCES.items()})
    if any(path.exists() for path in sources):
        raise SystemExit('Refusing patch: diagnostic source already exists')
    for path,data in {**edits,**sources}.items():path.write_bytes(data)
    print('Applied diagnostic UI and cooperative observer to verified upstream source')

if __name__=='__main__':main()
