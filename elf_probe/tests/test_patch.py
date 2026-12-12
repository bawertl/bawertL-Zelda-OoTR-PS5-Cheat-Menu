# SPDX-License-Identifier: GPL-3.0-only
"""Host fixture test: CI also checks the exact pinned upstream blob."""
import importlib.util
import pathlib
import struct
import subprocess
import tempfile
import re
import zlib
root=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('patch_overlay',root/'patch_overlay.py')
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
fixture='''#include "pad_assets_640.c"
struct pad_state_t {
    bool valid;
};
bool pad_read(pad_state_t* s) {
    s->valid = false;
    s->buttons = buttons;
}
void release_all_sprite_handles(MonoObject* root) {
}
const char* names[]={
        "id_pad_touch",
};
MonoObject* create_imagebox(
    const char* uri) {

    MonoClass* klass = mono_class_from_name_(
        g_pui_image,
        "Sce.PlayStation.PUI.UI2",
        "ImageBox");
    log_line("ImageBox",
             name, ok, static_cast<void*>(exception), uri);
    return box;
}
void another_function() {
    if (!refresh_game_scene()) {
    }
}
void draw_pad_overlay() {
    ++calls;
    if (!refresh_game_scene()) {
        if (g_sprites_built) {
        }
    }
    if (!root) {
        g_sprites_built = false;
    }
    if (!g_sprites_built) {
        cleanup_orphan_sprites(root);
    }
    make_sprite(root, "base", 0, 0, 0, 0, 0, true, kBaseOpacity);
    make_sprite(root, "cap", 0, 0, 0, w, h, true, kSpriteOpacity);
    if (!pad_read(&p) || !p.valid)
        return;
    if (p.buttons != g_last_buttons) {
        set_widget_visible(sprite,true);
    }
}

void application_update_hook(MonoObject* instance) {
}
'''
result=mod.transform(fixture)
assert result.count('#include "menu_renderer.inc"')==1
assert 'bgh_menu_update(root,p.bgh_connected ? 1 : 0,p.buttons);' in result
assert 'bgh_menu_remove(root);' in result and 'bgh_menu_remove(nullptr);' in result
assert 'false, kBaseOpacity);' in result and 'w, h, false, kSpriteOpacity);' in result
assert result.index('bgh_menu_update(root,p.bgh_connected') < result.index('if (false) { // BGH023: disable only controller sprite painting.') < result.index('set_widget_visible(sprite,true)')
assert 's->bgh_connected = false;' in result and 's->bgh_connected = true;' in result
assert 'bool bgh_strict = false' in result and '(!bgh_strict || (ok && !exception)) ? box : nullptr' in result
assert 'another_function() {\n    if (!refresh_game_scene()) {\n    }' in result
try:mod.transform(fixture.replace('    s->valid = false;', '    s->valid = true;'))
except ValueError:pass
else:raise AssertionError('missing anchor accepted')
with tempfile.TemporaryDirectory() as td:
    p=pathlib.Path(td)/mod.REL;p.parent.mkdir(parents=True);p.write_text(fixture)
    proc=subprocess.run(['python3',str(root/'patch_overlay.py'),td],capture_output=True,text=True)
    assert proc.returncode!=0 and 'Refusing patch' in proc.stderr and p.read_text()==fixture
    for name in mod.ADDED:assert not p.with_name(name).exists()
controller_fixture = '''#include "state_sender.hpp"
void run() {
    const common_fps::OverlayConfig overlay_config{};
    for (;;) {
        platform.sleep_ms(50);
    }
}
extern "C" int main() {
    run_tracked_worker();
}
'''
cmake_fixture = '''target_sources(common_fps_controller PRIVATE
    "old.cpp"
)
target_compile_definitions(common_fps_controller PRIVATE
    OLD=1
)
'''
controller=mod.transform_controller(controller_fixture)
assert controller.count('bgh_probe_claim()')==1
assert 'extern "C" int main() {\n    if (!bgh_probe_claim()) return 1;\n    run_tracked_worker();' in controller
assert 'id_bgh023_' not in result # upstream orphan cleanup must not remove our retained cache
assert controller.count('bgh_probe_start();')==1
assert controller.count('bgh_probe_tick();')==1
assert controller.index('bgh_probe_start();') < controller.index('for (;;)') < controller.index('bgh_probe_tick();') < controller.index('platform.sleep_ms(50);')
cmake=mod.transform_cmake(cmake_fixture)
assert cmake.count('bgh_probe.c')==1 and cmake.count('BGH_EMBEDDED_PROBE=1')==1
for fn, data in [(mod.transform_controller,controller_fixture),(mod.transform_cmake,cmake_fixture)]:
    try:fn(data+data)
    except ValueError:pass
    else:raise AssertionError('duplicate integration anchor accepted')
