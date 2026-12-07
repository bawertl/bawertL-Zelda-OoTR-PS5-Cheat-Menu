# SPDX-License-Identifier: GPL-3.0-only
"""V0.2.3 heart fix, separate transaction over the tested combined build.
No generated game code or lifter edits for the already installed 14-function version.
Also accepts an exact V0.2.2 or V0.2.3 Test 1/2 installation in one build.
"""
import argparse, contextlib, hashlib, io, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023C as c
import BGH_V023 as old
import BGH_V023B as previous
import BGH_Apply as base
BACK='bawertL_OoTR_Backup_V0.2.3_Hearts'
HOST=(base.HEADER,old.NEW,base.INC)
MARKERS=tuple(x for x in c.MARKERS if x!=b'BGH V0.2.3 T2: hearts')+(b'BGH V0.2.3 hearts fix:',)

def sha_bytes(b):return hashlib.sha256(b).hexdigest()

def heart_plan(edits):
    out=dict(edits)
    h=out[base.HEADER].decode('utf-8')
    h=old.one(h,'if(i==11){BGH_SET(bgh23_hearts,1);return;}','if(i==11){BGH_SET(bgh23_status,7);BGH_SET(bgh23_hearts,1);BGH_SET(bgh_menu_open,0);BGH_SET(bgh_menu_release,1);return;}')
    out[base.HEADER]=h.encode('utf-8')
    r=out[old.NEW].decode('utf-8')
    original=(HERE/'bgh_v023b_actions.h').read_text(encoding='utf-8')
    a=original.index('/* One-shot native GameData request.')
    b=original.index('static int bgh23_step(',a)
    r=old.one(r,original[a:b],(HERE/'bgh_v023_hearts.h').read_text(encoding='utf-8'))
    r=old.one(r,'    BGH_SET(bgh23_hearts,0);','    if(__atomic_exchange_n(&bgh23_hearts,0,__ATOMIC_ACQ_REL))BGH_SET(bgh23_status,-3);')
    out[old.NEW]=r.encode('utf-8')
    m=out[base.INC].decode('utf-8')
    m=old.one(m,'r==5?"Herz-Anfrage gesendet – Anzeige prüfen":r==6?"20 Herzen bereits vorhanden":r==-3?"Herz-Anfrage nicht möglich – Voraussetzungen fehlen"',
        'r==5?"20 Herzen in Spieldaten bestätigt – Anzeige prüfen":r==6?"20 Herzen bereits vorhanden":r==7?"Herz-Anfrage läuft":r==-3?"Herz-Anfrage abgelehnt – Voraussetzungen fehlen":r==-4?"Maximale Herzen nicht übernommen":r==-5?"Maximale Herzen gesetzt – Auffüllen nicht bestätigt"')
    out[base.INC]=m.encode('utf-8')
    return out

def current_image(root):
    for rel in (base.IMAGE,'work/lift/sa/image/image.bin'):
        if base.sha(root/rel)!=c.IMAGE_SHA:raise RuntimeError('Unsupported or changed image: '+rel)

def plan(root):
    current_image(root)
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing')
    combined_manifest=root/c.BACK/'manifest.json'
    combined_menu=(HERE/'bgh_v023c_menu.inc').read_bytes()
    if (root/base.INC).read_bytes()==combined_menu:
        if combined_manifest.exists():
            # Never bypass a present but invalid manifest.
            with contextlib.redirect_stdout(io.StringIO()):
                c.verify(root)
            gen=c.manifest(root)[1]['generated']
            print('Previous 14-function build verified using its manifest.',flush=True)
        else:
            # The prior backup may have been moved or removed. Identify the
            # installed release by exact reconstruction, not just its menu.
            baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),
                      base.INC:(HERE/'bgh_menu.inc').read_bytes()}
            expected=previous.plan(root,old.source_plan(root,baseline))
            expected[base.HEADER]=c.header_plan(expected[base.HEADER].decode('utf-8')).encode('utf-8')
            expected[base.INC]=combined_menu
            for rel,data in expected.items():
                if (root/rel).read_bytes()!=data:
                    raise RuntimeError('Installed 14-function source differs: '+rel+'; nothing changed.')
            if not all(base.contains(root/base.EBOOT,c.MARKERS)):
                raise RuntimeError('Installed 14-function executable markers missing; nothing changed.')
            c.verify_prior_lifter(root)
            gen,_=c.generated_plan(root,True)
            print('Previous 14-function build verified from exact sources and executable markers; old manifest not required.',flush=True)
        return 'V0.2.3 (14 functions)',heart_plan({r:(root/r).read_bytes() for r in HOST}),gen,[]
    if combined_manifest.exists():
        raise RuntimeError('Existing combined backup does not match the installed menu; nothing changed.')
    if not (root/old.NEW).exists():
        if not all(base.contains(root/base.EBOOT,base.MARKERS)):raise RuntimeError('First install the supported public V0.2.2, or use the tested V0.2.3 installation.')
        prior=old.source_plan(root)
        edits=previous.plan(root,prior)
        edits[base.HEADER]=c.header_plan(edits[base.HEADER].decode('utf-8')).encode('utf-8')
        edits[base.INC]=(HERE/'bgh_v023c_menu.inc').read_bytes()
        c.verify_prior_lifter(root)
        gen,changes=c.generated_plan(root)
        return 'V0.2.2',heart_plan(edits),gen,changes
    origin,edits,gen,changes=c.plan(root)
    return origin,heart_plan({r:edits[r] for r in HOST}),gen,changes

