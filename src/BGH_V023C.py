# SPDX-License-Identifier: GPL-3.0-only
# Private combined V0.2.3: Test 1 or Test 2 -> all 14 menu entries in one build.
import argparse, ast, hashlib, json, mmap, os, pathlib, re, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023B as previous
import BGH_V023 as old
import BGH_Apply as base
import BGH_V023C_Hooks as hooks
BACK='bawertL_OoTR_Backup_V0.2.3_Complete'
GEN='work/lift/sa/gen/code_002.c'
EDIT=(base.HEADER,base.INC,old.NEW,base.PATCH)
FILES=EDIT+(GEN,base.EBOOT,base.IMAGE)

def file_set(gen):return EDIT+(gen,base.EBOOT,base.IMAGE)
IMAGE_SHA='f77dd8d6448b4204ae2be6c91872f6a3ca4ae64fc6566e7b3ed0c3b908d98ee2'
MARKERS=(b'V0.2.3  |  PS5',b'Maximale Herzen',b'One Hit Kill',b'Schadensmultiplikator',b'BGH V0.2.3 combat:',b'BGH V0.2.3 T2: hearts',b'BGH V0.2.3 T2: refill',b'Teleportation',b'Unendlich Bomben',b'Unendlich Pfeile')

def one(s,a,b):return old.one(s,a,b)
def digest(b):return hashlib.sha256(b).hexdigest()

def header_plan(h):
    h=one(h,'static int bgh23_hearts, bgh23_jump_edit;','static int bgh23_hearts, bgh23_jump_edit, bgh23_ohk;\nstatic int bgh23_damage_mult=1;')
    h=one(h,'case 11:return BGH_GET(bgh23_hearts)!=0; default:return 0;','case 11:return BGH_GET(bgh23_hearts)!=0; case 12:return BGH_GET(bgh23_ohk); case 13:return BGH_GET(bgh23_damage_mult); default:return 0;')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.3 Test 2','bawertL Zelda OoTR Cheat Menu V0.2.3')
    a=h.index('    if(BGH_GET(bgh23_jump_edit)) {');b=h.index('\n}\n/* Called on the connected controller',a)
    h=h[:a]+'''    const int edit=BGH_GET(bgh23_jump_edit);
    if(edit) {
        if(edge&(64|128|4|8)){BGH_SET(bgh23_jump_edit,0);return;}
        if(edge&(16|32)) {
            int v=bgh_menu_value(edit)+(edge&32?1:-1);
            if(edit==13) {
                if(v<1)v=1;
                if(v>10)v=10;
                BGH_SET(bgh23_damage_mult,v);
            } else {
                if(v<0)v=0;
                if(v>5)v=5;
                if(v)BGH_SET(bgh_jump_mult,v);
                BGH_SET(bgh_jump_on,v!=0);
            }
        }
        return;
    }
    if (edge&128) { BGH_SET(bgh_menu_open,0); BGH_SET(bgh_menu_release,1); return; }
    /* Logical indices stable; seven rows in each column. */
    static const int right[]={11,9,7,8,12,13,10};
    int i=BGH_GET(bgh_menu_selected), col=i>=7, row=i;
    if(col){row=0;while(row<6 && right[row]!=i)++row;}
    if(edge&4)row=(row+6)%7;
    if(edge&8)row=(row+1)%7;
    if(edge&16)col=0;
    if(edge&32)col=1;
    i=col?right[row]:row;
    BGH_SET(bgh_menu_selected,i);
    if(!(edge&64))return;
    if(i==1 || i==13){BGH_SET(bgh23_jump_edit,i);return;}
    if(i==10){BGH_SET(bgh23_tp_page,1);return;}
    if(i==9){BGH_SET(bgh23_wallet,1);return;}
    if(i==11){BGH_SET(bgh23_hearts,1);return;}
    if(i==12){BGH_SET(bgh23_ohk,!BGH_GET(bgh23_ohk));return;}
    int *flags[]={&bgh_rupee_on,0,&bgh_god_on,&bgh_magic_on,&bgh_fall_on,&bgh_dive_on,&bgh_depth_on,&bgh23_bombs,&bgh23_arrows};
    if(i>=0&&i<9&&flags[i])BGH_SET(*flags[i],!BGH_GET(*flags[i]));'''+h[b:]
    h=one(h,'||BGH_GET(bgh23_hearts)||BGH_GET(bgh23_tp_request);','||BGH_GET(bgh23_hearts)||BGH_GET(bgh23_tp_request)||BGH_GET(bgh23_ohk)||BGH_GET(bgh23_damage_mult)>1;')
    h=one(h,'#include "bgh_v023_runtime.h"',(HERE/'bgh_v023c_combat.h').read_text(encoding='utf-8')+'\n#include "bgh_v023_runtime.h"')
    return h

