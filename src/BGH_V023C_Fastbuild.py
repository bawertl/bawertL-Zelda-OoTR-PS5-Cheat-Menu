# SPDX-License-Identifier: GPL-3.0-only
"""Run the installed Oberon title builder, without running the game lifter.
Use its actual cache keys; refuse an unrelated game rebuild before compiling.
No cache keys, .done files, compiler flags or upstream build scripts are patched.
"""
import argparse
import ast
import os
import pathlib
import runpy
import sys

# The last verified local incremental build compiled these 121 ordinary
# host/renderer sources in 59 seconds. File count alone is not a time estimate.
KNOWN_NORMAL = frozenset("""deps/PS5_MihawkGen/framegen/src/fg_common.cpp
deps/PS5_MihawkGen/framegen/src/fg_neural.cpp
deps/PS5_MihawkGen/framegen/src/fg_splat.cpp
deps/PS5_MihawkGen/framegen/src/fg_vulkan.cpp
gpu/third_party/suyu/video_core/textures/astc.cpp
gpu/third_party/suyu/video_core/textures/decoders.cpp
gpu/vk/lsfg/lsfg_backend.cpp
gpu/vk/vk_antilag.cpp
gpu/vk/vk_bank.cpp
gpu/vk/vk_bug_report.cpp
gpu/vk/vk_builtin_spv.cpp
gpu/vk/vk_coopmat.cpp
gpu/vk/vk_dlss.cpp
gpu/vk/vk_draw.cpp
gpu/vk/vk_dump.cpp
gpu/vk/vk_formats.cpp
gpu/vk/vk_fps.cpp
gpu/vk/vk_framegen.cpp
gpu/vk/vk_fsr3.cpp
gpu/vk/vk_fsr3_inputs.cpp
gpu/vk/vk_fsr3fi.cpp
gpu/vk/vk_fsr4.cpp
gpu/vk/vk_gprof.cpp
gpu/vk/vk_hangdump.cpp
gpu/vk/vk_imgui.cpp
gpu/vk/vk_jobs.cpp
gpu/vk/vk_main.cpp
gpu/vk/vk_memory.cpp
gpu/vk/vk_menu.cpp
gpu/vk/vk_menu_i18n.cpp
gpu/vk/vk_predict.cpp
gpu/vk/vk_progcache.cpp
gpu/vk/vk_programs.cpp
gpu/vk/vk_reactive.cpp
gpu/vk/vk_reflex.cpp
gpu/vk/vk_replay.cpp
gpu/vk/vk_shader.cpp
gpu/vk/vk_temporal.cpp
gpu/vk/vk_texture.cpp
gpu/vk/vk_vma.cpp
gpu/vk/vk_xess.cpp
gpu/vk/vk_xfer.cpp
host/audio_output_devices.c
host/control.c
host/dav1d_av1.c
host/discord_rpc.c
host/game_layout.c
host/hos_chain.c
host/hos_crash_record.c
host/hos_hostcall.c
host/hos_main.c
host/hos_mem.c
host/hos_report_run.c
host/hos_setjmp.c
host/hos_svc.c
host/hos_thread.c
host/hos_wide_ui.c
host/hos_zstd.c
host/mark_bitmap.c
host/mkw_glue.c
host/mods.c
host/mouse_native.c
host/nn_applet.c
host/nn_audio.c
host/nn_audio_in.c
host/nn_codec.c
host/nn_diag.c
host/nn_fs.c
host/nn_gs.c
host/nn_hid.c
host/nn_libc.c
host/nn_os_sync.c
host/nn_syncpt.c
host/nn_vi.c
host/nn_video.c
host/nvdrv.c
host/nvn_layout.c
host/nvn_native.c
host/oot_autoload.c
host/oot_barrier.c
host/oot_damage.c
host/oot_fov.c
host/oot_heap_retry.c
host/oot_high_fps.c
host/oot_light_stamp.c
host/oot_menu.c
host/oot_ocb_hold.c
host/oot_shadow.c
host/oot_sprint.c
host/oot_state_tap.c
host/oot_tex_compact.c
host/oot_text_size.c
host/oot_voice.c
host/options_path.c
host/pad_sdl.c
host/posix/display_sdl.c
host/posix/linux_stubs.c
host/posix/win32_posix.c
host/prompts.c
host/ps5/heap_prof.c
host/ps5/hos_sdl_ps5.c
host/ps5/nup_romfs.c
host/ps5/platform.c
host/ps5/rc4_stubs.c
host/ps5/tls_check.c
host/ps5/win32_ps5.c
host/rx_backend.c
host/texts.c
host/windows_stop.c
third_party/lsfg/lossless_dll.cpp
third_party/lsfg/lsfg_alpha.cpp
third_party/lsfg/lsfg_beta.cpp
third_party/lsfg/lsfg_chain.cpp
third_party/lsfg/lsfg_common.cpp
third_party/lsfg/lsfg_delta.cpp
third_party/lsfg/lsfg_gamma.cpp
third_party/lsfg/lsfg_generate.cpp
third_party/lsfg/lsfg_mipmaps.cpp
third_party/lsfg/lsfg_shaders.cpp
third_party/lsfg/lsfg_translate.cpp
third_party/lsfg/lsfg_vk.cpp""".splitlines())
# The actual cache diagnostic after the interrupted regeneration identified
# exactly these three additional hot chunks as stale.
RECOVERY_HOT = frozenset("work/lift/sa/gen/code_hot_%d.c" % i for i in range(3))

