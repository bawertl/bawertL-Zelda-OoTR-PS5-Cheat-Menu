# SPDX-License-Identifier: GPL-3.0-only
# Incremental development update for the already installed V0.2.3 test 1.
import argparse, hashlib, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_V023 as old
import BGH_Apply as base
BACK='bawertL_OoTR_Backup_V0.2.3_Test2'
FILES=(base.HEADER,base.INC,old.NEW,base.EBOOT,base.IMAGE)
EDIT=FILES[:3]
MARKERS=(b'V0.2.3 Test 2',b'Maximale Herzen',b'BGH V0.2.3 T2: hearts',b'BGH V0.2.3 T2: refill',b'Teleportation',b'Unendlich Bomben',b'Unendlich Pfeile')

def one(s,a,b):return old.one(s,a,b)
def digest(b):return hashlib.sha256(b).hexdigest()

def plan(root, baseline=None):
    def source_text(rel):
        raw=(root/rel).read_bytes() if baseline is None else baseline[rel]
        return raw.decode('utf-8').replace('\r\n','\n')
    h=source_text(base.HEADER)
    h=one(h,'static uint64_t bgh_live_actor;','''static uint64_t bgh_live_actor;
static int bgh23_hearts, bgh23_jump_edit;
static uint64_t bgh23_health_actor;
static int bgh23_health_max;
static int64_t bgh23_health_ns;''')
    h=one(h,'case 9:return BGH_GET(bgh23_wallet)!=0; default:return 0;','case 9:return BGH_GET(bgh23_wallet)!=0; case 11:return BGH_GET(bgh23_hearts)!=0; default:return 0;')
    h=one(h,'int bgh23_page(void)', 'int bgh23_editing(void){return BGH_GET(bgh23_jump_edit);}\nint bgh23_page(void)')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.3','bawertL Zelda OoTR Cheat Menu V0.2.3 Test 2')
    # Closing the menu or opening the native menu clears only UI edit state.
    h=one(h,'if (normal) { BGH_SET(bgh23_tp_page,0);','if (normal) { BGH_SET(bgh23_jump_edit,0); BGH_SET(bgh23_tp_page,0);')
    h=one(h,'if (BGH_GET(bgh_menu_open)) { BGH_SET(bgh23_tp_page,0);','if (BGH_GET(bgh_menu_open)) { BGH_SET(bgh23_jump_edit,0); BGH_SET(bgh23_tp_page,0);')
    a=h.index('    if (edge&128) { BGH_SET(bgh_menu_open,0);')
    b=h.index('\n}\n/* Called on the connected controller',a)
    h=h[:a]+'''    if(BGH_GET(bgh23_jump_edit)) {
        if(edge&(64|128|4|8)){BGH_SET(bgh23_jump_edit,0);return;}
        if(edge&(16|32)) {
            int v=bgh_menu_value(1)+(edge&32?1:-1);
            if(v<0)v=0;if(v>5)v=5;
            if(v)BGH_SET(bgh_jump_mult,v);
            BGH_SET(bgh_jump_on,v!=0);
        }
        return;
    }
    if (edge&128) { BGH_SET(bgh_menu_open,0); BGH_SET(bgh_menu_release,1); return; }
    /* Logical indices remain stable; right column is a display/navigation mapping. */
    static const int right[]={11,9,7,8,10};
    int i=BGH_GET(bgh_menu_selected), col=i>=7, row=i;
    if(col){row=0;while(row<4 && right[row]!=i)++row;}
    if(edge&4)row=(row+(col?4:6))%(col?5:7);
    if(edge&8)row=(row+1)%(col?5:7);
    if((edge&16)&&col)col=0;
    if((edge&32)&&!col){col=1;if(row>4)row=4;}
    i=col?right[row]:row;
    BGH_SET(bgh_menu_selected,i);
    if(!(edge&64))return;
    if(i==1){BGH_SET(bgh23_jump_edit,1);return;}
    if(i==10){BGH_SET(bgh23_tp_page,1);return;}
    if(i==9){BGH_SET(bgh23_wallet,1);return;}
    if(i==11){BGH_SET(bgh23_hearts,1);return;}
    int *flags[]={&bgh_rupee_on,0,&bgh_god_on,&bgh_magic_on,&bgh_fall_on,&bgh_dive_on,&bgh_depth_on,&bgh23_bombs,&bgh23_arrows};
    if(i>=0&&i<9&&flags[i])BGH_SET(*flags[i],!BGH_GET(*flags[i]));'''+h[b:]
    h=one(h,'    if(!BGH_GET(bgh_god_on))return;\n    uint64_t h=c->x[0], a=BGH_GET(bgh_live_actor);','    uint64_t h=c->x[0], a=BGH_GET(bgh_live_actor);')
    h=one(h,'    if(lp && mp && cur && max<=0x50 && cur<max && hos_mem_region(lp+8,4)) recomp_store32(c,lp+8,max);','''    if(lp && mp && cur && max>=12 && max<=80 && max%4==0 && cur<=max && hos_mem_region(lp+8,4) && hos_mem_region(mp+8,4)) {
        BGH_SET(bgh23_health_actor,a);BGH_SET(bgh23_health_max,(int)max);
        __atomic_store_n(&bgh23_health_ns,hos_now_ns(),__ATOMIC_RELEASE);
    }
    if(BGH_GET(bgh_god_on) && lp && mp && cur && max<=0x50 && cur<max && hos_mem_region(lp+8,4)) recomp_store32(c,lp+8,max);''')
    h=one(h,'||BGH_GET(bgh23_wallet)||BGH_GET(bgh23_tp_request);','||BGH_GET(bgh23_wallet)||BGH_GET(bgh23_hearts)||BGH_GET(bgh23_tp_request);')
    r=source_text(old.NEW)
    original=(HERE/'bgh_v023_actions.h').read_text(encoding='utf-8')
    new=(HERE/'bgh_v023b_actions.h').read_text(encoding='utf-8')
    r=one(r,original,new)
    return {base.HEADER:h.encode(),base.INC:(HERE/'bgh_v023b_menu.inc').read_bytes(),old.NEW:r.encode()}