def lifter_contract(s):
    # The installed V0.2.0 and V0.2.1 hook helpers use different comment
    # labels. Never reconstruct/replace the historical helper by text.
    if 'bgh23_combat_hooks' in s:
        raise RuntimeError('Existing combined lifter patch; restore first')
    tree=ast.parse(s)
    defs={}
    for name in ('patch_file','bgh_v2_hooks','bgh_dive_hooks'):
        nodes=[n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name==name]
        if len(nodes)!=1:raise RuntimeError('Lifter function missing or ambiguous: '+name)
        defs[name]=nodes[0]
    n=defs['patch_file']
    if [a.arg for a in n.args.args]!=['s','name','protect_hearts']:
        raise RuntimeError('Unsupported lifter signature')
    expected=ast.dump(ast.parse('out = bgh_dive_hooks(bgh_v2_hooks(s)) if protect_hearts else s').body[0],include_attributes=False)
    if sum(ast.dump(x,include_attributes=False)==expected for x in ast.walk(n))!=1:
        raise RuntimeError('Existing guarded BGH lifter call missing or ambiguous')
    return n

def lifter_text(s):
    # Preserve the complete installed legacy lifter; add only our wrapper.
    n=lifter_contract(s)
    lines=s.splitlines(keepends=True)
    helper=(HERE/'BGH_V023C_Hooks.py').read_text(encoding='utf-8')
    wrapper='''\n_bgh23_original_patch_file = patch_file
def patch_file(s, name, protect_hearts=False):
    result = _bgh23_original_patch_file(s, name, protect_hearts)
    if protect_hearts and bgh23_has_definition(s):
        return bgh23_combat_result(result)
    return result
\n'''
    at=n.end_lineno
    out=''.join(lines[:at])+'\n'+helper+'\n'+wrapper+''.join(lines[at:])
    ast.parse(out);return out

def locate_generated(root):
    # Use the same definition recognition as the analysis that found these
    # functions. Do not treat quoted/commented signatures as definitions.
    folder=root/'work/lift/sa/gen'
    paths=sorted(folder.glob('code_*.c'))
    if not paths:raise RuntimeError('Generated code directory empty: '+str(folder))
    names=('f_804bd8c0','f_804a58d0')
    patterns={n:hooks.bgh23_definition(n,True) for n in names}
    found={n:[] for n in names}
    # Fast byte prefilter; regex only for files containing the symbol.
    for p in paths:
        if not p.stat().st_size:continue
        with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
            for n in names:
                needle=n.encode(); pos=0; seen=set()
                while True:
                    hit=mm.find(needle,pos)
                    if hit<0:break
                    pos=hit+len(needle)
                    start=mm.rfind(b'\n',0,hit)+1
                    if start in seen:continue
                    seen.add(start)
                    m=patterns[n].match(mm,start)
                    if m:found[n].append((p,m.start(),m.end()))
    bad=[n+'='+str(len(found[n]))+' definition(s)' for n in names if len(found[n])!=1]
    if bad:raise RuntimeError('Generated definitions: '+', '.join(bad)+'; scanned '+str(len(paths))+' files; nothing changed. Paths: '+str({n:[p.name for p,_,_ in found[n]] for n in names}))
    return {n:found[n][0] for n in names}

