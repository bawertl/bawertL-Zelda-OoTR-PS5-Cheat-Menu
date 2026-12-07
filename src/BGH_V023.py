# SPDX-License-Identifier: GPL-3.0-only
# V0.2.3 development update: only exact V0.2.2 inputs are supported.
import argparse, hashlib, json, os, pathlib, shutil, subprocess, sys
HERE=pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BGH_Apply as base
BACK='bawertL_OoTR_Backup_V0.2.3'
FILES=(base.HEADER,base.INC,base.EBOOT,base.IMAGE)
NEW='host/bgh_v023_runtime.h'
MARKERS=(b'V0.2.3',b'Unendlich Bomben',b'Unendlich Pfeile',b'Maximale Geldb',b'Teleportation',b'BGH V0.2.3: travel',b'BGH V0.2.3: pouch')

def one(s,a,b):
    if s.count(a)!=1: raise RuntimeError('Missing/ambiguous source anchor: '+a[:90])
    return s.replace(a,b,1)

def extract(s,a,b):
    if s.count(a)!=1 or s.count(b)!=1:raise RuntimeError('Unsupported upstream helper anchors')
    start=s.index(a);end=s.index(b,start)
    return s[start:end]

def runtime(root, raw=None):
    # Only use the upstream methods that exist in the exact supported host file.
    if raw is None:raw=(root/base.MAIN).read_bytes()
    if raw.count(base.MAIN_REPL)!=1:raise RuntimeError('Existing BGH host hook missing')
    original=raw.replace(base.MAIN_REPL,base.MAIN_ANCHOR,1)
    if hashlib.sha256(original).hexdigest()!=base.CLEAN[base.MAIN]:raise RuntimeError('Host differs from supported Oberon; nothing changed')
    s=original.decode('utf-8').replace('\r\n','\n')
    pouch=extract(s,'static int oot_pouch_change(', 'static void oot_edit_pouch(')
    pouch=one(pouch,'    memset(A64_PTR(event), 0, 0xe0);','    if (c->x[31]<0xe0 || !hos_mem_region(event,0xe0)) return -1;\n    memset(A64_PTR(event), 0, 0xe0);')
    pouch=one(pouch,'    memcpy(A64_PTR(frame + 0x10), name, strlen(name) + 1);','    if (c->x[31]<0x80 || !hos_mem_region(frame,0x80)) return -1;\n    memcpy(A64_PTR(frame + 0x10), name, strlen(name) + 1);')
    travel=extract(s,'typedef struct {\n    const char *child_banc, *child_start, *child_boot;', '/* Writes a GameData bool directly:')
    # The string getter is not used by teleport; omit it.
    travel=travel.replace(extract(travel,'static int oot_gamedata_string(', '/* One argument of an EventRequestArg:'),'')
    travel=travel.replace(extract(travel,'\n/* (the Main sequence\'s "Event" test: an event is playing) */\n', 'static struct {'),'')
    travel=one(travel,'    const uint64_t holder = recomp_load64(c, slot);\n    return holder ? recomp_load64(c, holder) : 0;', '    const uint64_t holder = bgh_rd64(slot);\n    return bgh_rd64(holder);')
    travel=one(travel,'    recomp_store64_sp(c, out, 0);','    if (c->x[31]<0x40 || !hos_mem_region(out,0x40)) return 0;\n    recomp_store64_sp(c, out, 0);')
    travel=one(travel,'    const uint32_t capacity = recomp_load32(c, arg), count = recomp_load32(c, arg + 16);','    if (!hos_mem_region(arg,24)) return 0;\n    const uint32_t capacity = recomp_load32(c, arg), count = recomp_load32(c, arg + 16);')
    travel=one(travel,'    if (count >= capacity) return 0;','    if (count >= capacity || count>=32) return 0;')
    travel=one(travel,'    const uint64_t name_buf = recomp_load64(c, entry + 8);','    if (!hos_mem_region(entry,200)) return 0;\n    const uint64_t name_buf = recomp_load64(c, entry + 8);')
    travel=one(travel,'    if (!name_buf || length + 1 > name_cap) return 0;','    if (!name_buf || length + 1 > name_cap || !hos_mem_region(name_buf,length+1)) return 0;')
    travel=one(travel,'    if (!events || !make_arg || !request || !set_link || !release_link) {','    if (!events || !hos_mem_region(events+104,8) || !make_arg || !request || !set_link || !release_link) {')
    travel=one(travel,'    if (oot_gamedata_bool(c, 0xef2b60c2u, &loading) && loading)', '    if (!oot_gamedata_bool(c, 0xef2b60c2u, &loading) || loading)')
    travel=one(travel,'    if (!oot_gamedata_bool(c, 0xcea220d3u, &child)) hos_log("cheats: Sequence_IsChildhood not found, using child maps");','    if (!oot_gamedata_bool(c, 0xcea220d3u, &child)) return 0;')
    travel=one(travel,'    if (!banc) {','    if (!banc || !start || !boot || strlen(banc)>=128 || strlen(start)>=128 || strlen(boot)>=128) {')
    travel=one(travel,'    static uint64_t strings;\n    if (!strings) strings = hos_sys_alloc(512, 16);','    static uint64_t saved_strings[31][2];\n    uint64_t strings=saved_strings[index][child?0:1];\n    if (!strings) strings=saved_strings[index][child?0:1]=hos_sys_alloc(512,16);')
    travel=one(travel,'    memset(A64_PTR(strings), 0, 512);','    if (!hos_mem_region(strings,512)) return 0;\n    memset(A64_PTR(strings), 0, 512);')
    travel=one(travel,'    c->x[31] = arg;\n    c->x[0] = arg;','    if (c->x[31]<OOT_EVENT_ARG_SIZE+0x100 || !hos_mem_region(arg,OOT_EVENT_ARG_SIZE+0x100)) return 0;\n    c->x[31] = arg;\n    c->x[0] = arg;')
    travel=one(travel,'        if (!buf || strlen(event) + 1 > cap) ok = 0;','        if (!buf || strlen(event) + 1 > cap || !hos_mem_region(buf,strlen(event)+1)) ok = 0;')
    travel=one(travel,'    return ok;   /* (sent; the request\'s own result is only logged) */','    return ok && result != 0;')
    # Prevent overriding event name/starter via environment for this test.
    a=travel.index('    const char *event_env'); b=travel.index('    const Ctx saved',a)
    travel=travel[:a]+'    const char *event = "Dm_SY_BancChangeGo";\n    const int with_starter = 1;\n\n'+travel[b:]
    pouch=pouch.replace('recomp_load64(c, 0x84','bgh_rd64(0x84').replace('recomp_load64(c, pouch_singleton)','bgh_rd64(pouch_singleton)').replace('recomp_load64(c, state_singleton)','bgh_rd64(state_singleton)')
    pouch=one(pouch,'    if (!manager || !count || strlen(name) >= 0x60) return -1;','    if (!manager || !hos_mem_region(manager,8) || !count || strlen(name) >= 0x60) return -1;')
    travel=one(travel,'    if (!mgr || !get) return 0;','    if (!mgr || !hos_mem_region(mgr,8) || !get) return 0;')
    # Rename copied helper symbols to avoid conflicts with desktop-only code.
    import re
    text=pouch+'\n'+travel
    text=re.sub(r'\boot_(?=(?:pouch_|destinations|singleton|gamedata_bool|event_arg|teleport))','bgh23_',text)
    text=re.sub(r'\bteleport(?=\.)','bgh23_travel_state',text).replace('} teleport;','} bgh23_travel_state;')
    text=text.replace('OotDestination','Bgh23Destination').replace('OOT_','BGH23_OOT_')
    return ('/* SPDX-License-Identifier: GPL-3.0-only\n * Selected native game-event helpers adapted from the local Longshot Oberon host/hos_main.c.\n * Upstream provenance and license apply. No generated game code is included. */\n'+text+'\n'+(HERE/'bgh_v023_actions.h').read_text(encoding='utf-8')).encode('utf-8')

