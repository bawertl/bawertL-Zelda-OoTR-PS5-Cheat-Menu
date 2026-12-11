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
    if (!refresh_game_scene()) {
        if (g_sprites_built) {
        }
    }
    if (!root) {
        g_sprites_built = false;
    }
    if (!pad_read(&p) || !p.valid)
        return;
}
'''
result=mod.transform(fixture)
assert result.count('#include "menu_renderer.inc"')==1
assert 'bgh_menu_update(root,p.bgh_connected ? 1 : 0,p.buttons);' in result
assert 'bgh_menu_remove(root);' in result and 'bgh_menu_remove(nullptr);' in result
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
# Validate the actual build-input PNG data (not just filenames).
header=(root/'menu_assets.h').read_text()
for name,w,h in [('base',900,600),('selection',400,96),('detail',900,600)]:
    m=re.search(r'static const unsigned char bgh_png_'+name+r'\[\] = \{(.*?)\};',header,re.S)
    assert m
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
print('Patch anchor fixture, hash refusal, and actual menu PNG dimensions/chunk CRCs passed')