def generated_plan(root,verify=False,locations=None,clean=False):
    locations=locate_generated(root) if locations is None else locations
    def body_at(n):
        p,a,h=locations[n]
        with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
            end=re.compile(rb'(?m)^\}[ \t]*\r?$').search(mm,h)
            if end is None:raise RuntimeError('Unterminated function: '+n)
            raw=mm[a:end.end()]
        return p,a,raw,raw.decode('utf-8').replace('\r\n','\n')
    p,a,raw,body=body_at('f_804bd8c0')
    _,_,_,fall_body=body_at('f_804a58d0')
    if clean:
        if verify or 'bgh_heal(' in body or 'bgh_skip_fall(' in fall_body or body.count('hos_oot_damage(')!=2:
            raise RuntimeError('Expected original health/fall code')
    else:
        if not re.match(r'^\s*void[ \t]+f_804bd8c0[^\n]*\n#if defined\(__PROSPERO__\)\n    bgh_heal\(c\);[^\n]*\n#endif\n',body) or body.count('hos_oot_damage(')!=2:
            raise RuntimeError('Existing guarded health hooks missing in '+p.name)
        if not re.match(r'^\s*void[ \t]+f_804a58d0[^\n]*\n#if defined\(__PROSPERO__\)\n    if \(bgh_skip_fall\(c\)\) return;[^\n]*\n#endif\n',fall_body):
            raise RuntimeError('Existing guarded fall hook missing')
    off=hooks.bgh23_combat_site(body,verify)
    # The source offset must be mapped from normalized LF to original bytes;
    # unlike a single global newline assumption this also handles mixed files.
    before=body[:off].encode('utf-8')
    lines=before.count(b'\n')
    raw_lines=raw.splitlines(keepends=True)
    raw_off=sum(map(len,raw_lines[:lines]))+len(before.rsplit(b'\n',1)[-1])
    if raw[raw_off:raw_off+1]!=b'{':raise RuntimeError('Combat CAS byte offset mismatch')
    rel=p.relative_to(root).as_posix()
    with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
        incs=list(re.compile(rb'(?m)^#include "a64\.h"[ \t]*\r?\n').finditer(mm))
        if len(incs)!=1:raise RuntimeError('Generated combat include missing/ambiguous: '+p.name)
        inc=incs[0].end()
        nl=b'\r\n' if mm[inc-2:inc]==b'\r\n' else b'\n'
        def enc(s):return s.encode().replace(b'\n',nl)
        if verify:
            # Check exactly one declaration and call, allowing mixed line endings.
            for text in (hooks.BGH23_DECL,hooks.BGH23_CALL):
                pattern=rb'\r?\n'.join(re.escape(x) for x in text.encode().split(b'\n'))
                if len(list(re.compile(pattern).finditer(mm)))!=1:raise RuntimeError('Combat declaration/call missing or ambiguous: '+p.name)
            return rel,[]
        if mm.find(b'bgh23_combat_commit')>=0:raise RuntimeError('Unexpected existing combat patch')
        return rel,[(inc,enc(hooks.BGH23_DECL)),(a+raw_off,enc(hooks.BGH23_CALL))]

def prior_sources(root):
    # Detect actual installed menu, not existence of an old backup directory.
    menu=(root/base.INC).read_bytes()
    if menu==(HERE/'bgh_v023b_menu.inc').read_bytes():
        module=previous; stage='V0.2.3 Test 2'
    elif menu==(HERE/'bgh_v023_menu.inc').read_bytes():
        module=old; stage='V0.2.3 Test 1'
    else:
        raise RuntimeError('Unsupported installed menu; expected V0.2.3 Test 1 or Test 2. Nothing changed.')
    if (root/module.BACK/'manifest.json').exists():
        # Present but invalid manifests must not be bypassed.
        module.verify(root)
    else:
        print('Previous manifest missing; checking exact reconstructed source and executable markers.',flush=True)
        baseline={base.HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),base.INC:(HERE/'bgh_menu.inc').read_bytes()}
        expected=old.source_plan(root,baseline)
        if module is previous:
            expected=previous.plan(root,expected)
        for rel,data in expected.items():
            if (root/rel).read_bytes()!=data:
                raise RuntimeError('Previous source differs from supported '+stage+': '+rel+'; nothing changed.')
        if not all(base.contains(root/base.EBOOT,module.MARKERS)):
            raise RuntimeError('Expected previous executable markers missing; nothing changed.')
        # Check the existing lifter and live generated hooks without replacing legacy code.
        verify_prior_lifter(root)
        print('Previous header/menu/runtime match; existing lifter interface checked. Fresh backup will be created. Old backups untouched.',flush=True)
    if module is previous:
        return stage,{r:(root/r).read_bytes() for r in previous.EDIT}
    if (root/old.NEW).read_bytes()!=old.runtime(root):
        raise RuntimeError('Unexpected previous runtime')
    return stage,previous.plan(root)