def source_plan(root, baseline=None, clean_edits=None, pending_dive=False):
    # Optional shipped baseline for deterministic reconstruction, never installed here.
    def source_bytes(rel):
        return (root/rel).read_bytes() if baseline is None else baseline[rel]
    supported={base.HEADER:{'33f66873b0ee18512aa15dea3e9062bc4347a703bc00c5f7331af80c3ecfbc20'},base.INC:{'6287b5e75ec66c4c9a4bdb0be3a150755e5cbfc36a3a826403b4ab68510caf3b','0d638517deda734a102b73f2cbb82ad13356cbc700d0f1f23f0ba749659becc7'}}
    for rel,hashes in supported.items():
        if hashlib.sha256(source_bytes(rel)).hexdigest() not in hashes:raise RuntimeError('Expected exact final V0.2.2 source: '+rel)
    if clean_edits is None:
        if pending_dive:
            base.dive.plan(root)  # validate all pending original dive anchors
        else:
            base.dive.verify_sources(root)
    else:
        # Only the standalone planner uses this path, after exact clean-source
        # validation and planning all generated hooks. Final verification
        # still checks the installed diving hooks.
        if base.sha(root/base.MAIN)!=base.CLEAN[base.MAIN] or clean_edits[base.MAIN] != base.patch_base_bytes((root/base.MAIN).read_bytes(),base.MAIN_ANCHOR,base.MAIN_REPL,base.MAIN):
            raise RuntimeError("Invalid clean host plan")
    h=source_bytes(base.HEADER).decode('utf-8').replace('\r\n','\n')
    h=one(h,'static int bgh_dive_on, bgh_depth_on;','static int bgh_dive_on, bgh_depth_on;\nstatic int bgh23_bombs,bgh23_arrows,bgh23_wallet,bgh23_tp_page,bgh23_tp_choice,bgh23_tp_request,bgh23_status;')
    h=one(h,'    default:return 0;','    case 7:return BGH_GET(bgh23_bombs); case 8:return BGH_GET(bgh23_arrows);\n    case 9:return BGH_GET(bgh23_wallet)!=0; default:return 0;')
    h=one(h,'void bgh_menu_tick(unsigned keys, int normal);','''int bgh23_page(void){return BGH_GET(bgh23_tp_page);}
int bgh23_destination(void){return BGH_GET(bgh23_tp_choice);}
int bgh23_result(void){return BGH_GET(bgh23_status);}
void bgh_menu_tick(unsigned keys, int normal);''')
    h=one(h,'if (normal) { if (BGH_GET(bgh_menu_open))','if (normal) { BGH_SET(bgh23_tp_page,0); if (BGH_GET(bgh_menu_open))')
    h=one(h,'if (BGH_GET(bgh_menu_open)) { BGH_SET(bgh_menu_open,0);','if (BGH_GET(bgh_menu_open)) { BGH_SET(bgh23_tp_page,0); BGH_SET(bgh_menu_open,0);')
    h=one(h,'bawertL Zelda OoTR Cheat Menu V0.2.2','bawertL Zelda OoTR Cheat Menu V0.2.3')
    h=one(h,'    if (edge&128) { BGH_SET(bgh_menu_open,0);','''    if (BGH_GET(bgh23_tp_page)) {
        if(edge&128){BGH_SET(bgh23_tp_page,0);return;}
        int dest=BGH_GET(bgh23_tp_choice);
        if(edge&4)dest=(dest+30)%31;
        if(edge&8)dest=(dest+1)%31;
        if(edge&16)dest=(dest+24)%31;
        if(edge&32)dest=(dest+7)%31;
        BGH_SET(bgh23_tp_choice,dest);
        if(edge&64){BGH_SET(bgh23_tp_request,dest+1);BGH_SET(bgh23_status,1);BGH_SET(bgh23_tp_page,0);BGH_SET(bgh_menu_open,0);BGH_SET(bgh_menu_release,1);}
        return;
    }
    if (edge&128) { BGH_SET(bgh_menu_open,0);''')
    h=one(h,'i=(i+6)%7;','i=(i+10)%11;');h=one(h,'i=(i+1)%7;','i=(i+1)%11;')
    h=one(h,'    if (i==1) {','''    if(i==10){if(edge&64)BGH_SET(bgh23_tp_page,1);return;}
    if(i==9){if(edge&64)BGH_SET(bgh23_wallet,1);return;}
    if (i==1) {''')
    h=one(h,'&bgh_dive_on,&bgh_depth_on};','&bgh_dive_on,&bgh_depth_on,&bgh23_bombs,&bgh23_arrows};')
    h=one(h,'/* The original player-update hook already exists','''#include "bgh_v023_runtime.h"
/* The original player-update hook already exists''')
    h=one(h,'    if (!gd || bgh_events() || hos_oot_menu_open() || ((move||rupees||magic) && bgh_loading(c,gd))) {','''    const int new_work=BGH_GET(bgh23_bombs)||BGH_GET(bgh23_arrows)||BGH_GET(bgh23_wallet)||BGH_GET(bgh23_tp_request);
    if (!gd || bgh_events() || hos_oot_menu_open() || ((move||rupees||magic||new_work) && bgh_loading(c,gd))) {
        bgh23_invalidate();''')
    h=one(h,'        if(!bgh_menu_visible()) {','''        if(!bgh_menu_visible()) {
            if(bgh23_step(c,actor,now)) {bgh_prev_actor=0; __atomic_store_n(&bgh_update_lock,0,__ATOMIC_RELEASE);return;}''')
    return {base.HEADER:h.encode('utf-8'),base.INC:(HERE/'bgh_v023_menu.inc').read_bytes(),NEW:runtime(root, None if clean_edits is None else clean_edits[base.MAIN])}