def patched_digest(path,changes):
    # Same original offsets as insert_file, without touching generated source.
    h=hashlib.sha256();pos=0
    with path.open('rb') as f:
        for at,data in sorted(changes):
            if at<pos:raise RuntimeError('Overlapping generated patch')
            n=at-pos
            while n:
                b=f.read(min(n,1024*1024))
                if not b:raise RuntimeError('Generated patch offset past EOF')
                h.update(b);n-=len(b)
            h.update(data);pos=at
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest()

def manifest(root):
    folder=root/BACK;m=json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
    import re
    gen=m['generated'];origin=m['base']
    if not isinstance(gen,str) or not re.fullmatch(r'work/lift/sa/gen/code_(?:[0-9]+|hot(?:_[0-9]+)?)\.c',gen):raise RuntimeError('Invalid generated path')
    if origin not in ('V0.2.2','V0.2.3 Test 1','V0.2.3 Test 2','V0.2.3 (14 functions)'):raise RuntimeError('Invalid backup origin')
    if m.get('format')!=1:raise RuntimeError('Invalid heart manifest version')
    expected=set(HOST)|({gen} if origin!='V0.2.3 (14 functions)' else set())
    if set(m['patched'])!=expected or set(m['files'])!=expected|{base.EBOOT}:raise RuntimeError('Invalid backup file set')
    expected_protected={base.PATCH}|({gen} if origin=='V0.2.3 (14 functions)' else set())
    if set(m['unchanged'])!=expected_protected:raise RuntimeError('Invalid protected source set')
    for rel,h in m['files'].items():
        if h is None:
            if origin!='V0.2.2' or rel!=old.NEW:raise RuntimeError('Invalid missing backup file')
        elif base.sha(folder/rel)!=h:raise RuntimeError('Backup hash mismatch: '+rel)
    return folder,m

def validate_sources(root,m):
    for rel,h in m['patched'].items():
        if base.sha(root/rel)!=h:raise RuntimeError('Source hash mismatch: '+rel+'; use RESTORE.cmd before retrying')
    for rel,h in m['unchanged'].items():
        if base.sha(root/rel)!=h:raise RuntimeError('Protected source changed: '+rel)
    current_image(root)
    if c.generated_plan(root,True)[0]!=m['generated']:raise RuntimeError('Combat hook moved')
    base.dive.verify_sources(root)

def apply(root):
    back=root/BACK;stage=root/(BACK+'.creating')
    if back.exists():
        _,m=manifest(root);validate_sources(root,m)
        print('Existing heart-fix sources validated; resuming without reapplying patches.',flush=True)
        return m['generated']
    if stage.exists():raise RuntimeError('Incomplete backup folder exists; no files changed in this attempt.')
    origin,edits,gen,changes=plan(root)
    if set(edits)!=set(HOST):raise RuntimeError('Unexpected source plan')
    patched={r:sha_bytes(v) for r,v in edits.items()}
    if changes:patched[gen]=patched_digest(root/gen,changes)
    files=set(patched)|{base.EBOOT}
    if shutil.disk_usage(root).free<sum((root/r).stat().st_size for r in files if (root/r).exists())+1024**3:raise RuntimeError('Insufficient disk space')
    stage.mkdir();original={}
    for rel in sorted(files):
        src=root/rel
        if not src.exists():
            if origin!='V0.2.2' or rel!=old.NEW:raise RuntimeError('Missing backup input: '+rel)
            original[rel]=None;continue
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dst)
        original[rel]=base.sha(src)
        if base.sha(dst)!=original[rel]:raise RuntimeError('Backup copy mismatch: '+rel)
    protected={base.PATCH:base.sha(root/base.PATCH)}
    if not changes:protected[gen]=base.sha(root/gen)
    m={'format':1,'base':origin,'generated':gen,'files':original,'patched':patched,'unchanged':protected}
    (stage/'manifest.json').write_text(json.dumps(m,indent=2),encoding='utf-8');stage.rename(back)
    try:
        for rel,data in edits.items():
            if not (root/rel).exists() or base.sha(root/rel)!=patched[rel]:base.put(root/rel,data)
        if changes:base.insert_file(root/gen,changes)
        validate_sources(root,m)
    except (Exception,KeyboardInterrupt):
        restore(root);raise
    print('Heart fix applied; original '+origin+' backed up. No lifter regeneration.',flush=True)
    return gen

def verify(root):
    _,m=manifest(root);validate_sources(root,m)
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('Executable still matches previous version')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('New executable markers missing')
    print('BUILD-PRUEFUNG OK: V0.2.3, 14 functions. Heart fix present. Static verification only.')
    print(root/base.EBOOT)

def restore(root):
    back,m=manifest(root)
    for rel,h in m['files'].items():
        dst=root/rel
        if h is None:dst.unlink(missing_ok=True);continue
        tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=h:raise RuntimeError('Restore hash mismatch: '+rel)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print(m['base']+' restored. Restore separately saved PS5 executable manually.')

def install(root):
    if os.name!='nt':raise RuntimeError('Windows installer only')
    gen=apply(root)
    if subprocess.run([sys.executable,'-I','-u',str(HERE/'BGH_V023C_Fastbuild.py'),'--root',str(root),'--generated',gen],cwd=root).returncode:
        raise RuntimeError('Fast build not completed; backup kept. Do not transfer.')
    verify(root)

def main():
    p=argparse.ArgumentParser();p.add_argument('action',choices=['install','verify','restore','check']);p.add_argument('--root',required=True,type=pathlib.Path);a=p.parse_args();root=a.root.resolve()
    if a.action=='check':
        if (root/BACK).exists():_,m=manifest(root);validate_sources(root,m)
        else:plan(root)
        print('QUELLPRUEFUNG OK; no files modified.')
    else:{'install':install,'verify':verify,'restore':restore}[a.action](root)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
