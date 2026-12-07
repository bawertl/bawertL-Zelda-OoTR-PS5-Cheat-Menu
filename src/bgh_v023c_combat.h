/* SPDX-License-Identifier: GPL-3.0-only */
/* Private V0.2.3: change the pending health CAS value, not guest code/data
 * pointers. The source of a hit is not established by the available traces.
 * This first hardware trial is intentionally receiver-based. Player health,
 * healing, zero damage and unknown receivers are excluded. */
void bgh23_combat_commit(Ctx *c) {
    const int kill=BGH_GET(bgh23_ohk), mult=BGH_GET(bgh23_damage_mult);
    if(!kill && (mult<2 || mult>10))return;
    const uint64_t player=BGH_GET(bgh_live_actor), h=c->x[19];
    const int64_t stamp=BGH_GET(bgh_play_ns), now=hos_now_ns();
    if(!player || !h || !stamp || now<stamp || now-stamp>=500000000LL ||
       !bgh_ready_build() || bgh_menu_visible() || hos_oot_menu_open() || bgh_events())return;
    const uint64_t target=bgh_rd64(h+24), life=bgh_rd64(h+7184);
    if(!target || target==player || !bgh_rd64(target) || !life ||
       !hos_mem_region(life+8,4) || c->x[13]!=life+8 ||
       hos_oot_is_player(c,h) || hos_oot_is_player(c,target))return;
    const uint32_t before=(uint32_t)c->x[11], normal=(uint32_t)c->x[12];
    if(!before || before>0x7fffffffu || normal>=before || bgh_rd32(life+8)!=before)return;
    const uint64_t damage=(uint64_t)(before-normal)*(unsigned)(kill?1:mult);
    const uint32_t after=kill || damage>=before ? 0u : (uint32_t)(before-damage);
    if(after==normal)return;
    c->x[12]=after;
    /* The original game's atomic compare/exchange still decides whether the
     * transaction commits. Log the proposed value, not a confirmed kill. */
    static int64_t last;
    int64_t prev=__atomic_load_n(&last,__ATOMIC_RELAXED);
    if((now<prev || now-prev>=250000000LL) &&
       __atomic_compare_exchange_n(&last,&prev,now,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))
        hos_log("BGH V0.2.3 combat: %s %u -> %u (normal %u)",kill?"OHK":"multiplier",before,after,normal);
}
