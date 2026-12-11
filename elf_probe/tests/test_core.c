/* SPDX-License-Identifier: GPL-3.0-only */
#include "../probe_core.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(target_title("PPSA93339")); assert(!target_title("PPSA99079"));
    assert(!target_title("PPSA93338")); assert(!target_title((char[11]){'P','P','S','A','9','3','3','3','9','X',0}));
    assert(record_ok(200,100,100));assert(!record_ok(99,100,100));assert(!record_ok(200,0,100));assert(!record_ok(200,99,100));
    unsigned char e[64]={0x7f,'E','L','F',2,1};e[18]=62;
    assert(strcmp(image_kind(e,64),"ELF64 little-endian x86-64")==0);e[18]=183;
    assert(strcmp(image_kind(e,64),"ELF (other or unknown architecture)")==0);
    unsigned char s[]={0x4f,0x15,0x3d,0x1d};assert(strcmp(image_kind(s,4),"SELF-like magic (not decrypted)")==0);
    assert(strcmp(image_kind(s,3),"Unknown/truncated header")==0);
    assert(contains_ci("LongSHOT-Oberon","longshot"));
    assert(!contains_ci("long","longshot"));
    assert(contains_ci("OoTR","ootr"));
    assert(!contains_ci("","zelda"));
    assert(match_flags("PPSA93339","Longshot Oberon",BGH_PATH)==31u);
    assert(match_flags((const char[10]){0},"eboot.bin",BGH_PATH)==(MATCH_PATH|MATCH_FOLDER|MATCH_EBOOT));
    assert(match_flags("PPSA99079","eboot.bin","/data/homebrew/PPSA99079/eboot.bin")==MATCH_EBOOT);
    assert(match_flags((const char[10]){0},"Hookshot","")==MATCH_NAME);
    assert(match_flags((const char[10]){0},"Zelda Ocarina","")==MATCH_NAME);
    assert(match_flags((const char[10]){0},"OoTR","")==MATCH_NAME);
    assert(match_flags((const char[10]){0},"oberon","")==MATCH_NAME);
    assert(match_flags((const char[10]){0},"PPSA93339","")==MATCH_FOLDER);
    assert(match_flags((const char[10]){0},"eboot.bin","/mnt/sandbox/PPSA93339/eboot.bin")== (MATCH_FOLDER|MATCH_EBOOT));
    assert(!strong_match(MATCH_FOLDER|MATCH_EBOOT));
    assert(!strong_match(MATCH_NAME));
    assert(strong_match(MATCH_TITLE));
    assert(strong_match(MATCH_PATH));
    assert(!match_flags((const char[10]){0},"unrelated","/data/eboot.bin.bak"));
    assert(!strong_match(match_flags((const char[10]){0},"eboot.bin","/data/homebrew/PPSA93339/eboot.bin.bak")));
    assert(match_flags("PPSA93339","","")==MATCH_TITLE);
    assert(target_title("93339"));assert(!target_title("933390"));assert(!target_title("X93339"));assert(!target_title("93338"));assert(!target_title(""));
    assert(match_flags("93339","eboot.bin","")== (MATCH_TITLE|MATCH_EBOOT));
    assert(target_candidate("93339","eboot.bin",0,16408));assert(target_candidate("PPSA93339","eboot.bin",0,16408));
    assert(!target_candidate("93339","other",0,16408));assert(!target_candidate("93339","eboot.bin",-1,16408));assert(!target_candidate("93339","eboot.bin",0,0));assert(!target_candidate("99079","eboot.bin",0,16408));
    assert(range_contains(100,200,100));assert(!range_contains(100,200,200));assert(!range_contains(200,100,150));
    struct combo_state c={0};assert(!combo_update(&c,1,0x24));assert(!combo_update(&c,1,0));assert(!combo_update(&c,1,4));assert(combo_update(&c,1,0x24));assert(!combo_update(&c,1,0x24));assert(!combo_update(&c,1,0));assert(!combo_update(&c,1,0x24));
    struct combo_state d={0};assert(!combo_update(&d,1,0));assert(!combo_update(&d,0,0));assert(!combo_update(&d,1,0x24));assert(!combo_update(&d,1,0));assert(combo_update(&d,1,0x24));
    assert(BGH_HOST_BASE==UINT64_C(0x1000000000));
    assert(BGH_GUEST_IMAGE==UINT64_C(0x1080000000));
    assert(BGH_GUEST_DATA==UINT64_C(0x1084c9e898));
    assert(vm_capacity(100)==150);assert(vm_capacity(0)==0);
    assert(vm_capacity(BGH_VM_CAP)==BGH_VM_CAP);assert(vm_capacity(BGH_VM_CAP+1)==0);
    struct vm_region top[BGH_VM_TOP];size_t n=0;
    for(unsigned j=1;j<=20;j++)vm_top_insert(top,&n,(struct vm_region){.start=100,.end=100+j});
    assert(n==15);for(size_t j=0;j<n;j++)assert(top[j].end-top[j].start==20-j);
    vm_top_insert(top,&n,(struct vm_region){.start=500,.end=10});assert(n==15);
    assert(user_usable(0,1));assert(!user_usable(0,-1));assert(!user_usable(0,0));assert(!user_usable(-1,1));
    puts("Host assertions passed (title, candidate, record bounds, file magic, matching, range, combo latch)");return 0;
}