def samepath(a,b):
    return os.path.normcase(os.path.realpath(a)) == os.path.normcase(os.path.realpath(b))

def check_contract(path):
    tree=ast.parse(path.read_text(encoding='utf-8-sig'))
    defs={n.name:n for n in tree.body if isinstance(n,ast.FunctionDef)}
    for name in ('main','jobs_for','key_of','compile_one'):
        if name not in defs:raise RuntimeError('Unsupported local title builder: '+name)
    main=defs['main']
    calls=[n for n in ast.walk(main) if isinstance(n,ast.Call) and isinstance(n.func,ast.Name) and n.func.id=='jobs_for']
    if len(calls)!=1 or len(calls[0].args)!=2:raise RuntimeError('Unsupported local job planner; no compiler started')
    if [a.arg for a in defs['key_of'].args.args]!=['src','flags','digest']:
        raise RuntimeError('Unsupported local cache key interface')

def configure(root):
    # Match the checked upstream v3.0.0 build.cmd and win_build.py title environment.
    tools=root/'deps/windows'; llvm=tools/'llvm/bin'; deps=root/'deps'
    version_tree=ast.parse((root/'ps5/win_build.py').read_text(encoding='utf-8-sig'))
    versions=[n.value.value for n in version_tree.body if isinstance(n,ast.Assign) and
              any(isinstance(t,ast.Name) and t.id=='VERSION' for t in n.targets) and
              isinstance(n.value,ast.Constant) and isinstance(n.value.value,str)]
    if versions!=['3.0.0']:raise RuntimeError('Unsupported local Oberon version: '+str(versions))
    os.chdir(root)
    os.environ.setdefault('RX_FP_NATIVE','1')
    os.environ.setdefault('PS5_PGO',str(root/'ps5/profiles/vk.profdata'))
    os.environ['PS5_VK_PGO']=os.environ.get('PS5_VK_PGO') or str(root/'ps5/profiles/vk.profdata')
    os.environ['PS5_VK_LTO']='thin'
    exe='.exe' if os.name=='nt' else ''
    os.environ.update(PATH=str(llvm)+os.pathsep+str(pathlib.Path(sys.executable).parent)+os.pathsep+os.environ.get('PATH',''),
        PS5_CLANG=str(llvm/('clang'+exe)),LLVM_CONFIG=str(llvm/('llvm-config'+exe)),
        PS5_PAYLOAD_SDK=str(deps/'ps5-payload-sdk'),PS5_VULKAN=str(deps/'PS5_Vulkan'),
        PS5_MIHAWKGEN=str(deps/'PS5_MihawkGen'),PS5_DEPS=str(deps),LONGSHOT_VERSION='oberon-'+versions[0],
        PS5_NATIVE_TOOL=str(tools/'bin'/('ps5-native-tool'+exe)),PYTHONUTF8='1')
    for k in ('PYTHONPATH','PYTHONHOME'):os.environ.pop(k,None)
    work=root/'work/lift'
    if os.environ.get('OOT_WORK') and not samepath(os.environ['OOT_WORK'],work):
        raise RuntimeError('External OOT_WORK not supported; no compiler started')
    os.environ['OOT_WORK']=str(work)

