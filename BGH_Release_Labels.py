# SPDX-License-Identifier: GPL-3.0-only
# Cosmetic finalization of the tested V0.2.2; no game-code patches reapplied.
import argparse, json, os, pathlib, shutil, subprocess, sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
import BGH_Apply as base
import BGH_Design_Update as design
HERE=pathlib.Path(__file__).resolve().parent
OLD={'bgh_menu.inc': 'bcfd7fbab8a784235d0085bf34c0fbb221c941a0889ff8c2caada7c0acd86b96', 'bgh_cheats_ps5.h': '6bc781af5064e19bb037dc972cf45a1b33014f40fde32414070c969ea068e04b'}
FILES=(base.INC,base.HEADER,base.EBOOT)
BACK='bawertL_OoTR_ReleaseLabel_Backup_V0.2.2'

def apply(root):
    back=root/BACK; stage=root/(BACK+'.creating')
    if back.exists() or stage.exists():raise RuntimeError('Release-label backup exists. Use release restore first.')
    for rel in (base.INC,base.HEADER):
        if base.sha(root/rel)!=OLD[pathlib.Path(rel).name]:raise RuntimeError('Not the exact V0.2.2 test source: '+rel)
    if not all(base.contains(root/base.EBOOT,[b'V0.2.2 Diving Test',b'Tauchzeit (Test)',b'Tauchtiefe 20 (Test)'])):raise RuntimeError('Expected test executable missing.')
    base.dive.verify_sources(root)
    _,m=design.manifest(root)
    if base.sha(root/base.IMAGE)!=m[base.IMAGE]:raise RuntimeError('image.bin differs from original; do not continue.')
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing.')
    if shutil.disk_usage(root).free < sum((root/r).stat().st_size for r in FILES)+1024**3:raise RuntimeError('Insufficient disk space.')
    stage.mkdir(); manifest={}
    for rel in FILES:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);manifest[rel]=base.sha(dst)
        if manifest[rel]!=base.sha(root/rel):raise RuntimeError('Backup hash mismatch.')
    (stage/'manifest.json').write_text(json.dumps(manifest),encoding='utf-8');stage.rename(back)
    for rel in (base.INC,base.HEADER):base.put(root/rel,(HERE/pathlib.Path(rel).name).read_bytes())
    print('Only menu labels and log version updated; original test build backed up.',flush=True)

def verify(root):
    design.verify(root)
    m=json.loads((root/BACK/'manifest.json').read_text(encoding='utf-8'))
    if base.sha(root/base.EBOOT)==m[base.EBOOT]:raise RuntimeError('Test executable unchanged.')
    if any(base.contains(root/base.EBOOT,[b'Tauchzeit (Test)',b'Tauchtiefe 20 (Test)',b'V0.2.2 Diving Test'])):raise RuntimeError('Old test labels remain.')
    print('RELEASE-LABEL VERIFICATION OK')

def restore(root):
    back=root/BACK;m=json.loads((back/'manifest.json').read_text(encoding='utf-8'))
    if set(m)!=set(FILES):raise RuntimeError('Invalid backup manifest.')
    for rel in FILES:
        if base.sha(back/rel)!=m[rel]:raise RuntimeError('Damaged backup: '+rel)
    for rel in FILES:
        dst=root/rel;tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=m[rel]:raise RuntimeError('Restore hash mismatch: '+rel)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print('Test build restored locally. Original V0.2.1 backup untouched.')

def main():
    parser=argparse.ArgumentParser();parser.add_argument('action',choices=['apply','install','verify','restore']);parser.add_argument('--root',required=True,type=pathlib.Path);args=parser.parse_args();root=args.root.resolve()
    if args.action=='install':
        if os.name!='nt':raise RuntimeError('Windows installer only.')
        apply(root);rc=subprocess.run(['cmd.exe','/d','/c','build.cmd','--jobs','3'],cwd=root).returncode
        if rc:raise RuntimeError('Build failed. Use release restore before retrying.')
        verify(root)
    else:{'apply':apply,'verify':verify,'restore':restore}[args.action](root)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
