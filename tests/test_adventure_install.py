"""Synthetic filesystem tests, no PS5 executable is compiled."""
import pathlib, tempfile, sys
from unittest.mock import patch
from test_standalone import fixture,put,HEALTH,FALL,DIVE
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'src'))
import BGH_V027 as a
import BGH_V026 as lang
import BGH_V025 as easy
import BGH_V024 as age
import BGH_Release as r
b=r.base;c=r.c;old=r.old
P=pathlib.Path

def run(mode):
    with tempfile.TemporaryDirectory() as td:
        root=P(td);raw=fixture(root)
        hashes={rel:r.sha_bytes(raw[rel]) for rel in b.CLEAN}
        with patch.object(b,'CLEAN',hashes),patch.object(c,'IMAGE_SHA',r.sha_bytes(raw[b.IMAGE])),patch.object(old,'runtime',return_value=(r.HERE/'bgh_v023_actions.h').read_bytes()):
            if mode=='early':
                for rel,data in [(b.HEADER,b'older header fixture'),(b.INC,b'older menu fixture'),(b.MAIN,b.MAIN_REPL+b'}\n'),(b.EBOOT,b'bawertL Zelda OoTR Cheat Menu V0.2.1\0BGH cheats: wallet refill\0Kein Fallschaden')]:
                    put(root,rel,data);raw[rel]=data
                for p,changes in b.gen_plan(root).items():
                    b.insert_file(p,changes);raw[p.relative_to(root).as_posix()]=p.read_bytes()
            with patch.object(r,'EARLY_HASHES',{rel:r.sha_bytes(raw[rel]) for rel in (b.HEADER,b.INC)} if mode=='early' else r.EARLY_HASHES):
                if mode in ('update','no_old_backup','age','age_no_backup','easy','easy_no_backup','lang','lang_no_backup'):
                    r.apply(root);put(root,b.EBOOT,b'previous release\0'+b'\0'.join(r.MARKERS));r.verify(root)
                    if mode in ('age','age_no_backup','easy','easy_no_backup','lang','lang_no_backup'):
                        age.apply(root);put(root,b.EBOOT,b'previous age\0'+b'\0'.join(age.MARKERS));age.verify(root)
                        if mode=='age_no_backup':(root/age.BACK).rename(root/'age_backup_saved_elsewhere')
                    if mode.startswith(('easy','lang')):
                        easy.apply(root);put(root,b.EBOOT,b'previous easy\0'+b'\0'.join(easy.MARKERS));easy.verify(root)
                        if mode=='easy_no_backup':(root/easy.BACK).rename(root/'easy_backup_saved_elsewhere')
                    if mode=='no_old_backup':(root/r.BACK).rename(root/'old_backup_saved_elsewhere')
                    if mode.startswith('lang'):
                        lang.apply(root);put(root,b.EBOOT,b'previous language\0'+b'\0'.join(lang.MARKERS));lang.verify(root)
                        if mode=='lang_no_backup':(root/lang.BACK).rename(root/'lang_backup_saved_elsewhere')
                    raw={rel:(root/rel).read_bytes() for rel in {*raw,*r.HOST}}
                origin,edits,gen,changes=a.plan(root)
                assert origin==({'early':r.EARLY_ORIGIN,'clean':r.CLEAN_ORIGIN}.get(mode,a.LANG_ORIGIN if mode.startswith('lang') else lang.EASY_ORIGIN if mode.startswith('easy') else easy.AGE_ORIGIN if mode.startswith('age') else age.AGE_ORIGIN))
                assert gen==HEALTH
                assert set(changes)==({HEALTH,FALL,DIVE} if mode=='clean' else {HEALTH,DIVE} if mode=='early' else set())
                assert not (root/a.BACK).exists()
                assert all((root/rel).read_bytes()==data for rel,data in raw.items())
                assert a.apply(root)==gen and a.apply(root)==gen
                assert (root/b.PATCH).read_bytes()==raw[b.PATCH]
                assert b'bgh24_toggle_age' in (root/old.NEW).read_bytes()
                assert b'Alter wechseln' in (root/b.INC).read_bytes() and b'Easy Mode' in (root/b.INC).read_bytes() and b'Infinite Health' in (root/b.INC).read_bytes()
                assert b'bgh26_select' in (root/b.HEADER).read_bytes()
                assert b'bgh27_set_time' in (root/old.NEW).read_bytes()
                assert b'bgh27_navigate' in (root/b.HEADER).read_bytes()
                assert b'Item_DekuSeed' in (root/old.NEW).read_bytes() and b'Item_Token_Gold' in (root/old.NEW).read_bytes()
                try:a.verify(root)
                except RuntimeError as e:assert 'Executable still matches' in str(e)
                else:raise AssertionError('stale executable accepted')
                put(root,b.EBOOT,b'new exe\0'+b'\0'.join(a.MARKERS));a.verify(root)
                # Refuse modified source with backup retained.
                path=root/b.HEADER;orig=path.read_bytes();path.write_bytes(orig+b'\n/* changed */')
                try:a.apply(root)
                except RuntimeError as e:assert 'Source hash mismatch' in str(e)
                else:raise AssertionError('changed source accepted')
                path.write_bytes(orig)
                a.restore(root)
                assert all((root/rel).read_bytes()==data for rel,data in raw.items())
                assert all(not (root/rel).exists() for rel in r.HOST if rel not in raw)
                if mode=='update':r.verify(root)
                if mode=='age':age.verify(root)
                if mode=='easy':easy.verify(root)
                if mode=='lang':lang.verify(root)
        print('PASS:',mode,'plan, resume, stale rejection, restore')

if __name__=='__main__':
    for mode in ('clean','early','update','no_old_backup','age','age_no_backup','easy','easy_no_backup','lang','lang_no_backup'):run(mode)