def inspect_jobs(jobs,key_of,target):
    stale=[];bad_game=[]
    for src,obj,flags,digest in jobs:
        stamp=pathlib.Path(str(obj)+'.key')
        if pathlib.Path(obj).is_file() and stamp.is_file() and stamp.read_text()==key_of(src,flags,digest):continue
        stale.append(src)
        if pathlib.Path(obj).name.startswith('game_') and not samepath(src,target):bad_game.append(src)
    return stale,bad_game

def relative_source(src, root):
    return os.path.relpath(src, root).replace(os.sep, '/')

def guarded_planner(original,key_of,root,target,extra=()):
    def checked(*args,**kwargs):
        jobs=original(*args,**kwargs)
        if sum(samepath(j[0],target) for j in jobs)!=1:
            raise RuntimeError('Combat source not uniquely present in build plan')
        stale,bad=inspect_jobs(jobs,key_of,target)
        recovery=[s for s in bad if relative_source(s,root) in RECOVERY_HOT]
        for path in extra:
            if sum(samepath(j[0],path) for j in jobs)!=1:raise RuntimeError('First-install hook source not uniquely present in build plan')
        unexpected=[s for s in stale if not samepath(s,target) and not any(samepath(s,p) for p in extra)
                    and relative_source(s,root) not in KNOWN_NORMAL
                    and relative_source(s,root) not in RECOVERY_HOT]
        ordinary=[s for s in stale if relative_source(s,root) in KNOWN_NORMAL]
        combat=sum(samepath(s,target) for s in stale)
        print('BGH CACHE PLAN: %d / %d files need compilation; %d ordinary, %d combat, %d known recovery hot chunks.' %
              (len(stale),len(jobs),len(ordinary),combat,len(recovery)),flush=True)
        for s in recovery:print('  RECOVERY: '+relative_source(s,root),flush=True)
        if unexpected:
            for s in unexpected:print('  UNEXPECTED: '+relative_source(s,root),flush=True)
            raise RuntimeError('Unexpected stale sources outside the verified recovery plan; no compiler started.')
        if extra:
            print('BGH FIRST INSTALL: %d additional patched game source(s) need compilation.' % sum(any(samepath(s,p) for p in extra) for s in stale),flush=True)
        print('BGH FAST BUILD OK: original cache keys preserved; starting incremental title build.',flush=True)
        return jobs
    return checked

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',required=True,type=pathlib.Path);p.add_argument('--generated',required=True);p.add_argument('--extra-generated',action='append',default=[]);a=p.parse_args()
    root=a.root.resolve();target=(root/a.generated).resolve()
    if os.name!='nt':raise RuntimeError('Windows title builder only')
    if not target.is_file() or not samepath(target.parent,root/'work/lift/sa/gen'):
        raise RuntimeError('Invalid generated combat source')
    import re
    if len(a.extra_generated)>2 or len(set(a.extra_generated))!=len(a.extra_generated):raise RuntimeError('Invalid additional generated sources')
    extra=[]
    for rel in a.extra_generated:
        if not re.fullmatch(r'work/lift/sa/gen/code_(?:[0-9]+|hot(?:_[0-9]+)?)\.c',rel):raise RuntimeError('Invalid first-install generated path')
        pth=(root/rel).resolve()
        if not pth.is_file() or not samepath(pth.parent,target.parent) or samepath(pth,target):raise RuntimeError('Invalid first-install generated source')
        extra.append(pth)
    path=root/'ps5/build.py';check_contract(path);configure(root)
    # Load the local builder with its own __file__ and import paths. No edits to build.py.
    ns=runpy.run_path(str(path),run_name='bgh_local_title_builder')
    scope=ns['main'].__globals__
    scope['jobs_for']=guarded_planner(scope['jobs_for'],scope['key_of'],root,target,extra)
    sys.argv=[str(path),'--jobs','3']
    return scope['main']() or 0

if __name__=='__main__':
    try:sys.exit(main())
    except (Exception,KeyboardInterrupt) as e:print('STOP: '+str(e),file=sys.stderr,flush=True);sys.exit(1)