def verify_prior_lifter(root):
    # The exact prior header/menu/runtime, image and executable markers have
    # already been checked. The legacy lifter may predate the bundled V0.2.1
    # template (the actual analysis contains V0.2.0 guards). Check its active
    # interface and generated hooks instead of requiring a historical comment
    # or reverse-engineering the entire unmodified upstream file hash.
    raw=(root/base.PATCH).read_bytes()
    lifter_contract(raw.decode('utf-8').replace('\r\n','\n'))
    base.dive.verify_sources(root)
    print('Existing legacy lifter and diving hooks verified; preserved unchanged.',flush=True)

def plan(root):
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing')
    if base.sha(root/base.IMAGE)!=IMAGE_SHA:raise RuntimeError('Game image differs from the analyzed 1.1.1 build')
    stage,edits=prior_sources(root)
    edits[base.HEADER]=header_plan(edits[base.HEADER].decode('utf-8')).encode('utf-8')
    edits[base.INC]=(HERE/'bgh_v023c_menu.inc').read_bytes()
    # Keep the original lifter byte-for-byte; the hook is applied to one existing C file.
    edits[base.PATCH]=(root/base.PATCH).read_bytes()
    gen_rel,gen=generated_plan(root)
    print('Combat definition and exact CAS verified in '+gen_rel,flush=True)
    return stage,edits,gen_rel,gen

def manifest(root):
    back=root/BACK;m=json.loads((back/'manifest.json').read_text(encoding='utf-8'))
    gen=m.get('generated',GEN)
    # Longshot splits profiled functions into code_hot_N.c (or code_hot.c).
    # The actual combat detail report places f_804bd8c0 in code_hot_6.c.
    # Keep paths strictly within the generated directory; no arbitrary names,
    # absolute paths, backslashes, or parent-directory components.
    if not isinstance(gen,str) or not re.fullmatch(r'work/lift/sa/gen/code_(?:[0-9]+|hot(?:_[0-9]+)?)\.c',gen):
        raise RuntimeError('Invalid generated path in manifest: '+repr(gen))
    if set(m['files'])!=set(file_set(gen)) or set(m['patched'])!=set(EDIT) or m['base'] not in ('V0.2.3 Test 1','V0.2.3 Test 2'):
        raise RuntimeError('Invalid complete-version manifest')
    return back,m

def apply(root):
    back=root/BACK;stage=root/(BACK+'.creating')
    if back.exists() or stage.exists():raise RuntimeError('Existing complete backup; restore before repeating')
    origin,edits,gen_rel,gen=plan(root)
    files=file_set(gen_rel)
    if set(edits)!=set(EDIT):raise RuntimeError('Unexpected edit set')
    needed=sum((root/r).stat().st_size for r in files)+(root/gen_rel).stat().st_size+1024**3
    if shutil.disk_usage(root).free<needed:raise RuntimeError('Insufficient backup/build space')
    print('Backing up '+origin+' before applying combined update.',flush=True)
    stage.mkdir();m={}
    for rel in files:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);m[rel]=base.sha(dst)
        if m[rel]!=base.sha(root/rel):raise RuntimeError('Backup hash mismatch: '+rel)
    (stage/'manifest.json').write_text(json.dumps({'base':origin,'generated':gen_rel,'files':m,'patched':{r:digest(v) for r,v in edits.items()}},indent=2),encoding='utf-8')
    stage.rename(back)
    for rel,data in edits.items():
        if base.sha(root/rel)!=digest(data):base.put(root/rel,data)
    base.insert_file(root/gen_rel,gen)
    actual,_=generated_plan(root,True)
    if actual!=gen_rel:raise RuntimeError('Generated path changed unexpectedly')
    print('V0.2.3 source update applied: 14 functions. Original console untouched.',flush=True)