def apply(root):
    back=root/BACK;stage=root/(BACK+'.creating')
    if back.exists() or stage.exists() or (root/NEW).exists():raise RuntimeError('Existing/incomplete V0.2.3 update; restore first.')
    if not (root/'build.cmd').is_file():raise RuntimeError('build.cmd missing')
    if not all(base.contains(root/base.EBOOT,base.MARKERS)):raise RuntimeError('Expected final V0.2.2 executable missing')
    edits=source_plan(root)
    if shutil.disk_usage(root).free<sum((root/r).stat().st_size for r in FILES)+1024**3:raise RuntimeError('Insufficient backup/build space')
    stage.mkdir();m={}
    for rel in FILES:
        dst=stage/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst);m[rel]=base.sha(dst)
        if m[rel]!=base.sha(root/rel):raise RuntimeError('Backup hash mismatch: '+rel)
    (stage/'manifest.json').write_text(json.dumps({'files':m,'patched':{r:hashlib.sha256(v).hexdigest() for r,v in edits.items()}},indent=2),encoding='utf-8');stage.rename(back)
    for r,v in edits.items():base.put(root/r,v)
    print('V0.2.2 saved; V0.2.3 test sources installed.',flush=True)

def manifest(root):
    back=root/BACK;m=json.loads((back/'manifest.json').read_text(encoding='utf-8'))
    if set(m['files'])!=set(FILES) or set(m['patched'])!={base.HEADER,base.INC,NEW}:raise RuntimeError('Invalid manifest')
    return back,m

