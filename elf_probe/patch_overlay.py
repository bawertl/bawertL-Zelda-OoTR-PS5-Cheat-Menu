#!/usr/bin/env python3
"""Apply V0.1.5 diagnostic UI to the exact DualSense Overlay v1.0.1 source.
Retain its original loader, controller read path, system hooks and offsets.
"""
import argparse
import hashlib
from pathlib import Path

REL = Path('src/ps5/shellui_payload/commonfps_shellui.cpp')
EXPECTED = '33062f4ae5617ab856aa8edaae4ee6c37562451c'
ADDED = ('pad_bridge.h', 'menu_state.h', 'menu_assets.h', 'menu_renderer.inc')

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
    replace('        "id_pad_touch",\n', '        "id_pad_touch",\n        "id_bgh015_base",\n        "id_bgh015_selection",\n        "id_bgh015_detail",\n')
    # Strict return is opt-in only for our three new sprites. Original calls
    # retain the upstream default behavior.
    replace('    const char* uri) {\n\n    MonoClass* klass = mono_class_from_name_(\n        g_pui_image,\n        "Sce.PlayStation.PUI.UI2",\n        "ImageBox");', '    const char* uri, bool bgh_strict = false) {\n\n    MonoClass* klass = mono_class_from_name_(\n        g_pui_image,\n        "Sce.PlayStation.PUI.UI2",\n        "ImageBox");')
    replace('             name, ok, static_cast<void*>(exception), uri);\n    return box;', '             name, ok, static_cast<void*>(exception), uri);\n    return (!bgh_strict || (ok && !exception)) ? box : nullptr;')
    replace('void draw_pad_overlay() {\n', '#include "menu_renderer.inc"\n\nvoid draw_pad_overlay() {\n')
    replace('    if (!root) {\n        g_sprites_built = false;', '    if (!root) {\n        bgh_menu_remove(nullptr);\n        g_sprites_built = false;')
    replace('    if (!pad_read(&p) || !p.valid)\n        return;\n', '''    if (!pad_read(&p) || !p.valid) {
        bgh_menu_update(root,0,0);
        return;
    }
    bgh_menu_update(root,p.bgh_connected ? 1 : 0,p.buttons);
''')
    return text

def main():
    p=argparse.ArgumentParser();p.add_argument('upstream',type=Path);args=p.parse_args()
    target=args.upstream/REL
    raw=target.read_bytes()
    if git_blob(raw)!=EXPECTED:
        raise SystemExit('Refusing patch: upstream renderer blob differs from tested v1.0.1 source')
    result=transform(raw.decode('utf-8'))
    sources={name:Path(__file__).with_name(name).read_bytes() for name in ADDED}
    if any(target.with_name(name).exists() for name in ADDED):
        raise SystemExit('Refusing patch: diagnostic source already exists')
    target.write_bytes(result.encode('utf-8'))
    for name,data in sources.items():target.with_name(name).write_bytes(data)
    print('Applied bounded diagnostic UI extension to verified upstream source')

if __name__=='__main__':main()
