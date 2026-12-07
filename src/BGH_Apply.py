# SPDX-License-Identifier: GPL-3.0-only
# bawertL Zelda OoTR Cheat Menu V0.2.2 - standalone Windows installer.
import argparse, hashlib, json, mmap, os, pathlib, re, shutil, subprocess, sys
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_Dive_Patch as dive
BACK = 'bawertL_OoTR_Backup_V0.2.2_DivingTest'
TITLE = 'dist/PPSA93339'
HEADER = 'host/bgh_cheats_ps5.h'
MENU = 'gpu/vk/vk_menu.cpp'
INC = 'gpu/vk/bgh_menu.inc'
HID = 'host/nn_hid.c'
DAMAGE = 'host/oot_damage.c'
PATCH = 'nx2/oot_patches.py'
MAIN = 'host/hos_main.c'
CLEAN = {
    MAIN: 'ddaf6ed0ab6dd3bc1902d1731d6b1c8abc4893882402ff983b1c407dc011f921',
    HID: 'c169a0e1b1874036c2d471c5918fb755bf12e3a8d4c36ffa256c33258ea88d96',
    DAMAGE: 'e3626a0c26f7d5a443099a97fe1a68b54d4d522ba82a9825426330b68caa6b28',
    PATCH: 'e822057338e3fd42b81c8d27f7996aa95f00949687d853e09c9a6252ef4ba7d9',
}
MARKERS=(b'V0.2.2  |  Longshot Oberon  |  PS5',b'bawertL Zelda OoTR Cheat Menu V0.2.2',b'bawertL Zelda OoTR Cheat Menu',b'BGH cheats: wallet refill',b'Unendlich Magie',b'Kein Fallschaden',b'Unendlich Tauchen',b'Erh\xc3\xb6hte Tauchtiefe (20)',b'BGH diving: timer or count limit bypass',b'BGH diving: depth')
REMOVED=(b'Unendlich Munition',b'Laufgeschwindigkeit',b'Flugmodus')
MAIN_ANCHOR = b'void hos_oot_lift_player(Ctx *c, uint64_t actor) {\n'
MAIN_REPL = b'#include "bgh_cheats_ps5.h"\n\n' + MAIN_ANCHOR + b'#if defined(__PROSPERO__)\n    bgh_zelda_step(c, actor);\n#endif\n'
HID_ANCHOR = b'        buttons = hold_toggle_apply(&toggles, buttons, enabled, reset || pause) | taps;\n'
HID_REPL = HID_ANCHOR + b'#if defined(__PROSPERO__)\n        extern uint64_t bgh_zelda_input(uint64_t buttons, int blocked);\n        buttons = bgh_zelda_input(buttons, menu_open || hos_oc_wait != 0);\n#endif\n'
HOOKS={b'f_804a58d0':b'    if (bgh_skip_fall(c)) return; /* BGH V0.2.1 fall */\n',b'f_804bd8c0':b'    bgh_heal(c); /* BGH V0.2.1 hearts */\n'}
DECL=b'\n#if defined(__PROSPERO__)\nextern int bgh_skip_fall(Ctx *c);\nextern void bgh_heal(Ctx *c);\n#endif\n'

def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''): h.update(b)
    return h.hexdigest()
def put(p,b):
    tmp=p.with_name(p.name+'.bgh.tmp');tmp.write_bytes(b);os.replace(tmp,p)
def replace(s,old,new,name,count=1):
    if s.count(old)!=count:raise RuntimeError(name+': Patchstelle nicht eindeutig ('+str(s.count(old))+').')
    return s.replace(old,new,count)
def edit_text(path,fn):
    b=path.read_bytes(); crlf=b'\r\n' in b
    s=b.decode('utf-8').replace('\r\n','\n'); s=fn(s)
    return s.replace('\n','\r\n').encode('utf-8') if crlf else s.encode('utf-8')
