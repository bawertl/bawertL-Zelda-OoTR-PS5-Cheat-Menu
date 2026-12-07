# SPDX-License-Identifier: GPL-3.0-only
"""V0.2.3 public 13-function release. Standalone first installation and incremental migration with verified backup."""
import argparse, contextlib, hashlib, io, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023C as c
import BGH_V023 as old
import BGH_V023B as previous
import BGH_Apply as base
import BGH_Hearts as legacy
BACK='bawertL_OoTR_Backup_V0.2.3_Release13'
HOST=(base.HEADER,old.NEW,base.INC)
MARKERS=tuple(x for x in c.MARKERS if x not in (b'BGH V0.2.3 T2: hearts',b'Maximale Herzen'))+(b'bawertL Zelda OoTR Cheat Menu V0.2.3 (13 functions)',)
FORBIDDEN=(b'Maximale Herzen',b'BGH V0.2.3 hearts fix:',b'BGH V0.2.3 T2: hearts')
COMBINED=('V0.2.3 (14 functions)','V0.2.3 Heartfix')
CLEAN_ORIGIN='Clean Oberon 3.0.0'
EARLY_ORIGIN='V0.2.1'
MULTIGEN=(CLEAN_ORIGIN,EARLY_ORIGIN)
# Exact published V0.2.1 templates, verified against the v0.2.1 tag.
EARLY_HASHES={base.HEADER:'7bf5d39a39498fa8061b3c09d5642f21f993d14ce62b7b0b0ced9500f040b779',
              base.INC:'6721f7ff047c7f17bd7d39c49c8e22a79639bdb1b1280344e8f225e23256b0b0'}
CLEAN_HOST=set(HOST)|{base.MAIN,base.HID,base.MENU,base.DAMAGE}

def generated_path(rel):
    import re
    return isinstance(rel,str) and re.fullmatch(r'work/lift/sa/gen/code_(?:[0-9]+|hot(?:_[0-9]+)?)\.c',rel) is not None

def is_clean(root):
    return not any((root/r).exists() for r in HOST)

def final_from_prior(root, prior):
    combined=previous.plan(root,prior)
    combined[base.HEADER]=c.header_plan(combined[base.HEADER].decode('utf-8')).encode('utf-8')
    combined[base.INC]=(HERE/'bgh_v023c_menu.inc').read_bytes()
    return release_plan(legacy.heart_plan(combined))

def clean_release_plan(root):
    if any((root/name).exists() for name in (base.BACK,old.BACK,previous.BACK,c.BACK,legacy.BACK)):
        raise RuntimeError('Existing BGH backup with missing installed sources; restore or use a clean Oberon folder.')
    if base.contains(root/base.EBOOT,[b'BGH cheats: wallet refill',b'bawertL Zelda OoTR Cheat Menu']).count(True):
        raise RuntimeError('Existing BGH executable with missing sources; clean build required.')
    edits,genmap=base.clean_plan(root,preserve_lifter=True)
    prior=old.source_plan(root,{r:edits[r] for r in (base.HEADER,base.INC)},clean_edits=edits)
    edits.update(final_from_prior(root,prior))
    locations=c.locate_generated(root)
    gen,combat=c.generated_plan(root,locations=locations,clean=True)
    changes={p.relative_to(root).as_posix():v for p,v in genmap.items()}
    changes.setdefault(gen,[]).extend(combat)
    if len(changes)>3 or any(not generated_path(r) for r in changes):
        raise RuntimeError('Unexpected generated first-install source set')
    return CLEAN_ORIGIN,edits,gen,changes

