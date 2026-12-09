# SPDX-License-Identifier: GPL-3.0-only
"""V0.2.7-dev4 development test. Standalone and verified incremental migration."""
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
import BGH_V027 as dev1
import BGH_V027D2 as dev2
import BGH_V027D3 as dev3
import mmap
BACK='bawertL_OoTR_Backup_V0.2.7_dev4'
LANG_ORIGIN='V0.2.6 Language'
DEV1_ORIGIN='V0.2.7-dev1'
DEV2_ORIGIN='V0.2.7-dev2'
HOST=(base.HEADER,old.NEW,base.INC,base.HID)
MARKERS=tuple(x for x in dev3.MARKERS if x not in (b'V0.2.7-dev3  |  PS5',b'bawertL Zelda OoTR Cheat Menu V0.2.7-dev3',b'Noclip (without flight)'))+(b'V0.2.7-dev4  |  PS5',b'bawertL Zelda OoTR Cheat Menu V0.2.7-dev4',b'Deku Shield',b'BGH shop:',b'Item received')
FORBIDDEN=dev3.FORBIDDEN+(b'Noclip (without flight)',)
DEV3_ORIGIN='V0.2.7-dev3'
COMBINED=dev3.COMBINED+(DEV3_ORIGIN,)
CLEAN_ORIGIN=dev3.CLEAN_ORIGIN
EARLY_ORIGIN=dev3.EARLY_ORIGIN
MULTIGEN=dev3.MULTIGEN
CLEAN_HOST=dev3.CLEAN_HOST
generated_path=prior_release.generated_path
sha_bytes=prior_release.sha_bytes
current_image=prior_release.current_image

def dev4_plan(edits):
    out=dict(edits);h=out[base.HEADER].decode('utf-8');one=old.one
    def read(name):return (HERE/name).read_text(encoding='utf-8')
    h=one(h,read('bgh_v027d3_navigation.h'),read('bgh_v027d4_navigation.h'))
    h=one(h,read('bgh_v027d3_flight.h'),read('bgh_v027d2_flight.h'))
    h=one(h,'case 29:return BGH_GET(bgh28_fly)==1; case 30:return BGH_GET(bgh28_fly)==2;','case 29:return BGH_GET(bgh28_fly);')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.7-dev3','bawertL Zelda OoTR Cheat Menu V0.2.7-dev4')
    h=one(h,'int bgh_menu_value(int i) {',read('bgh_v027d4_catalog.h')+'\n'+read('bgh_v027d4_shop.h')+'\nint bgh_menu_value(int i) {')
    h=one(h,'    const int page=BGH_GET(bgh23_tp_page);', '    if(BGH_GET(bgh23_tp_page)==5){\n        if(edge&128){BGH_SET(bgh23_tp_page,0);BGH_SET(bgh_menu_selected,30);return;}\n        int idx=BGH_GET(bgh30_choice),amount=BGH_GET(bgh30_amount);\n        if(edge&4)idx=(idx+BGH30_COUNT-1)%BGH30_COUNT;\n        if(edge&8)idx=(idx+1)%BGH30_COUNT;\n        if(bgh30_goods[idx].kind){if(edge&16&&amount>1)--amount;if(edge&32&&amount<10)++amount;}\n        BGH_SET(bgh30_choice,idx);BGH_SET(bgh30_amount,amount);\n        if(edge&64){if(BGH_GET(bgh30_request))return;BGH_SET(bgh23_status,16);BGH_SET(bgh30_request,((idx+1)<<8)|(bgh30_goods[idx].kind?amount:1));BGH_SET(bgh23_tp_page,0);BGH_SET(bgh_menu_open,0);BGH_SET(bgh_menu_release,1);}\n        return;\n    }\n    const int page=BGH_GET(bgh23_tp_page);')
    h=one(h,'if(i==29||i==30){int mode=i==29?1:2;BGH_SET(bgh28_fly,BGH_GET(bgh28_fly)==mode?0:mode);return;}','if(i==29){BGH_SET(bgh28_fly,!BGH_GET(bgh28_fly));return;}\n    if(i==30){BGH_SET(bgh23_tp_page,5);return;}')
    h=one(h,'const int new_work=speed>100||','const int new_work=BGH_GET(bgh30_request)||speed>100||')
    h=one(h,'bgh23_invalidate();bgh28_fly_reset();','bgh23_invalidate();bgh30_cancel();bgh28_fly_reset();')
    h=one(h,'            if(bgh23_step(c,actor,now))','            if(BGH_GET(bgh30_request)&&now<bgh23_warp_until)bgh30_cancel();\n            if(bgh30_shop_step(c,actor,now)){__atomic_store_n(&bgh_update_lock,0,__ATOMIC_RELEASE);return;}\n            if(bgh23_step(c,actor,now))')
    h=one(h,read('bgh_v027d3_input.h'),read('bgh_v027d4_input.h'))
    out[base.HEADER]=h.encode('utf-8');out[base.INC]=read('bgh_v027d4_menu.inc').encode('utf-8');return out

def plan(root):
    if (root/base.INC).is_file() and (root/base.INC).read_bytes()==(HERE/'bgh_v027d3_menu.inc').read_bytes():
        dev2.require_speed_hooks(root)
        with contextlib.redirect_stdout(io.StringIO()):dev3.verify(root)
        gen=dev3.manifest(root)[1]['generated']
        return DEV3_ORIGIN,dev4_plan({r:(root/r).read_bytes() for r in dev3.HOST}),gen,[]
    origin,edits,gen,changes=dev3.plan(root)
    return origin,dev4_plan(edits),gen,changes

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
    print('V0.2.7-dev4 applied; original '+origin+' backed up. No lifter regeneration.',flush=True)
    return gen

def verify(root):
    _,m=manifest(root);validate_sources(root,m)
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('Executable still matches previous version')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('New executable markers missing')
    if any(base.contains(root/base.EBOOT,FORBIDDEN)):raise RuntimeError('Removed feature still present in executable')
    print('BUILD-PRUEFUNG OK: V0.2.7-dev4, native shop + Epona + DE/EN. Static verification only.')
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