def menu(s):
    s=replace(s,'void menu_tick() {','#include "bgh_menu.inc"\n\nvoid menu_tick() {','menu tick')
    a='    pad_held = raw;'
    s=replace(s,a,a+'\n    bgh_overlay_input(raw,open_now.load(std::memory_order_relaxed));','raw pad')
    a='return startup_on.load(std::memory_order_acquire) || opts.show_fps || open_now.load(std::memory_order_relaxed);'
    s=replace(s,a,a[:-1]+' || bgh_overlay_visible();','overlay showing')
    s=replace(s,'if (!start && !fps && !open) {','if (!start && !fps && !open && !bgh_overlay_visible()) {','menu record')
    s=replace(s,'if (!open && !fps) return;','if (!open && !fps && !bgh_overlay_visible()) return;','menu record image')
    s=replace(s,'    if (open) draw_menu(c);','    if (open) draw_menu(c);\n    if (bgh_overlay_visible()) bgh_overlay_draw(c);','draw menu',2)
    return s
def hid(s):
    a='        const int menu_open = rx_option(1, 0);'
    s=replace(s,a,'''#if defined(__PROSPERO__)
        extern int bgh_menu_block(void);
        const uint32_t bgh_chord=(1u<<HOS_PAD_LSTICK)|(1u<<HOS_PAD_RSTICK);
        const int bgh_block=bgh_menu_block() || (((uint32_t)pad_raw_now & bgh_chord)==bgh_chord);
        const int menu_open = rx_option(1, 0) || bgh_block;
#else
'''+a+'\n#endif','HID menu')
    a='        buttons = bgh_zelda_input(buttons, menu_open || hos_oc_wait != 0);'
    s=replace(s,a,a+'''
        if (bgh_block) { buttons=0; memset(stick,0,sizeof stick); }''','HID cheats')
    a='        __atomic_store_n(&free_camera_axes, axes, __ATOMIC_RELAXED);'
    s=replace(s,a,'''#if defined(__PROSPERO__)
        if (bgh_block) { buttons=0; memset(stick,0,sizeof stick); }
#endif
'''+a,'HID final')
    return s
def damage(s):
    return replace(s,'    if (hos_oot_hearts_enabled()) return old;','''#ifdef __PROSPERO__
    extern int bgh_god_enabled(void);
    if (bgh_god_enabled()) return old;
#endif
    if (hos_oot_hearts_enabled()) return old;''','damage')
# Patch the lifter too, so regenerated C retains the two narrowly scoped hooks.
LIFTER_HELPER='''\n# BGH V0.2.1: guarded hooks only in the supported build.\ndef bgh_v2_hooks(s):\n    hooks = (("f_804a58d0", "    if (bgh_skip_fall(c)) return; /* BGH V0.2.1 fall */\\n"),\n             ("f_804bd8c0", "    bgh_heal(c); /* BGH V0.2.1 hearts */\\n"))\n    for name, line in hooks:\n        head = "void " + name + "(Ctx *__restrict A64_NOESC c) {\\n"\n        if s.count(head) == 1 and line not in s:\n            s = s.replace(head, head + "#if defined(__PROSPERO__)\\n" + line + "#endif\\n", 1)\n            decl = '\\n#if defined(__PROSPERO__)\\nextern int bgh_skip_fall(Ctx *c);\\nextern void bgh_heal(Ctx *c);\\n#endif\\n'\n            if decl not in s: s = s.replace('#include "a64.h"\\n', '#include "a64.h"\\n' + decl, 1)\n    return s\n\n'''
def lifter(s):
    a='def patch_file(s, name, protect_hearts=False):'
    s=replace(s,a,LIFTER_HELPER+a,'lifter helper')
    return replace(s,'    out = s\n    d = patch_dynres(out)','    out = bgh_v2_hooks(s) if protect_hearts else s\n    d = patch_dynres(out)','lifter call')
def gen_plan(root):
    found={k:[] for k in HOOKS}; plan={}
    for p in (root/'work/lift/sa/gen').glob('code_*.c'):
        if not p.stat().st_size:continue
        with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
            for k,hook in HOOKS.items():
                # Search for a definition, not the prototypes/calls.
                pat=re.compile(rb'void\s+'+k+rb'\s*\(Ctx\s*\*\s*__restrict\s+A64_NOESC\s+c\)\s*\{\r?\n')
                needle=b'void '+k; pos=0
                while True:
                    pos=mm.find(needle,pos)
                    if pos<0:break
                    m=pat.match(mm,pos)
                    if m:found[k].append(p);plan.setdefault(p,[]).append((m.end(),b'#if defined(__PROSPERO__)\n'+hook+b'#endif\n'))
                    pos+=len(needle)
            if p in plan:
                anchor=b'#include "a64.h"\n'; at=mm.find(anchor)
                if at<0:anchor=b'#include "a64.h"\r\n';at=mm.find(anchor)
                if at<0 or mm.find(anchor,at+len(anchor))>=0:raise RuntimeError(str(p)+': include anchor missing/ambiguous')
                plan[p].append((at+len(anchor),DECL))
    for k,v in found.items():
        if len(v)!=1:raise RuntimeError(k.decode()+': '+str(len(v))+' Definitionen; keine Aenderung.')
    return plan
