# SPDX-License-Identifier: GPL-3.0-only
"""V0.2.4 age-switch test. Standalone and verified incremental migration."""
import argparse, contextlib, hashlib, io, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023C as c
import BGH_V023 as old
import BGH_V023B as previous
import BGH_Apply as base
import BGH_Hearts as legacy
import BGH_Release as prior_release
BACK='bawertL_OoTR_Backup_V0.2.4_Age'
AGE_ORIGIN='V0.2.3 Release13'
HOST=(base.HEADER,old.NEW,base.INC)
MARKERS=tuple(x for x in prior_release.MARKERS if x not in (b'V0.2.3  |  PS5',b'bawertL Zelda OoTR Cheat Menu V0.2.3 (13 functions)'))+(b'V0.2.4  |  PS5',b'Alter wechseln',b'BGH V0.2.4: age',b'bawertL Zelda OoTR Cheat Menu V0.2.4 (14 functions)')
FORBIDDEN=(b'Maximale Herzen',b'BGH V0.2.3 hearts fix:',b'BGH V0.2.3 T2: hearts')
COMBINED=prior_release.COMBINED+(AGE_ORIGIN,)
CLEAN_ORIGIN='Clean Oberon 3.0.0'
EARLY_ORIGIN='V0.2.1'
MULTIGEN=(CLEAN_ORIGIN,EARLY_ORIGIN)
# Exact published V0.2.1 templates, verified against the v0.2.1 tag.
EARLY_HASHES={base.HEADER:'7bf5d39a39498fa8061b3c09d5642f21f993d14ce62b7b0b0ced9500f040b779',
              base.INC:'6721f7ff047c7f17bd7d39c49c8e22a79639bdb1b1280344e8f225e23256b0b0'}
CLEAN_HOST=set(HOST)|{base.MAIN,base.HID,base.MENU,base.DAMAGE}

generated_path=prior_release.generated_path
sha_bytes=prior_release.sha_bytes
current_image=prior_release.current_image

def age_plan(edits):
    out=dict(edits)
    h=out[base.HEADER].decode('utf-8')
    r=out[old.NEW].decode('utf-8')
    one=old.one
    h=one(h,'static int bgh23_jump_edit, bgh23_ohk;','static int bgh23_jump_edit, bgh23_ohk;\nstatic int bgh24_age_request;')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.3 (13 functions)','bawertL Zelda OoTR Cheat Menu V0.2.4 (14 functions)')
    h=one(h,'    /* Preserve logical cheat IDs; right column has six entries. */','    /* Preserve logical cheat IDs; age action fills the seventh right row. */')
    h=one(h,'static const int right[]={9,7,8,12,13,10};','static const int right[]={9,7,8,12,13,10,11};')
    h=one(h,'if(col){row=0;while(row<5 && right[row]!=i)++row;}','if(col){row=0;while(row<6 && right[row]!=i)++row;}')
    h=one(h,'if(edge&4)row=(row+(col?5:6))%(col?6:7);','if(edge&4)row=(row+6)%7;')
    h=one(h,'if(edge&8)row=(row+1)%(col?6:7);','if(edge&8)row=(row+1)%7;')
    h=one(h,'if(edge&32){col=1;if(row>5)row=5;}','if(edge&32)col=1;')
    h=one(h,'    if(i==9){BGH_SET(bgh23_wallet,1);return;}','    if(i==9){BGH_SET(bgh23_wallet,1);return;}\n    if(i==11){BGH_SET(bgh23_status,8);BGH_SET(bgh24_age_request,1);BGH_SET(bgh_menu_open,0);BGH_SET(bgh_menu_release,1);return;}')
    h=one(h,'||BGH_GET(bgh23_tp_request)||BGH_GET(bgh23_ohk)','||BGH_GET(bgh23_tp_request)||BGH_GET(bgh24_age_request)||BGH_GET(bgh23_ohk)')
    r=one(r,'static int bgh23_step(Ctx *c,uint64_t actor,int64_t now) {',(HERE/'bgh_v024_age.h').read_text(encoding='utf-8')+"\nstatic int bgh23_step(Ctx *c,uint64_t actor,int64_t now) {\n    if(__atomic_exchange_n(&bgh24_age_request,0,__ATOMIC_ACQ_REL)) {\n        if(now<bgh23_warp_until || !hos_oot_is_player(c,actor)) {BGH_SET(bgh23_status,-6);return 1;}\n        int ok=bgh24_toggle_age(c,actor);\n        BGH_SET(bgh23_status,ok>0?9:ok<0?-7:-6);\n        bgh23_warp_until=now+8000000000LL;\n        bgh23_invalidate();\n        return 1;\n    }")
    r=one(r,'    BGH_SET(bgh23_wallet,0);','    BGH_SET(bgh23_wallet,0);\n    if(__atomic_exchange_n(&bgh24_age_request,0,__ATOMIC_ACQ_REL))BGH_SET(bgh23_status,-6);')
    out[base.HEADER]=h.encode('utf-8');out[old.NEW]=r.encode('utf-8')
    out[base.INC]=(HERE/'bgh_v024_menu.inc').read_bytes()
    return out

