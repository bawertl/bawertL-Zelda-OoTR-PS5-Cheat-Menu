/* SPDX-License-Identifier: GPL-3.0-only */
/* Adapted from Longshot Oberon v3.0.0 host/hos_main.c oot_set_time.
 * Only dispatched on the validated player game thread. Report a request,
 * never claim the world clock actually changed. */
static int bgh27_set_time(Ctx *c,int hour) {
    if(hour!=0 && hour!=6 && hour!=12 && hour!=18)return 0;
    const uint64_t world=bgh_rd64(bgh_rd64(0x84c9e898ULL));
    A64Fn set_time=a64_lookup(0x834722d0ULL);
    if(!world || !set_time || !bgh_rd64(world+0x510))return 0;
    const Ctx saved=*c;
    c->x[0]=world;c->x[1]=(unsigned)hour*3600u;
    set_time(c);*c=saved;
    return 1;
}
