# SPDX-License-Identifier: GPL-3.0-only
"""Host fixture tests only; exact upstream file checked by CI, not by this fixture."""
import importlib.util
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patch_overlay', root / 'patch_overlay.py')
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
fixture = '''#include "pad_assets_640.c"
struct pad_state_t {
    bool valid;
};
bool pad_read(pad_state_t* s) {
    s->valid = false;
    s->buttons = buttons;
}
void reset_overlay_caches() {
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
result = mod.transform(fixture)
assert result.count('bgh_forward_chord(') == 2
assert 'MSG_DONTWAIT' in result
assert 's->bgh_connected = false;' in result
assert 's->bgh_connected = true;' in result
assert 'another_function() {\n    if (!refresh_game_scene()) {\n    }' in result
try:
    mod.transform(fixture.replace('    s->valid = false;', '    s->valid = true;'))
except ValueError:
    pass
else:
    raise AssertionError('missing anchor accepted')
with tempfile.TemporaryDirectory() as td:
    p = pathlib.Path(td) / mod.REL
    p.parent.mkdir(parents=True)
    p.write_text(fixture)
    proc = subprocess.run(['python3', str(root / 'patch_overlay.py'), td], capture_output=True, text=True)
    assert proc.returncode != 0 and 'Refusing patch' in proc.stderr
    assert p.read_text() == fixture
    # Compile and exercise the exact added C++ forwarding function on host sockets.
    sender = result.split('/* bawertL diagnostic extension,',1)[1].split('struct pad_state_t {',1)[0]
    cpp = '''#include "pad_bridge.h"
#include <cstdint>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cassert>
int g_receiver_fd=-1;
/* bawertL diagnostic extension,'''+sender+'''
int main(){
    g_receiver_fd=socket(AF_INET,SOCK_DGRAM,0); assert(g_receiver_fd>=0);
    int dst=socket(AF_INET,SOCK_DGRAM,0);assert(dst>=0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    a.sin_port=htons(BGH_OVERLAY_PORT);assert(bind(g_receiver_fd,(sockaddr*)&a,sizeof a)==0);
    a.sin_port=htons(BGH_BRIDGE_PORT);assert(bind(dst,(sockaddr*)&a,sizeof a)==0);
    unsigned char b[17]{};
    bgh_forward_chord(1,6);assert(recv(dst,b,sizeof b,MSG_DONTWAIT)<0);
    bgh_forward_chord(1,0);bgh_forward_chord(1,2);bgh_forward_chord(1,6);
    assert(recv(dst,b,sizeof b,MSG_DONTWAIT)==16);
    timespec ts{};assert(clock_gettime(CLOCK_MONOTONIC,&ts)==0);
    auto ms=(uint64_t)ts.tv_sec*1000u+(uint64_t)ts.tv_nsec/1000000u;
    assert(bgh_event_valid(b,16,ms,0));
    bgh_forward_chord(1,6);assert(recv(dst,b,sizeof b,MSG_DONTWAIT)<0);
    close(dst);close(g_receiver_fd);
}
'''
    src = pathlib.Path(td) / 'test.cpp'
    exe = pathlib.Path(td) / 'test'
    src.write_text(cpp)
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-I'+str(root),str(src),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('Patch fixture, hash refusal, and extracted C++ sender host test passed')