def plan(root):
    # The published release's verified transaction is left intact. New backups
    # are independent, so rollback restores exactly the pre-V0.2.4 files.
    if (root/prior_release.BACK).exists():
        with contextlib.redirect_stdout(io.StringIO()):prior_release.verify(root)
        gen=prior_release.manifest(root)[1]['generated']
        return AGE_ORIGIN,age_plan({r:(root/r).read_bytes() for r in HOST}),gen,[]
    # An old complete V0.2.3 can also be identified without its old backup.
    if (root/base.INC).is_file() and (root/base.INC).read_bytes()==(HERE/'bgh_v023_release_menu.inc').read_bytes():
        current_image(root)
        baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),base.INC:(HERE/'bgh_menu.inc').read_bytes()}
        expected=prior_release.final_from_prior(root,old.source_plan(root,baseline))
        if any((root/r).read_bytes()!=v for r,v in expected.items()):raise RuntimeError('Previous release sources differ; nothing changed')
        if not all(base.contains(root/base.EBOOT,prior_release.MARKERS)) or any(base.contains(root/base.EBOOT,prior_release.FORBIDDEN)):raise RuntimeError('Previous release executable not verified')
        gen,_=c.generated_plan(root,True)
        return AGE_ORIGIN,age_plan(expected),gen,[]
    origin,edits,gen,changes=prior_release.plan(root)
    return origin,age_plan(edits),gen,changes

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
    if origin in MULTIGEN:
        if m.get('format')!=2:raise RuntimeError('Invalid standalone manifest version')
        hostset=CLEAN_HOST if origin==CLEAN_ORIGIN else set(HOST)
        gens=set(m['patched'])-hostset
        if not 1<=len(gens)<=(3 if origin==CLEAN_ORIGIN else 2) or gen not in gens or 'work/lift/sa/gen/code_033.c' not in gens or any(not generated_path(r) for r in gens):
            raise RuntimeError('Invalid standalone generated backup paths')
        expected=hostset|gens
        expected_protected={base.PATCH}
    else:
        if origin not in ('V0.2.2','V0.2.3 Test 1','V0.2.3 Test 2',*COMBINED):raise RuntimeError('Invalid backup origin')
        if m.get('format')!=1:raise RuntimeError('Invalid release manifest version')
        expected=set(HOST)|({gen} if origin not in COMBINED else set())
        expected_protected={base.PATCH}|({gen} if origin in COMBINED else set())
    if set(m['patched'])!=expected or set(m['files'])!=expected|{base.EBOOT}:raise RuntimeError('Invalid backup file set')
    if set(m['unchanged'])!=expected_protected:raise RuntimeError('Invalid protected source set')
    for rel,h in m['files'].items():
        if h is None:
            if not ((origin in ('V0.2.2',EARLY_ORIGIN) and rel==old.NEW) or (origin==CLEAN_ORIGIN and rel in HOST)):raise RuntimeError('Invalid missing backup file')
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
        print('Existing release sources validated; resuming without reapplying patches.',flush=True)
        return m['generated']
    if stage.exists():raise RuntimeError('Incomplete backup folder exists; no files changed in this attempt.')
    origin,edits,gen,changes=plan(root)
    if set(edits)!=(CLEAN_HOST if origin==CLEAN_ORIGIN else set(HOST)):raise RuntimeError('Unexpected source plan')
    genchanges=changes if origin in MULTIGEN else ({gen:changes} if changes else {})
    patched={r:sha_bytes(v) for r,v in edits.items()}
    for rel,insertions in genchanges.items():patched[rel]=patched_digest(root/rel,insertions)
    files=set(patched)|{base.EBOOT}
    if shutil.disk_usage(root).free<sum((root/r).stat().st_size for r in files if (root/r).exists())+1024**3:raise RuntimeError('Insufficient disk space')
    stage.mkdir();original={}
    for rel in sorted(files):
        src=root/rel
        if not src.exists():
            if not ((origin in ('V0.2.2',EARLY_ORIGIN) and rel==old.NEW) or (origin==CLEAN_ORIGIN and rel in HOST)):raise RuntimeError('Missing backup input: '+rel)
            original[rel]=None;continue
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dst)
        original[rel]=base.sha(src)
        if base.sha(dst)!=original[rel]:raise RuntimeError('Backup copy mismatch: '+rel)
    protected={base.PATCH:base.sha(root/base.PATCH)}
    if not genchanges:protected[gen]=base.sha(root/gen)
    m={'format':2 if origin in MULTIGEN else 1,'base':origin,'generated':gen,'files':original,'patched':patched,'unchanged':protected}
    (stage/'manifest.json').write_text(json.dumps(m,indent=2),encoding='utf-8');stage.rename(back)
    try:
        for rel,data in edits.items():
            if not (root/rel).exists() or base.sha(root/rel)!=patched[rel]:base.put(root/rel,data)
        for rel,insertions in genchanges.items():base.insert_file(root/rel,insertions)
        validate_sources(root,m)
    except (Exception,KeyboardInterrupt):
        restore(root);raise
    print('14-function V0.2.4 age test applied; original '+origin+' backed up. No lifter regeneration.',flush=True)
    return gen

def verify(root):
    _,m=manifest(root);validate_sources(root,m)
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('Executable still matches previous version')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('New executable markers missing')
    if any(base.contains(root/base.EBOOT,FORBIDDEN)):raise RuntimeError('Removed heart feature still present in executable')
    print('BUILD-PRUEFUNG OK: V0.2.4, 14 functions. Age test present. Static verification only.')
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
    _,m=manifest(root)
    args=[sys.executable,'-I','-u',str(HERE/'BGH_V023C_Fastbuild.py'),'--root',str(root),'--generated',gen]
    if m['base'] in MULTIGEN:
        for rel in sorted(set(m['patched'])-CLEAN_HOST-{gen}):args.extend(['--extra-generated',rel])
    if subprocess.run(args,cwd=root).returncode:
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
