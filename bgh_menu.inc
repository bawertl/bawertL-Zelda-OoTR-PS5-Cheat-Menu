/* SPDX-License-Identifier: GPL-3.0-only */
/* Native controller adaptation of bawertL/Apple-Design-Skill, sections
 * 1, 3, 4, 7, 12, 14, 15, 16. No additional GPU pass or font asset. */
#if defined(__PROSPERO__)
extern "C" int bgh_menu_visible(void);
extern "C" int bgh_menu_value(int);
extern "C" int bgh_menu_selection(void);
extern "C" void bgh_menu_tick(unsigned,int);
static std::atomic<bool> bgh_apple_fade{false}, bgh_apple_reset{false};
static bool bgh_overlay_visible() {
    return bgh_menu_visible()!=0 || bgh_apple_fade.load(std::memory_order_relaxed);
}
static void bgh_overlay_input(uint32_t raw, bool normal) {
    const int keys[]={HOS_PAD_LSTICK,HOS_PAD_RSTICK,HOS_PAD_UP,HOS_PAD_DOWN,HOS_PAD_LEFT,HOS_PAD_RIGHT,HOS_PAD_SOUTH,HOS_PAD_EAST};
    unsigned mask=0;
    for(unsigned i=0;i<8;i++) if(raw & (1u<<keys[i])) mask|=1u<<i;
    bgh_menu_tick(mask,normal?1:0);
    if(normal) {
        bgh_apple_fade.store(false,std::memory_order_relaxed);
        bgh_apple_reset.store(true,std::memory_order_relaxed);
    } else if(bgh_menu_visible()) bgh_apple_fade.store(true,std::memory_order_relaxed);
}
// Exact critically damped spring solution. Retarget from current position
// AND velocity; never block input during transitions. Response in seconds.
struct BghAppleSpring {
    float p=0, v=0;
    void snap(float target) { p=target; v=0; }
    void step(float target,float dt,float response) {
        const float k=6.2831853f/response;
        const float d=p-target, b=v+k*d, e=std::exp(-k*dt);
        p=target+(d+b*dt)*e; v=(v-k*b*dt)*e;
        if(std::abs(p-target)<0.0005f && std::abs(v)<0.005f) snap(target);
    }
    float unit() const { return std::max(0.0f,std::min(1.0f,p)); }
};
static void bgh_overlay_draw(ui::Ctx& c) {
    static BghAppleSpring material, switches[7], focus[7];
    static int64_t last=0;
    // Optional static feedback for players sensitive to motion. No global setting changes.
    static const char* reduced_env=getenv("BGH_REDUCED_MOTION");
    const bool reduced=reduced_env && !strcmp(reduced_env,"1");
    const int64_t now=prof_now();
    const float dt=last?std::max(0.0f,std::min(0.05f,float((now-last)/1e9))):1.0f/60.0f;
    const bool reset=bgh_apple_reset.exchange(false,std::memory_order_relaxed);
    const bool fresh=!last || now-last>250000000LL || reset;
    last=now;
    const bool open=bgh_menu_visible()!=0;
    const int selected=bgh_menu_selection();
    int values[7], active=0;
    for(int i=0;i<7;i++){values[i]=bgh_menu_value(i);if(values[i])++active;}
    if(fresh) {
        material.snap(0);
        for(int i=0;i<7;i++){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==selected?1.f:0.f);}
    }
    if(reduced) material.snap(open?1.f:0.f); else material.step(open?1.f:0.f,dt,0.30f);
    const float a=material.unit();
    if(!open && a<0.003f) { material.snap(0); last=0; bgh_apple_fade.store(false,std::memory_order_relaxed); return; }
    for(int i=0;i<7;i++) {
        if(reduced){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==selected?1.f:0.f);}
        else {switches[i].step(values[i]?1.f:0.f,dt,0.30f);focus[i].step(i==selected?1.f:0.f,dt,0.30f);}
    }
    const float s=std::min(c.s,std::min(c.h/568.f,c.w/740.f))*(reduced?1.f:(0.975f+0.025f*a));
    const float w=680*s,h=522*s,x=(c.w-w)*0.5f,y=(c.h-h)*0.5f;
    auto col=[&](int r,int g,int b,int opacity=255){return ui::rgba(r,g,b,int(opacity*a+0.5f));};
    auto rect=[&](float l,float t,float r,float b,ImU32 color,float radius){
        c.d->AddRectFilled(ImVec2(x+l*s,y+t*s),ImVec2(x+r*s,y+b*s),color,radius*s);
    };
    auto outline=[&](float l,float t,float r,float b,ImU32 color,float radius){
        c.d->AddRect(ImVec2(x+l*s,y+t*s),ImVec2(x+r*s,y+b*s),color,radius*s);
    };
    auto txt=[&](ImFont* f,float px,float l,float t,ImU32 color,const char* text){
        ui::text_mid(c,f,px*s,x+l*s,y+t*s,color,text);
    };
    auto centre=[&](ImFont* f,float px,float l,float t,ImU32 color,const char* text){
        ui::text_mid_centre(c,f,px*s,x+l*s,y+t*s,color,text);
    };
    const ImU32 white=col(248,249,252), soft=col(196,204,217), muted=col(166,177,194), green=col(102,231,157), blue=col(119,185,255);
    // Dark translucent material, subtle depth and a light-catching edge.
    // The game remains visible; no scrim or background blur render pass.
    rect(-7,1,687,533,col(0,0,0,35),30);
    rect(-3,4,683,529,col(0,0,0,55),28);
    rect(0,0,680,522,col(22,25,32,243),24);
    outline(0,0,680,522,col(255,255,255,46),24);
    txt(c.f.strong,24,26,32,white,"bawertL Zelda OoTR Cheat Menu");
    txt(c.f.body,14,26,57,soft,"V0.2.2  |  Longshot Oberon  |  PS5");
    char count[24];snprintf(count,sizeof count,"%d / 7 aktiv",active);
    rect(542,19,655,49,col(255,255,255,15),15);
    centre(c.f.strong,14,598.5f,34,active?green:soft,count);
    static const char* names[]={"Unendlich Rubine","Super Jump","Unendlich Leben","Unendlich Magie","Kein Fallschaden","Unendlich Tauchen","Erhöhte Tauchtiefe (20)"};
    rect(18,82,662,446,col(8,10,14,92),16);
    for(int i=0;i<7;i++) {
        const float row=87+i*51, mid=row+24;
        const bool sel=i==selected,on=values[i]!=0;
        const float f=focus[i].unit();
        if(f>0.001f)rect(23,row,657,row+48,col(64,142,255,int(29*f)),12);
        // Selection is visible immediately even while material feedback animates.
        if(sel){outline(23,row,657,row+48,col(117,180,255,205),12);rect(29,row+14,33,row+34,blue,2);}
        if(i<6)rect(43,row+49,637,row+50,col(255,255,255,15),0);
        txt(sel?c.f.strong:c.f.body,19,45,mid,white,names[i]);
        if(i==1) {
            rect(477,row+9,635,row+39,col(255,255,255,20),15);
            centre(c.f.strong,19,495,mid,sel?blue:soft,"<");
            centre(c.f.strong,19,617,mid,sel?blue:soft,">");
            char val[16];if(on)snprintf(val,sizeof val,"%dx",values[i]);else snprintf(val,sizeof val,"AUS");
            centre(c.f.strong,16,556,mid,on?green:soft,val);
        } else {
            ui::text_mid_right(c,c.f.strong,15*s,x+558*s,y+mid*s,on?green:soft,on?"AN":"AUS");
            const float p=switches[i].unit();
            rect(574,row+9,634,row+39,col(int(75-29*p),int(82+116*p),int(96+23*p)),15);
            c.d->AddCircleFilled(ImVec2(x+(589+30*p)*s,y+mid*s),12*s,white);
        }
    }
    txt(c.f.strong,14,26,468,white,"D-Pad: Auswahl / Wert    X: Umschalten    Kreis / L3+R3: Schliessen");
    txt(c.f.body,13,26,494,muted,"Spiel laeuft im Hintergrund weiter");
}
#else
static bool bgh_overlay_visible(){return false;}
static void bgh_overlay_input(uint32_t,bool){}
static void bgh_overlay_draw(ui::Ctx&){}
#endif