def verify(root):
    back,m=manifest(root)
    for r,digest in m['patched'].items():
        if base.sha(root/r)!=digest:raise RuntimeError('Patched source mismatch: '+r)
    base.dive.verify_sources(root)
    if base.sha(root/base.IMAGE)!=m['files'][base.IMAGE]:raise RuntimeError('image.bin changed; DO NOT transfer')
    if base.sha(root/base.EBOOT)==m['files'][base.EBOOT]:raise RuntimeError('eboot.bin unchanged')
    if not all(base.contains(root/base.EBOOT,MARKERS)):raise RuntimeError('V0.2.3 executable markers absent')
    print('BUILD-PRUEFUNG OK: V0.2.3 test, source hashes and image verified. Not a PS5 runtime test.')
    print(root/base.EBOOT)

def restore(root):
    back,m=manifest(root)
    for rel,digest in m['files'].items():
        if base.sha(back/rel)!=digest:raise RuntimeError('Backup corrupted: '+rel)
    for rel,digest in m['files'].items():
        dst=root/rel;tmp=dst.with_name(dst.name+'.bgh.restore.tmp');shutil.copy2(back/rel,tmp);os.replace(tmp,dst)
        if base.sha(dst)!=digest:raise RuntimeError('Restore hash mismatch: '+rel)
    (root/NEW).unlink(missing_ok=True)
    dest=back.with_name(BACK+'_restored');i=1
    while dest.exists():dest=back.with_name(BACK+'_restored_'+str(i));i+=1
    back.rename(dest);print('V0.2.2 restored. Restore separately saved PS5 executable manually.')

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
