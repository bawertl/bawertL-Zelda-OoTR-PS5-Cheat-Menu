"""Synthetic filesystem regression for standalone planning and rollback.
Does not contain real game data and does not compile a PS5 executable.
Run: python tests/test_standalone.py
"""
import pathlib, sys, tempfile
from unittest.mock import patch
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'src'))
import BGH_Release as r
import BGH_V023C_Fastbuild as fast
b=r.base;c=r.c;old=r.old;d=b.dive;h=c.hooks
P=pathlib.Path
G='work/lift/sa/gen/'; HEALTH=G+'code_hot_6.c'; FALL=G+'code_002.c'; DIVE=G+'code_033.c'

def put(root,rel,data):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);return p

def fixture(root):
    # Minimal source structures exercising the exact installer anchors, not game functions.
    raw={b.MAIN:b.MAIN_ANCHOR+b'}\n',b.HID:b'        const int menu_open = rx_option(1, 0);\n'+b.HID_ANCHOR+b'        __atomic_store_n(&free_camera_axes, axes, __ATOMIC_RELAXED);\n',
        b.DAMAGE:b'    if (hos_oot_hearts_enabled()) return old;\n',b.PATCH:b'# untouched generator fixture\n',
        b.MENU:('void menu_tick() {\n    pad_held = raw;\nreturn startup_on.load(std::memory_order_acquire) || opts.show_fps || open_now.load(std::memory_order_relaxed);\nif (!start && !fps && !open) {\nif (!open && !fps) return;\n    if (open) draw_menu(c);\n    if (open) draw_menu(c);\n').encode(),
        b.IMAGE:b'image fixture','work/lift/sa/image/image.bin':b'image fixture',b.EBOOT:b'original executable fixture','build.cmd':b'fixture',
        HEALTH:(h.BGH23_INCLUDE+h.BGH23_HEAD+'\nhos_oot_damage(0);\nhos_oot_damage(0);\n'+h.BGH23_START+'c->x[13]=_r;\nc->x[12] = _r;\n'+h.BGH23_CAS+h.BGH23_END+'\n}\n').encode(),
        FALL:b'#include "a64.h"\nvoid f_804a58d0(Ctx *__restrict A64_NOESC c) {\n}\n',
        DIVE:('#include "a64.h"\n'+d.DIVE_CONTEXT[0]+'\n'+d.DEPTH+'}\n'+d.DIVE_CONTEXT[1]+'\n'+d.COUNT+'\n'.join(d.DIVE_CONTEXT[2:])+'\n}\n').encode()}
    for rel,data in raw.items():put(root,rel,data)
    return raw

def run(early=False):
    with tempfile.TemporaryDirectory() as td:
        root=P(td);raw=fixture(root)
        hashes={rel:r.sha_bytes(raw[rel]) for rel in b.CLEAN}
        with patch.object(b,'CLEAN',hashes),patch.object(c,'IMAGE_SHA',r.sha_bytes(raw[b.IMAGE])),patch.object(old,'runtime',return_value=(r.HERE/'bgh_v023_actions.h').read_bytes()):
            if early:
                for rel,data in [(b.HEADER,b'older header fixture'),(b.INC,b'older menu fixture'),(b.MAIN,b.MAIN_REPL+b'}\n'),(b.EBOOT,b'bawertL Zelda OoTR Cheat Menu V0.2.1\0BGH cheats: wallet refill\0Kein Fallschaden')]:
                    put(root,rel,data);raw[rel]=data
                for p,changes in b.gen_plan(root).items():
                    b.insert_file(p,changes);raw[p.relative_to(root).as_posix()]=p.read_bytes()
            with patch.object(r,'EARLY_HASHES',{rel:r.sha_bytes(raw[rel]) for rel in (b.HEADER,b.INC)} if early else r.EARLY_HASHES):
                origin,edits,gen,changes=r.plan(root)
                assert origin==(r.EARLY_ORIGIN if early else r.CLEAN_ORIGIN)
                assert gen==HEALTH and set(changes)==({HEALTH,DIVE} if early else {HEALTH,FALL,DIVE})
                assert not (root/r.BACK).exists()
                assert all((root/rel).read_bytes()==data for rel,data in raw.items())
                assert r.apply(root)==gen and r.apply(root)==gen
                assert (root/b.PATCH).read_bytes()==raw[b.PATCH]
                try:r.verify(root)
                except RuntimeError as e:assert 'Executable still matches' in str(e)
                else:raise AssertionError('stale executable accepted')
                put(root,b.EBOOT,b'new exe\0'+b'\0'.join(r.MARKERS));r.verify(root);r.restore(root)
                assert all((root/rel).read_bytes()==data for rel,data in raw.items())
                assert all(not (root/rel).exists() for rel in r.HOST if rel not in raw)
        print('PASS:', 'V0.2.1 direct update' if early else 'clean first install', 'plan, resume, verify fixture, restore')

def cache_test():
    with tempfile.TemporaryDirectory() as td:
        root=P(td);jobs=[];paths=[root/r for r in (HEALTH,FALL,DIVE,G+'code_009.c')]
        for i,p in enumerate(paths):
            p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b'code fixture');o=root/f'game_{i}.o';o.write_bytes(b'object fixture');P(str(o)+'.key').write_text('old' if i<3 else 'current');jobs.append((str(p),str(o),[],'fixture'))
        planner=fast.guarded_planner(lambda:jobs,lambda *args:'current',root,paths[0],paths[1:3])
        assert planner()==jobs
        P(jobs[-1][1]+'.key').write_text('old')
        try:planner()
        except RuntimeError:pass
        else:raise AssertionError('unexpected stale game object accepted')
        print('PASS: expected first-install hooks allowed; unexpected stale game object refused')

if __name__=='__main__':
    run();run(True);cache_test()
