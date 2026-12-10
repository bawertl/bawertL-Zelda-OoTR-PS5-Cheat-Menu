/* SPDX-License-Identifier: GPL-3.0-only */
#include "../probe_core.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(target_title("PPSA93339")); assert(!target_title("PPSA99079"));
    assert(!target_title("PPSA93338")); char bad[10]="PPSA93339";bad[9]='X';assert(!target_title(bad));
    assert(record_ok(200,100,100));assert(!record_ok(99,100,100));assert(!record_ok(200,0,100));assert(!record_ok(200,99,100));
    unsigned char e[64]={0x7f,'E','L','F',2,1};e[18]=62;
    assert(strcmp(image_kind(e,64),"ELF64 little-endian x86-64")==0);e[18]=183;
    assert(strcmp(image_kind(e,64),"ELF (other or unknown architecture)")==0);
    unsigned char s[]={0x4f,0x15,0x3d,0x1d};assert(strcmp(image_kind(s,4),"SELF-like magic (not decrypted)")==0);
    assert(strcmp(image_kind(s,3),"Unknown/truncated header")==0);
    puts("12 host assertions passed (title, record bounds, file magic)");return 0;
}
