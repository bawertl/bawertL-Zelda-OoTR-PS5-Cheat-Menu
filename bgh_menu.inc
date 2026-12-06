/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(__PROSPERO__)
extern "C" int bgh_menu_visible(void);
extern "C" int bgh_menu_value(int);
extern "C" int bgh_menu_selection(void);
extern "C" void bgh_menu_tick(unsigned,int);
static bool bgh_overlay_visible() { return bgh_menu_visible()!=0; }
static void bgh_overlay_input(uint32_t raw, bool normal) {
    const int keys[]={HOS_PAD_LSTICK,HOS_PAD_RSTICK,HOS_PAD_UP,HOS_PAD_DOWN,HOS_PAD_LEFT,HOS_PAD_RIGHT,HOS_PAD_SOUTH,HOS_PAD_EAST};
    unsigned mask=0;
    for(unsigned i=0;i<8;i++) if(raw & (1u<<keys[i])) mask|=1u<<i;
    bgh_menu_tick(mask,normal?1:0);
}
static void bgh_overlay_draw(ui::Ctx& c) {
    const float s=std::min(c.s, std::min(c.h/401.0f,c.w/760.0f));
    const float w=680*s,h=347*s,x=(c.w-w)*0.5f,y=(c.h-h)*0.5f;
    c.d->AddRectFilled(ImVec2(x,y),ImVec2(x+w,y+h),ui::rgba(15,20,27,246),10*s);
    c.d->AddRect(ImVec2(x,y),ImVec2(x+w,y+h),ui::kEdge,10*s);
    ui::text_mid(c,c.f.heading,24*s,x+24*s,y+30*s,ui::kGoldHi,"bawertL Zelda OoTR Cheat Menu");
    ui::text_mid(c,c.f.strong,13*s,x+24*s,y+56*s,ui::rgba(190,195,205,255),"V0.2.1  |  Longshot Oberon  |  PS5");
    static const char* names[]={"Unendlich Rubine","Super Jump","Unendlich Leben","Unendlich Magie","Kein Fallschaden"};
    const int selected=bgh_menu_selection();
    for(int i=0;i<5;i++) {
        const float row=y+(78+i*43)*s;
        c.d->AddRectFilled(ImVec2(x+16*s,row),ImVec2(x+w-16*s,row+39*s),i==selected?ui::rgba(65,80,103,255):ui::rgba(32,40,52,255),4*s);
        if(i==selected)c.d->AddRect(ImVec2(x+16*s,row),ImVec2(x+w-16*s,row+39*s),ui::kGoldHi,4*s);
        ui::text_mid(c,c.f.strong,18*s,x+32*s,row+19*s,ui::rgba(240,242,246,255),names[i]);
        int v=bgh_menu_value(i); char val[24];
        if(i==1 && v) snprintf(val,sizeof val,"<  %dx  >",v); else snprintf(val,sizeof val,"<  %s  >",v?"AN":"AUS");
        ui::text_mid(c,c.f.strong,18*s,x+w-150*s,row+19*s,v?ui::rgba(128,223,159,255):ui::rgba(193,196,202,255),val);
    }
    ui::text_mid(c,c.f.strong,14*s,x+24*s,y+309*s,ui::rgba(212,216,224,255),"D-Pad: Auswahl / Wert    X: Umschalten    Kreis / L3+R3: Schliessen");
    ui::text_mid(c,c.f.strong,13*s,x+24*s,y+330*s,ui::rgba(184,193,205,255),"Spiel laeuft im Hintergrund weiter");
}
#else
static bool bgh_overlay_visible(){return false;}
static void bgh_overlay_input(uint32_t,bool){}
static void bgh_overlay_draw(ui::Ctx&){}
#endif