def early_release_plan(root):
    if (root/old.NEW).exists() or not all(base.sha(root/r)==h for r,h in EARLY_HASHES.items()):
        raise RuntimeError('Expected exact published V0.2.1 sources')
    if not all(base.contains(root/base.EBOOT,[b'bawertL Zelda OoTR Cheat Menu V0.2.1',b'BGH cheats: wallet refill',b'Kein Fallschaden'])):
        raise RuntimeError('Expected V0.2.1 executable markers missing')
    # The original V0.2.1 installer has already applied the two basic hooks.
    # Plan the two additional diving hooks and combat hook without changing the lifter.
    genmap=base.dive.plan(root)
    baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),base.INC:(HERE/'bgh_menu.inc').read_bytes()}
    prior=old.source_plan(root,baseline,pending_dive=True)
    edits=final_from_prior(root,prior)
    gen,combat=c.generated_plan(root)
    changes={p.relative_to(root).as_posix():v for p,v in genmap.items()}
    changes.setdefault(gen,[]).extend(combat)
    if len(changes)>2 or any(not generated_path(r) for r in changes):
        raise RuntimeError('Unexpected generated V0.2.1 migration source set')
    return EARLY_ORIGIN,edits,gen,changes

def sha_bytes(b):return hashlib.sha256(b).hexdigest()
current_image=legacy.current_image

def release_plan(edits):
    out=dict(edits)
    h=out[base.HEADER].decode('utf-8')
    h=old.one(h,'static int bgh23_hearts, bgh23_jump_edit, bgh23_ohk;','static int bgh23_jump_edit, bgh23_ohk;')
    h=old.one(h,'static uint64_t bgh23_health_actor;\nstatic int bgh23_health_max;\nstatic int64_t bgh23_health_ns;\n','')
    h=old.one(h,' case 11:return BGH_GET(bgh23_hearts)!=0;','')
    h=old.one(h,'hos_log("bawertL Zelda OoTR Cheat Menu V0.2.3");','hos_log("bawertL Zelda OoTR Cheat Menu V0.2.3 (13 functions)");')
    a=h.index('    /* Logical indices stable; seven rows in each column. */')
    b=h.index('    BGH_SET(bgh_menu_selected,i);',a)
    h=h[:a]+'''    /* Preserve logical cheat IDs; right column has six entries. */
    static const int right[]={9,7,8,12,13,10};
    int i=BGH_GET(bgh_menu_selected), col=i>=7, row=i;
    if(col){row=0;while(row<5 && right[row]!=i)++row;}
    if(edge&4)row=(row+(col?5:6))%(col?6:7);
    if(edge&8)row=(row+1)%(col?6:7);
    if(edge&16)col=0;
    if(edge&32){col=1;if(row>5)row=5;}
    i=col?right[row]:row;
'''+h[b:]
    import re
    h,n=re.subn(r'^    if\(i==11\)\{[^\n]*\}\n','',h,flags=re.M)
    if n!=1:raise RuntimeError('Expected exactly one legacy heart action')
    h=old.one(h,'||BGH_GET(bgh23_hearts)','')
    a=h.index('    if(lp && mp && cur && max>=12 && max<=80')
    b=h.index('    if(BGH_GET(bgh_god_on)',a)
    h=h[:a]+h[b:]
    if 'bgh23_heart' in h or 'bgh23_health_' in h:raise RuntimeError('Legacy heart state remains')
    out[base.HEADER]=h.encode('utf-8')
    r=out[old.NEW].decode('utf-8')
    a=r.index('/* One-shot native GameData request.') if '/* One-shot native GameData request.' in r else r.index((HERE/'bgh_v023_hearts.h').read_text(encoding='utf-8'))
    b=r.index('static int bgh23_step(',a)
    r=r[:a]+r[b:]
    r,n=re.subn(r'^    (?:BGH_SET\(bgh23_hearts,0\);|if\(__atomic_exchange_n\(&bgh23_hearts,0,__ATOMIC_ACQ_REL\)\)[^\n]*)\n','',r,flags=re.M)
    if n!=2:raise RuntimeError('Expected two legacy heart requests')
    r=old.one(r,'&&!BGH_GET(bgh23_hearts)','')
    if 'bgh23_heart' in r or 'bgh23_max_hearts' in r:raise RuntimeError('Legacy heart runtime remains')
    out[old.NEW]=r.encode('utf-8')
    out[base.INC]=(HERE/'bgh_v023_release_menu.inc').read_bytes()
    return out