def insert_file(p,changes):
    tmp=p.with_name(p.name+'.bgh.tmp')
    with p.open('rb') as f,tmp.open('wb') as out:
        prev=0
        for at,data in sorted(changes):
            left=at-prev
            while left:
                b=f.read(min(left,1024*1024))
                if not b: raise RuntimeError("Unexpected EOF while patching "+str(p))
                out.write(b);left-=len(b)
            out.write(data);prev=at
        shutil.copyfileobj(f,out,1024*1024)
    os.replace(tmp,p)

# Backup paths are relative to the selected installation. No game data is shipped.
EBOOT=TITLE+'/eboot.bin'
IMAGE=TITLE+'/image.bin'

def patch_base_bytes(b, anchor, repl, label):
    if b.count(anchor)!=1:
        raise RuntimeError(label+': missing or ambiguous patch site; no changes made.')
    return b.replace(anchor,repl,1)

def clean_plan(root, preserve_lifter=False):
    for rel,want in CLEAN.items():
        if not (root/rel).is_file() or sha(root/rel)!=want:
            raise RuntimeError(rel+': unsupported source version. Use a clean Oberon 3.0.0 + matching bugfix build.')
    for rel in (HEADER,INC):
        if (root/rel).exists(): raise RuntimeError(rel+': existing cheat source; use its own restore first or a clean installation.')
    # Compose the base patches in memory; the standalone release adds its final sources before writing.
    raw=patch_base_bytes((root/HID).read_bytes(),HID_ANCHOR,HID_REPL,HID)
    crlf=b'\r\n' in raw
    hid_text=hid(raw.decode('utf-8').replace('\r\n','\n'))
    edits={MAIN:patch_base_bytes((root/MAIN).read_bytes(),MAIN_ANCHOR,MAIN_REPL,MAIN),
           HID:(hid_text.replace('\n','\r\n') if crlf else hid_text).encode('utf-8'),
           MENU:edit_text(root/MENU,menu), DAMAGE:edit_text(root/DAMAGE,damage),
           HEADER:(HERE/'bgh_cheats_ps5.h').read_bytes(),
           INC:(HERE/'bgh_menu.inc').read_bytes()}
    if not preserve_lifter:
        edits[PATCH]=edit_text(root/PATCH,lambda s:dive.lifter_text(lifter(s)))
    gen=gen_plan(root)
    for p,changes in dive.plan(root).items():gen.setdefault(p,[]).extend(changes)
    return edits,gen

def contains(path,markers):
    with path.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
        return [mm.find(k)>=0 for k in markers]

def apply(root):
    backup=root/BACK
    stage=root/(BACK+'.creating')
    if backup.exists() or stage.exists():
        raise RuntimeError('Backup or incomplete backup exists. Use Restore for a complete backup; never delete it blindly.')
    for rel in ('build.cmd',EBOOT,IMAGE):
        if not (root/rel).is_file(): raise RuntimeError('Missing '+rel+'; complete the original Oberon build first.')
    if contains(root/EBOOT,[b'BGH cheats: wallet refill'])[0]:
        raise RuntimeError('Existing BGH executable. Restore the earlier cheat version(s) or use a clean Oberon folder.')
    edits,gen=clean_plan(root)
    originals=[k for k in edits if k not in (HEADER,INC)]+[p.relative_to(root).as_posix() for p in gen]+[EBOOT,IMAGE]
    needed=sum((root/k).stat().st_size for k in originals)+max(p.stat().st_size for p in gen)+1024**3
    if shutil.disk_usage(root).free<needed: raise RuntimeError('Insufficient disk space for backup and patch (additional build space may be needed).')
    print('Backing up local files. No PS5 files are touched.',flush=True)
    stage.mkdir(); manifest={}
    for rel in originals:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);manifest[rel]=sha(dst)
        if sha(root/rel)!=manifest[rel]:raise RuntimeError('Backup verification failed: '+rel)
    (stage/'manifest.json').write_text(json.dumps({'files':manifest,'new':[HEADER,INC]},indent=2),encoding='utf-8')
    stage.rename(backup) # no original file is modified until all copies are complete
    for rel,data in edits.items():put(root/rel,data)
    for p,changes in gen.items():insert_file(p,changes)
    print('V0.2.2 standalone sources installed; original local files backed up.',flush=True)