def verify(root):
    back,m=manifest(root)
    for rel,h in m['patched'].items():
        if base.sha(root/rel)!=h:raise RuntimeError('Source hash mismatch: '+rel)
    actual,_=generated_plan(root,True)
    if actual!=m.get('generated',GEN):raise RuntimeError('Generated path changed after build')
    base.dive.verify_sources(root)
    if base.sha(root/base.IMAGE)!=m['files'][base.IMAGE]:raise RuntimeError('image.bin changed; DO NOT transfer')
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('eboot.bin unchanged')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('V0.2.3 executable markers missing')
    print('BUILD-PRUEFUNG OK: V0.2.3, 14 functions. Static verification only.')
    print(root/base.EBOOT)

def restore(root):
    back,m=manifest(root)
    for rel,h in m['files'].items():
        if base.sha(back/rel)!=h:raise RuntimeError('Backup corrupted: '+rel)
    for rel,h in m['files'].items():
        dst=root/rel;tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=h:raise RuntimeError('Restore hash mismatch: '+rel)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print(m['base']+' restored. Restore separately saved PS5 executable manually.')

def recover_fast(root):
    back,m=manifest(root)
    for rel,h in m['files'].items():
        if base.sha(back/rel)!=h:raise RuntimeError('Backup hash mismatch: '+rel)
    for rel in EDIT:
        if rel==base.PATCH:continue
        if base.sha(root/rel)!=m['patched'][rel]:raise RuntimeError('Installed combined source mismatch: '+rel)
    if base.sha(root/base.IMAGE)!=m['files'][base.IMAGE]:raise RuntimeError('Installed image changed')
    gen,_=generated_plan(root,True)
    if gen!=m.get('generated',GEN):raise RuntimeError('Generated path changed after aborted build')
    base.dive.verify_sources(root)
    original=(back/base.PATCH).read_bytes()
    lifter_contract(original.decode('utf-8').replace('\r\n','\n'))
    current=base.sha(root/base.PATCH)
    if current not in (m['patched'][base.PATCH],m['files'][base.PATCH]):raise RuntimeError('Unexpected lifter change')
    if current!=m['files'][base.PATCH]:
        base.put(root/base.PATCH,original)
        print('Original game-code generator restored from verified backup.',flush=True)
    if m['patched'][base.PATCH]!=m['files'][base.PATCH]:
        m['patched'][base.PATCH]=m['files'][base.PATCH]
        base.put(back/'manifest.json',json.dumps(m,indent=2).encode('utf-8'))
    print('Existing 14-function sources and combat hook verified; no repeated installation.',flush=True)
    return gen


def fast_install(root):
    if os.name!='nt':raise RuntimeError('Windows installer only')
    # This title-only route requires the already generated local game image.
    local_image=root/'work/lift/sa/image/image.bin'
    if not local_image.is_file() or base.sha(local_image)!=IMAGE_SHA:raise RuntimeError('Missing/mismatched lifted game image; no build started')
    if (root/BACK).exists():
        gen=recover_fast(root)
    else:
        apply(root)
        gen=manifest(root)[1]['generated']
    if subprocess.run([sys.executable,'-I','-u',str(HERE/'BGH_V023C_Fastbuild.py'),'--root',str(root),'--generated',gen],cwd=root).returncode:
        raise RuntimeError('Fast build not completed; current sources and backup kept. Do not transfer.')
    verify(root)

def main():
    p=argparse.ArgumentParser();p.add_argument('action',choices=['check','apply','install','verify','restore','fast-install']);p.add_argument('--root',required=True,type=pathlib.Path);a=p.parse_args();root=a.root.resolve()
    if a.action=='check':
        if (root/BACK).exists() or (root/(BACK+'.creating')).exists():raise RuntimeError('Existing complete backup; restore before repeating')
        stage,edits,gen_rel,gen=plan(root)
        print('QUELLPRUEFUNG OK: '+stage+'; '+gen_rel+'; no files changed.')
    elif a.action in ('install','fast-install'):
        fast_install(root)
    else:{'apply':apply,'verify':verify,'restore':restore}[a.action](root)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