def plan(root):
    current_image(root)
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing')
    if is_clean(root):return clean_release_plan(root)
    if not (root/base.HEADER).exists() or not (root/base.INC).exists():
        raise RuntimeError('Incomplete prior BGH installation; use its restore first.')
    if not (root/old.NEW).exists() and all(base.sha(root/r)==h for r,h in EARLY_HASHES.items()):
        return early_release_plan(root)
    if (root/legacy.BACK/'manifest.json').exists():
        with contextlib.redirect_stdout(io.StringIO()):legacy.verify(root)
        gen=legacy.manifest(root)[1]['generated']
        return 'V0.2.3 Heartfix',release_plan({r:(root/r).read_bytes() for r in HOST}),gen,[]
    # A completed Heartfix can exist even if its backup was moved or is
    # unavailable. Reconstruct the exact shipped host sources, including the
    # Heartfix menu, rather than falling back to Test 1/2 detection. Do not
    # accept a modified menu or skip the validation of a present manifest.
    baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),
              base.INC:(HERE/'bgh_menu.inc').read_bytes()}
    # Detect the exact Heartfix menu before calling source_plan (which also
    # verifies the diving hooks and upstream host source).
    original_menu=(HERE/'bgh_v023c_menu.inc').read_bytes().decode('utf-8')
    old_status='r==5?"Herz-Anfrage gesendet – Anzeige prüfen":r==6?"20 Herzen bereits vorhanden":r==-3?"Herz-Anfrage nicht möglich – Voraussetzungen fehlen"'
    new_status='r==5?"20 Herzen in Spieldaten bestätigt – Anzeige prüfen":r==6?"20 Herzen bereits vorhanden":r==7?"Herz-Anfrage läuft":r==-3?"Herz-Anfrage abgelehnt – Voraussetzungen fehlen":r==-4?"Maximale Herzen nicht übernommen":r==-5?"Maximale Herzen gesetzt – Auffüllen nicht bestätigt"'
    heart_menu=old.one(original_menu,old_status,new_status).encode('utf-8')
    if (root/base.INC).read_bytes()==heart_menu:
        combined=previous.plan(root,old.source_plan(root,baseline))
        combined[base.HEADER]=c.header_plan(combined[base.HEADER].decode('utf-8')).encode('utf-8')
        combined[base.INC]=(HERE/'bgh_v023c_menu.inc').read_bytes()
        expected=legacy.heart_plan(combined)
        for rel,data in expected.items():
            if (root/rel).read_bytes()!=data:
                raise RuntimeError('Installed Heartfix source differs: '+rel+'; nothing changed.')
        if not all(base.contains(root/base.EBOOT,legacy.MARKERS)):
            raise RuntimeError('Installed Heartfix executable markers missing; nothing changed.')
        c.verify_prior_lifter(root)
        gen,_=c.generated_plan(root,True)
        print('Previous Heartfix verified from exact sources and executable markers; old manifest not required.',flush=True)
        return 'V0.2.3 Heartfix',release_plan(expected),gen,[]
    # Use the established previous-version detection and exact source reconstruction.
    origin,edits,gen,changes=legacy.plan(root)
    return origin,release_plan(edits),gen,changes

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
    print('13-function release applied; original '+origin+' backed up. No lifter regeneration.',flush=True)
    return gen

def verify(root):
    _,m=manifest(root);validate_sources(root,m)
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('Executable still matches previous version')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('New executable markers missing')
    if any(base.contains(root/base.EBOOT,FORBIDDEN)):raise RuntimeError('Removed heart feature still present in executable')
    print('BUILD-PRUEFUNG OK: V0.2.3, 13 functions. Release present. Static verification only.')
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