def read_manifest(root):
    backup=root/BACK
    obj=json.loads((backup/'manifest.json').read_text(encoding='utf-8'))
    files=obj['files']
    required={MAIN,HID,MENU,DAMAGE,PATCH,EBOOT,IMAGE}
    if not required<=set(files) or obj.get('new')!=[HEADER,INC]:raise RuntimeError('Incomplete backup manifest.')
    for rel in files:
        p=pathlib.PurePosixPath(rel)
        if p.is_absolute() or '..' in p.parts or '\\' in rel or ':' in rel or (rel not in required and not re.fullmatch(r'work/lift/sa/gen/code_[^/]+\.c',rel)):
            raise RuntimeError('Invalid backup path: '+rel)
    return backup,files

def verify(root):
    dive.verify_sources(root)
    backup,files=read_manifest(root)
    if sha(root/IMAGE)!=files[IMAGE]:raise RuntimeError('image.bin changed; DO NOT transfer the executable alone. Use Restore or investigate.')
    if sha(root/EBOOT)==files[EBOOT]:raise RuntimeError('eboot.bin unchanged; DO NOT transfer.')
    if not all(contains(root/EBOOT,MARKERS)):raise RuntimeError('Expected menu markers missing; DO NOT transfer.')
    # Removed cheat labels are checked in our overlay source, not unrelated upstream UI strings.
    if any(k in (root/INC).read_bytes() for k in REMOVED):raise RuntimeError('Removed menu label remains.')
    for rel in (HEADER,INC):
        if sha(root/rel)!=sha(HERE/pathlib.Path(rel).name):raise RuntimeError('Unexpected cheat source: '+rel)
    print('BUILD-PRUEFUNG OK: V0.2.2 executable changed, image.bin unchanged, menu markers present.')
    print('Static verification only; PS5 runtime testing is still required.')
    print(root/EBOOT)

def restore(root):
    backup,files=read_manifest(root)
    for rel,digest in files.items():
        if sha(backup/rel)!=digest:raise RuntimeError('Damaged backup: '+rel)
    for rel,digest in files.items():
        dst=root/rel; dst.parent.mkdir(parents=True,exist_ok=True)
        tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(backup/rel,tmp);os.replace(tmp,dst)
        if sha(dst)!=digest:raise RuntimeError('Restore verification failed: '+rel)
    for rel in (HEADER,INC):(root/rel).unlink(missing_ok=True)
    dest=backup.with_name(BACK+'_restored');i=1
    while dest.exists():dest=backup.with_name(BACK+'_restored_'+str(i));i+=1
    backup.rename(dest)
    print('Original backed-up files restored, including eboot.bin and image.bin. Backup retained at '+str(dest))
    print('Other build cache/output files may have been regenerated by Oberon; this is not a full-folder snapshot.')

def main():
    parser=argparse.ArgumentParser(description='bawertL Zelda OoTR Cheat Menu V0.2.2')
    parser.add_argument('action',choices=['apply','verify','restore','install'])
    parser.add_argument('--root',required=True,type=pathlib.Path)
    parser.add_argument('--jobs',type=int,default=3)
    args=parser.parse_args();root=args.root.resolve()
    if not root.is_dir():raise RuntimeError('Installation folder does not exist.')
    if args.jobs<1:raise RuntimeError('Jobs must be positive.')
    if args.action=='install':
        if os.name!='nt':raise RuntimeError('Windows installer only.')
        apply(root)
        # A separate CMD process prevents the upstream batch from closing our launcher.
        rc=subprocess.run(['cmd.exe','/d','/c','build.cmd','--jobs',str(args.jobs)],cwd=root).returncode
        if rc:raise RuntimeError('Oberon build failed. See build.log. Use Restore before another install.')
        verify(root)
    else:{'apply':apply,'verify':verify,'restore':restore}[args.action](root)

if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:
        print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