def manifest(root):
    back=root/BACK;m=json.loads((back/'manifest.json').read_text(encoding='utf-8'))
    if set(m['files'])!=set(FILES) or set(m['patched'])!=set(EDIT):raise RuntimeError('Invalid Test 2 manifest')
    return back,m

def apply(root):
    back=root/BACK;stage=root/(BACK+'.creating')
    if back.exists() or stage.exists():raise RuntimeError('Test 2 backup exists; use Restore before repeating.')
    # Existing verified install and exact prior package source hashes required.
    old.verify(root)
    prev,pm=old.manifest(root)
    if (root/base.INC).read_bytes()!=(HERE/'bgh_v023_menu.inc').read_bytes():raise RuntimeError('Test 1 menu differs from expected source')
    if (root/old.NEW).read_bytes()!=old.runtime(root):raise RuntimeError('Test 1 runtime differs from expected source')
    edits=plan(root)
    if shutil.disk_usage(root).free<sum((root/r).stat().st_size for r in FILES)+1024**3:raise RuntimeError('Insufficient disk space')
    stage.mkdir();m={}
    for rel in FILES:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);m[rel]=base.sha(dst)
        if m[rel]!=base.sha(root/rel):raise RuntimeError('Backup hash mismatch: '+rel)
    (stage/'manifest.json').write_text(json.dumps({'files':m,'patched':{r:digest(v) for r,v in edits.items()}},indent=2),encoding='utf-8');stage.rename(back)
    for rel,data in edits.items():base.put(root/rel,data)
    print('Test 1 backed up. Test 2 sources installed.',flush=True)

def verify(root):
    back,m=manifest(root)
    for rel,h in m['patched'].items():
        if base.sha(root/rel)!=h:raise RuntimeError('Source hash mismatch: '+rel)
    base.dive.verify_sources(root)
    if base.sha(root/base.IMAGE)!=m['files'][base.IMAGE]:raise RuntimeError('image.bin changed; DO NOT transfer')
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('eboot.bin unchanged')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('Test 2 executable markers missing')
    print('BUILD-PRUEFUNG OK: V0.2.3 Test 2. Static verification only.');print(root/base.EBOOT)

def restore(root):
    back,m=manifest(root)
    for rel,h in m['files'].items():
        if base.sha(back/rel)!=h:raise RuntimeError('Backup corrupted: '+rel)
    for rel,h in m['files'].items():
        dst=root/rel;tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=h:raise RuntimeError('Restore hash mismatch: '+rel)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print('Test 1 restored. Restore separately saved PS5 executable manually.')

def main():
    p=argparse.ArgumentParser();p.add_argument('action',choices=['apply','install','verify','restore']);p.add_argument('--root',required=True,type=pathlib.Path);a=p.parse_args();root=a.root.resolve()
    if a.action=='install':
        if os.name!='nt':raise RuntimeError('Windows installer only')
        apply(root)
        if subprocess.run(['cmd.exe','/d','/c','build.cmd','--jobs','3'],cwd=root).returncode:raise RuntimeError('Build failed; restore before retrying')
        verify(root)
    else:{'apply':apply,'verify':verify,'restore':restore}[a.action](root)
if __name__=='__main__':
    try:main()
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr);sys.exit(1)
