# SPDX-License-Identifier: GPL-3.0-only
"""V0.2.7-dev1 development test. Standalone and verified incremental migration."""
import argparse, contextlib, hashlib, io, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023C as c
import BGH_V023 as old
import BGH_V023B as previous
import BGH_Apply as base
import BGH_Hearts as legacy
import BGH_Release as prior_release
import BGH_V024 as age
import BGH_V025 as easy
import BGH_V026 as lang
BACK='bawertL_OoTR_Backup_V0.2.7_dev1'
LANG_ORIGIN='V0.2.6 Language'
HOST=(base.HEADER,old.NEW,base.INC)
MARKERS=tuple(x for x in lang.MARKERS if x not in (b'V0.2.6  |  PS5',b'bawertL Zelda OoTR Cheat Menu V0.2.6 (16 functions + Easy Mode)'))+(b'V0.2.7-dev1  |  PS5',b'Time Control',b'Time request sent',b'bawertL Zelda OoTR Cheat Menu V0.2.7-dev1 (17 functions + Easy Mode)')
FORBIDDEN=lang.FORBIDDEN
COMBINED=lang.COMBINED+(LANG_ORIGIN,)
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

def adventure_plan(edits):
    out=dict(edits);h=out[base.HEADER].decode('utf-8');r=out[old.NEW].decode('utf-8');one=old.one
    h=one(h,(HERE/'bgh_v025_controls.h').read_text(encoding='utf-8'),(HERE/'bgh_v027_controls.h').read_text(encoding='utf-8'))
    h=one(h,'static int bgh24_age_request;','static int bgh24_age_request;\nstatic int bgh27_time_request,bgh27_time_choice;')
    h=one(h,'int bgh_menu_value(int i) {',(HERE/'bgh_v027_navigation.h').read_text(encoding='utf-8')+'\nint bgh_menu_value(int i) {')
    h=one(h,'return BGH_GET(bgh23_tp_choice);','return BGH_GET(bgh23_tp_page)==2?BGH_GET(bgh27_time_choice):BGH_GET(bgh23_tp_choice);')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.6 (16 functions + Easy Mode)','bawertL Zelda OoTR Cheat Menu V0.2.7-dev1 (17 functions + Easy Mode)')
    h=one(h,'    if (BGH_GET(bgh23_tp_page)) {', '    if (BGH_GET(bgh23_tp_page)==2) {\n        if(edge&128){BGH_SET(bgh23_tp_page,0);return;}\n        int v=BGH_GET(bgh27_time_choice);\n        if(edge&(4|16))v=(v+3)%4;\n        if(edge&(8|32))v=(v+1)%4;\n        BGH_SET(bgh27_time_choice,v);\n        if(edge&64){BGH_SET(bgh27_time_request,v+1);BGH_SET(bgh23_tp_page,0);BGH_SET(bgh_menu_open,0);BGH_SET(bgh_menu_release,1);}\n        return;\n    }\n    if (BGH_GET(bgh23_tp_page)) {')
    h=one(h,'int i=bgh26_navigate(BGH_GET(bgh_menu_selected),edge);','int i=bgh27_navigate(BGH_GET(bgh_menu_selected),edge);')
    h=one(h,'    if(i==10){BGH_SET(bgh23_tp_page,1);return;}','    if(i==19){BGH_SET(bgh23_tp_page,2);return;}\n    if(i==10){BGH_SET(bgh23_tp_page,1);return;}')
    h=one(h,'||BGH_GET(bgh24_age_request)||','||BGH_GET(bgh24_age_request)||BGH_GET(bgh27_time_request)||')
    r=one(r,'static int bgh23_step(Ctx *c,uint64_t actor,int64_t now) {',(HERE/'bgh_v027_time.h').read_text(encoding='utf-8')+'\nstatic int bgh23_step(Ctx *c,uint64_t actor,int64_t now) {\n    int time_request=__atomic_exchange_n(&bgh27_time_request,0,__ATOMIC_ACQ_REL);\n    if(time_request){\n        static const int hours[]={6,12,18,0};\n        int ok=time_request>=1 && time_request<=4 && now>=bgh23_warp_until && hos_oot_is_player(c,actor) && bgh27_set_time(c,hours[time_request-1]);\n        BGH_SET(bgh23_status,ok?14:-9);\n        return 1;\n    }')
    r=one(r,'    BGH_SET(bgh23_wallet,0);','    BGH_SET(bgh23_wallet,0);\n    if(__atomic_exchange_n(&bgh27_time_request,0,__ATOMIC_ACQ_REL))BGH_SET(bgh23_status,-9);')
    out[base.HEADER]=h.encode('utf-8');out[old.NEW]=r.encode('utf-8');out[base.INC]=(HERE/'bgh_v027_menu.inc').read_bytes();return out

def plan(root):
    if (root/base.INC).is_file() and (root/base.INC).read_bytes()==(HERE/'bgh_v026_menu.inc').read_bytes():
        if (root/lang.BACK).exists():
            with contextlib.redirect_stdout(io.StringIO()):lang.verify(root)
            gen=lang.manifest(root)[1]['generated']
            return LANG_ORIGIN,adventure_plan({r:(root/r).read_bytes() for r in HOST}),gen,[]
        current_image(root)
        baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),base.INC:(HERE/'bgh_menu.inc').read_bytes()}
        expected=lang.language_plan(easy.easy_plan(age.age_plan(prior_release.final_from_prior(root,old.source_plan(root,baseline)))))
        if any((root/r).read_bytes()!=v for r,v in expected.items()):raise RuntimeError('Previous language sources differ; nothing changed')
        if not all(base.contains(root/base.EBOOT,lang.MARKERS)) or any(base.contains(root/base.EBOOT,lang.FORBIDDEN)):raise RuntimeError('Previous language executable not verified')
        gen,_=c.generated_plan(root,True)
        return LANG_ORIGIN,adventure_plan(expected),gen,[]
    origin,edits,gen,changes=lang.plan(root)
    return origin,adventure_plan(edits),gen,changes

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
    print('17-function V0.2.7-dev1 applied; original '+origin+' backed up. No lifter regeneration.',flush=True)
    return gen

def verify(root):
    _,m=manifest(root);validate_sources(root,m)
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('Executable still matches previous version')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('New executable markers missing')
    if any(base.contains(root/base.EBOOT,FORBIDDEN)):raise RuntimeError('Removed heart feature still present in executable')
    print('BUILD-PRUEFUNG OK: V0.2.7-dev1, 17 functions + Easy Mode + DE/EN. Static verification only.')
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