# Full patch driver exercised against exact fixture hashes, including refusal
# before writing on controller/CMake drift or existing destination files.
with tempfile.TemporaryDirectory() as td:
    upstream=pathlib.Path(td)
    originals={mod.REL:fixture,mod.CONTROLLER:controller_fixture,mod.CMAKE:cmake_fixture}
    for rel,data in originals.items():
        dest=upstream/rel;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(data)
    mod.EXPECTED=mod.git_blob(fixture.encode())
    mod.CONTROLLER_EXPECTED=mod.git_blob(controller_fixture.encode())
    mod.CMAKE_EXPECTED=mod.git_blob(cmake_fixture.encode())
    import sys
    sys.argv=['patch_overlay.py',td]
    (upstream/mod.CMAKE).write_text('drift')
    try:mod.main()
    except SystemExit:pass
    else:raise AssertionError('CMake drift accepted')
    assert (upstream/mod.REL).read_text()==fixture and (upstream/mod.CONTROLLER).read_text()==controller_fixture
    (upstream/mod.CMAKE).write_text(cmake_fixture)
    mod.main()
    assert (upstream/mod.CONTROLLER).read_text()==controller
    assert (upstream/mod.CMAKE).read_text()==cmake
    assert (upstream/mod.CONTROLLER.parent/'bgh_probe.c').read_bytes()==(root/'main.c').read_bytes()
    try:mod.main()
    except SystemExit:pass
    else:raise AssertionError('repatch accepted')
# Validate the actual build-input PNG data (not just filenames).
header=(root/'menu_assets.h').read_text()
expected_imgs = (
    [('base_de',1080,680),('base_en',1080,680),
     ('easy_on_de',504,80),('easy_on_en',504,80),
     ('age_adult_de',504,80),('age_adult_en',504,80),
     ('selection',502,106),('row',1028,48),
     ('blocked_de',1028,42),('blocked_en',1028,42)]
    + [(f'cnt_{k}_de',140,31) for k in range(9)]
    + [(f'cnt_{k}_en',140,31) for k in range(9)]
    + [(f'p0_on_{r}_de',131,34) for r in range(8)]
    + [(f'p0_on_{r}_en',131,34) for r in range(8)]
    + [(f'page{i}_de',1080,680) for i in range(13)]
    + [(f'page{i}_en',1080,680) for i in range(13)]
)
for name,w,h in expected_imgs:
    m=re.search(r'static const unsigned char bgh_png_'+name+r'\[\] = \{(.*?)\};',header,re.S)
    assert m, f'missing asset {name}'
    data=bytes(int(v,16) for v in re.findall(r'0x([0-9a-f]{2})',m.group(1)))
    assert data.startswith(b'\x89PNG\r\n\x1a\n')
    assert struct.unpack('>II',data[16:24])==(w,h)
    pos=8;ended=False
    while pos<len(data):
        n,typ=struct.unpack('>I4s',data[pos:pos+8]);chunk=data[pos+8:pos+8+n]
        assert len(chunk)==n and zlib.crc32(typ+chunk)==struct.unpack('>I',data[pos+8+n:pos+12+n])[0]
        pos+=12+n
        if typ==b'IEND':ended=True;break
    assert ended and pos==len(data)
assert sum(len(bytes.fromhex(''.join(re.findall(r'0x([0-9a-f]{2})',m)))) for m in re.findall(r'\[\] = \{(.*?)\};',header,re.S)) <= 2500000
print('Patch fixture, hash refusal, controller hide anchors, 17 PNG dimensions/CRCs and asset byte budget passed')
