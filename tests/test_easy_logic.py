"""Compile the actual new runtime tail with native host stubs."""
import pathlib,sys,tempfile,subprocess
from unittest.mock import patch
from test_standalone import fixture
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'src'))
import BGH_V025 as e
import BGH_Release as r
here=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as td:
    tmp=pathlib.Path(td);root=tmp/'fixture';root.mkdir();raw=fixture(root);b=r.base
    with patch.object(b,'CLEAN',{rel:r.sha_bytes(raw[rel]) for rel in b.CLEAN}),patch.object(r.c,'IMAGE_SHA',r.sha_bytes(raw[b.IMAGE])),patch.object(r.old,'runtime',return_value=(r.HERE/'bgh_v023_actions.h').read_bytes()):
        _,edits,_,_=e.plan(root)
    code=edits[r.old.NEW].decode();a=code.index('static int bgh23_targets[3]');z=code.index('/*',code.index('static void bgh23_invalidate',a)+1)
    # State + invalidate function, omit the unchanged age helper (tested separately).
    end=code.index('\n}',code.index('static void bgh23_invalidate',a))+2
    item=code.index('/* SPDX-License-Identifier: GPL-3.0-only */\n/* Game-thread only; use the existing native pouch API')
    (tmp/'runtime_step.h').write_text(code[a:end]+'\n'+code[item:])
    subprocess.run(['cc','-std=c11','-O2','-I',str(tmp),str(here/'easy_logic.c'),'-o',str(tmp/'test')],check=True)
    subprocess.run([str(tmp/'test')],check=True)
