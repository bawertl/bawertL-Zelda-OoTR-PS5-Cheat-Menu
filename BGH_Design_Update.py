# SPDX-License-Identifier: GPL-3.0-only
# Local design and diving upgrade of the verified V0.2.1 sources.
import argparse, hashlib, json, os, pathlib, shutil, subprocess, sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
import BGH_Apply as base
HERE=pathlib.Path(__file__).resolve().parent
INC=base.INC; HEADER=base.HEADER; EBOOT=base.EBOOT; IMAGE=base.IMAGE
BACK='bawertL_OoTR_Diving_Backup_V0.2.2'
OLD={INC:'6721f7ff047c7f17bd7d39c49c8e22a79639bdb1b1280344e8f225e23256b0b0',HEADER:'7bf5d39a39498fa8061b3c09d5642f21f993d14ce62b7b0b0ced9500f040b779'}
GEN="work/lift/sa/gen/code_033.c"
FILES=(INC,HEADER,base.PATCH,GEN,EBOOT,IMAGE)
def apply(root):
    back=root/BACK;stage=root/(BACK+'.creating')
    if back.exists() or stage.exists():raise RuntimeError('Design backup exists. Restore first; do not delete the backup.')
    for rel,want in OLD.items():
        if base.sha(root/rel)!=want:raise RuntimeError(rel+': not the expected V0.2.1 source. Nothing changed.')
    if not all(base.contains(root/EBOOT,[b'bawertL Zelda OoTR Cheat Menu V0.2.1',b'BGH cheats: wallet refill',b'Kein Fallschaden'])):raise RuntimeError('Expected V0.2.1 executable missing.')
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing.')
    if shutil.disk_usage(root).free < sum((root/p).stat().st_size for p in FILES)+1024**3:raise RuntimeError('Insufficient disk space for backup/build.')
    edits={INC:(HERE/"bgh_menu.inc").read_bytes(),HEADER:(HERE/"bgh_cheats_ps5.h").read_bytes(),base.PATCH:base.edit_text(root/base.PATCH,base.dive.lifter_text)}
    gen=base.dive.plan(root)
    stage.mkdir();manifest={}
    for rel in FILES:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);manifest[rel]=base.sha(dst)
        if base.sha(root/rel)!=manifest[rel]:raise RuntimeError('Backup hash mismatch: '+rel)
    (stage/'manifest.json').write_text(json.dumps(manifest),encoding='utf-8');stage.rename(back)
    for rel,data in edits.items():base.put(root/rel,data)
    for p,changes in gen.items():base.insert_file(p,changes)
    print("Design and diving sources updated; V0.2.1 backed up.",flush=True)
def manifest(root):
    back=root/BACK;m=json.loads((back/'manifest.json').read_text(encoding='utf-8'))
    if set(m)!=set(FILES):raise RuntimeError('Invalid backup manifest.')
    return back,m
def verify(root):
    base.dive.verify_sources(root)
    back,m=manifest(root)
    if base.sha(root/IMAGE)!=m[IMAGE]:raise RuntimeError('image.bin changed; do not transfer.')
    if base.sha(root/EBOOT)==m[EBOOT]:raise RuntimeError('eboot.bin unchanged; do not transfer.')
    if base.sha(root/HEADER)!=base.sha(HERE/"bgh_cheats_ps5.h") or base.sha(root/INC)!=base.sha(HERE/'bgh_menu.inc'):raise RuntimeError('Unexpected source changes.')
    if not all(base.contains(root/EBOOT,base.MARKERS)):raise RuntimeError('Design or cheat markers missing; do not transfer.')
    print('BUILD-PRUEFUNG OK: V0.2.2; image.bin unchanged; source hashes verified.')
    print('Static verification only, not a PS5 runtime test.');print(root/EBOOT)
def restore(root):
    back,m=manifest(root)
    for rel in FILES:
        if base.sha(back/rel)!=m[rel]:raise RuntimeError('Backup damaged: '+rel)
    for rel in FILES:
        dst=root/rel;tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=m[rel]:raise RuntimeError('Restore hash mismatch: '+rel)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print('V0.2.1 restored locally. Backup retained. Restore PS5 executable separately.')
def main():
    parser=argparse.ArgumentParser();parser.add_argument('action',choices=['apply','install','verify','restore']);parser.add_argument('--root',required=True,type=pathlib.Path);args=parser.parse_args();root=args.root.resolve()
    if args.action=='install':
        if os.name!='nt':raise RuntimeError('Windows installer only.')
        apply(root);rc=subprocess.run(['cmd.exe','/d','/c','build.cmd','--jobs','3'],cwd=root).returncode
        if rc:raise RuntimeError('Build failed. Restore before trying again.')
        verify(root)
    else:{'apply':apply,'verify':verify,'restore':restore}[args.action](root)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
