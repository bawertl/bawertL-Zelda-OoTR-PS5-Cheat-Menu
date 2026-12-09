/* SPDX-License-Identifier: GPL-3.0-only */
/* Native menu. Draw raw localized text: do NOT call ui::text*, which translates via Longshot again. */
#if defined(__PROSPERO__)
extern "C" int bgh_menu_visible(void);
extern "C" int bgh_menu_value(int);
extern "C" int bgh_menu_selection(void);
extern "C" int bgh23_page(void);
extern "C" int bgh30_shop_choice(void);
extern "C" int bgh30_shop_amount(void);
/* SPDX-License-Identifier: GPL-3.0-only */
/* Exact item actor names listed in Oberon v3.0.0 gpu/vk/oot_cheat_items.h.
 * kind 0=unique gear, 1=consumable. No quest flags or bottle slots. */
#define BGH30_ITEMS(X) \
 X("Deku-Schild", "Deku Shield", "Weapon_Shield_Deku", 0, 0, 0) \
 X("Hylia-Schild", "Hylian Shield", "Weapon_Shield_Hylian", 0, 0, 1) \
 X("Spiegelschild", "Mirror Shield", "Weapon_Shield_Mirror", 0, 0, 2) \
 X("Goronen-Gewand", "Goron Tunic", "Armor_Adult_Goron", 0, 1, 5) \
 X("Zora-Gewand", "Zora Tunic", "Armor_Adult_Zora", 0, 1, 1) \
 X("Eisenstiefel", "Iron Boots", "Armor_Adult_HeavyBoot", 0, 2, 2) \
 X("Gleitstiefel", "Hover Boots", "Armor_Adult_HoverBoot", 0, 2, 3) \
 X("Deku-Stäbe", "Deku Sticks", "Item_DekuStick", 1, 3, 0) \
 X("Deku-Nüsse", "Deku Nuts", "Item_DekuNut", 1, 4, 3) \
 X("Bomben", "Bombs", "Item_Bomb", 1, 5, 1) \
 X("Krabbelminen", "Bombchus", "Item_Bombchu", 1, 6, 3) \
 X("Pfeile", "Arrows", "Item_Arrow_Normal", 1, 7, 2) \
 X("Deku-Kerne", "Deku Seeds", "Item_DekuSeed", 1, 4, 1) \
 X("Wundererbsen", "Magic Beans", "Item_MagicBean", 1, 4, 4) \
 X("Kokiri-Schwert", "Kokiri Sword", "Weapon_Sword_Kokiri", 0, 8, 4) \
 X("Riesenklinge", "Giant's Knife", "Weapon_Sword_Giant", 0, 8, 0) \
 X("Biggoron-Schwert", "Biggoron's Sword", "Weapon_Sword_Biggoron", 0, 8, 3) \
 X("Feenschleuder", "Fairy Slingshot", "Weapon_Range_SlingShot", 0, 9, 0) \
 X("Feenbogen", "Fairy Bow", "Weapon_Range_Bow", 0, 10, 3)
#define BGH30_COUNT 19

extern "C" int bgh23_editing(void);
extern "C" int bgh23_destination(void);
extern "C" int bgh23_result(void);
extern "C" int bgh26_language(void);
extern "C" int bgh26_language_error(void);
extern "C" void bgh_menu_tick(unsigned,int);
static std::atomic<bool> bgh_material_fade{false}, bgh_material_reset{false};
static bool bgh_overlay_visible() {
    return bgh_menu_visible()!=0 || bgh_material_fade.load(std::memory_order_relaxed);
}
static void bgh_overlay_input(uint32_t raw, bool normal) {
    const int keys[]={HOS_PAD_LSTICK,HOS_PAD_RSTICK,HOS_PAD_UP,HOS_PAD_DOWN,HOS_PAD_LEFT,HOS_PAD_RIGHT,HOS_PAD_SOUTH,HOS_PAD_EAST};
    unsigned mask=0;
    for(unsigned i=0;i<8;i++) if(raw & (1u<<keys[i])) mask|=1u<<i;
    bgh_menu_tick(mask,normal?1:0);
    if(normal) {
        bgh_material_fade.store(false,std::memory_order_relaxed);
        bgh_material_reset.store(true,std::memory_order_relaxed);
    } else if(bgh_menu_visible()) bgh_material_fade.store(true,std::memory_order_relaxed);
}
// Exact critically damped spring solution. Retarget from current position
// AND velocity; never block input during transitions. Response in seconds.
struct BghSpring {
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
/* Original project-drawn placeholder; not a verified game texture. */
static const unsigned long long bgh29_scarecrow_icon[40]={0x0ULL, 0x0ULL, 0x0ULL, 0x0ULL, 0x0ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0xfffe000ULL, 0xfffe000ULL, 0x1fffe000ULL, 0x1ffff000ULL, 0x3ffff000ULL, 0x7ffff800ULL, 0xfffffc00ULL, 0x1fffffe00ULL, 0x1ff0000ULL, 0x3ff8000ULL, 0x3ff8000ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0x3ff8000ULL, 0x3ff8000ULL, 0x1801ff0060ULL, 0x1ffffffff0ULL, 0x1ffffffff0ULL, 0x1ffffffff0ULL, 0x1803ff8060ULL, 0x1803ff8060ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0x7ffc000ULL, 0xfffe000ULL, 0xfffe000ULL, 0x380000ULL, 0x380000ULL, 0x380000ULL, 0x380000ULL, 0x380000ULL};
static void bgh_overlay_draw(ui::Ctx& c) {
    static BghSpring material, switches[32], focus[32];
    static int64_t last=0;
    // Optional static feedback for players sensitive to motion. No global setting changes.
    static const char* reduced_env=getenv("BGH_REDUCED_MOTION");
    const bool reduced=reduced_env && !strcmp(reduced_env,"1");
    const int64_t now=prof_now();
    const float dt=last?std::max(0.0f,std::min(0.05f,float((now-last)/1e9))):1.0f/60.0f;
    const bool reset=bgh_material_reset.exchange(false,std::memory_order_relaxed);
    const bool fresh=!last || now-last>250000000LL || reset;
    last=now;
    const bool open=bgh_menu_visible()!=0;
    const int selected=bgh_menu_selection();
    const int page=bgh23_page();
    const bool time=page==2;
    const bool travel=page==1||page==2;
    const bool home=page==0,category=page==3||page==4,shop=page==5;
    const int choice=std::max(0,std::min(time?3:30,bgh23_destination()));
    const int start=travel&&!time?(choice/7)*7:0;
    const int rows=time?4:travel?std::min(7,31-start):category?8:0;
    const int local=travel?choice-start:selected;
    static int prevPage=-1, prevTravel=-1;
    const bool pageChanged=prevPage!=start||prevTravel!=page;
    prevPage=start;prevTravel=page;
    int values[32]={}, active=0;
    for(int i=0;i<9;i++)if(bgh_menu_value(i))++active;
    if(bgh_menu_value(12))++active;
    if(bgh_menu_value(13)>1)++active;
    if(bgh_menu_value(14))++active;
    if(bgh_menu_value(28)>100)++active;
    if(bgh_menu_value(29))++active;
    for(int i=0;i<32;i++)values[i]=travel?0:bgh_menu_value(i);
    if(fresh) material.snap(0);
    if(fresh||pageChanged)for(int i=0;i<32;i++){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
    if(reduced) material.snap(open?1.f:0.f); else material.step(open?1.f:0.f,dt,0.30f);
    const float a=material.unit();
    if(!open && a<0.003f) { material.snap(0); last=0; bgh_material_fade.store(false,std::memory_order_relaxed); return; }
    for(int i=0;i<32;i++) {
        if(reduced){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
        else {switches[i].step(values[i]?1.f:0.f,dt,0.30f);focus[i].step(i==local?1.f:0.f,dt,0.30f);}
    }
    const float panel=travel?680.f:(category||shop)?900.f:1080.f;
    const float ph=time?372.f:travel?522.f:604.f;
    const float s=std::min(c.s,std::min(c.h/(ph+46.f),c.w/(panel+60.f)))*(reduced?1.f:(0.975f+0.025f*a));
    const float w=panel*s,h=ph*s,x=(c.w-w)*0.5f,y=(c.h-h)*0.5f;
    auto col=[&](int r,int g,int b,int opacity=255){return ui::rgba(r,g,b,int(opacity*a+0.5f));};
    auto rect=[&](float l,float t,float r,float b,ImU32 color,float radius){
        c.d->AddRectFilled(ImVec2(x+l*s,y+t*s),ImVec2(x+r*s,y+b*s),color,radius*s);
    };
    auto outline=[&](float l,float t,float r,float b,ImU32 color,float radius){
        c.d->AddRect(ImVec2(x+l*s,y+t*s),ImVec2(x+r*s,y+b*s),color,radius*s);
    };
    auto txt=[&](ImFont* f,float px,float l,float t,ImU32 color,const char* text){
        const float size=px*s;
        c.d->AddText(f,size,ImVec2(x+l*s,y+t*s-f->GetFontBaked(size)->Ascent+0.35f*size),color,text,nullptr,0);
    };
    auto centre=[&](ImFont* f,float px,float l,float t,ImU32 color,const char* text){
        const float size=px*s;
        c.d->AddText(f,size,ImVec2(x+l*s-f->CalcTextSizeA(size,FLT_MAX,0,text).x*0.5f,y+t*s-f->GetFontBaked(size)->Ascent+0.35f*size),color,text,nullptr,0);
    };
    const ImU32 white=col(248,249,252), soft=col(196,204,217), muted=col(166,177,194), green=col(102,231,157), blue=col(119,185,255);
    // Dark translucent material, subtle depth and a light-catching edge.
    // The game remains visible; no scrim or background blur render pass.
    rect(-7,1,panel+7,ph+11,col(0,0,0,35),30);
    rect(-3,4,panel+3,ph+7,col(0,0,0,55),28);
    rect(0,0,panel,ph,col(22,25,32,243),24);
    outline(0,0,panel,ph,col(255,255,255,46),24);
    txt(c.f.strong,24,26,32,white,"bawertL Zelda OoTR Cheat Menu");
    txt(c.f.body,14,26,57,soft,"V0.2.7-dev4  |  PS5");
    const bool de=bgh26_language()!=0;
    auto tr=[&](const char* german,const char* english){return de?german:english;};
    char count[32];if(shop)snprintf(count,sizeof count,tr("%d Artikel","%d items"),BGH30_COUNT);else if(time)snprintf(count,sizeof count,tr("Tageszeit","Time Control"));else if(travel)snprintf(count,sizeof count,tr("Ziel %d/31","Destination %d/31"),choice+1);else snprintf(count,sizeof count,tr("%d / 14 aktiv","%d / 14 active"),active);
    const float counter_right=home?panel-215:panel-25;
    rect(counter_right-132,19,counter_right,49,col(255,255,255,15),15);
    centre(c.f.strong,14,counter_right-66,34,active?green:soft,count);
    if(home){
        centre(c.f.body,12,panel-112,12,soft,tr("Sprache","Language"));
        for(int k=0;k<2;k++){
            const int id=17+k;const bool sel=selected==id,chosen=de?(k==0):(k==1);
            const float l=panel-198+k*88,r=l+83;
            rect(l,22,r,54,chosen?col(40,112,75,180):col(255,255,255,19),9);
            if(sel)outline(l,22,r,54,blue,9);
            // Flags are vector shapes, not emoji; no new font or texture needed.
            const float fx=l+10,fy=31,fw=23,fh=14;
            if(!k){rect(fx,fy,fx+fw,fy+fh/3,col(20,20,20),0);rect(fx,fy+fh/3,fx+fw,fy+fh*2/3,col(221,0,0),0);rect(fx,fy+fh*2/3,fx+fw,fy+fh,col(255,206,0),0);}
            else {
                rect(fx,fy,fx+fw,fy+fh,col(20,48,100),0);
                auto line=[&](float x1,float y1,float x2,float y2,ImU32 cc,float thickness){c.d->AddLine(ImVec2(x+x1*s,y+y1*s),ImVec2(x+x2*s,y+y2*s),cc,thickness*s);};
                line(fx+1,fy+1,fx+fw-1,fy+fh-1,col(250,250,250),2.6f);line(fx+1,fy+fh-1,fx+fw-1,fy+1,col(250,250,250),2.6f);
                line(fx+1,fy+1,fx+fw-1,fy+fh-1,col(200,20,45),1.f);line(fx+1,fy+fh-1,fx+fw-1,fy+1,col(200,20,45),1.f);
                rect(fx,fy+5,fx+fw,fy+9,col(250,250,250),0);rect(fx+9,fy,fx+14,fy+fh,col(250,250,250),0);
                rect(fx,fy+6,fx+fw,fy+8,col(200,20,45),0);rect(fx+10,fy,fx+13,fy+fh,col(200,20,45),0);
            }
            centre(c.f.strong,14,l+57,38,chosen?green:white,k?"EN":"DE");
        }
    }
    static const char* names_de[]={"Unendlich Rubine","Supersprung","Unendlich Leben","Unendlich Magie","Kein Fallschaden","Unendlich Tauchen","Erhöhte Tauchtiefe (20)","Unendlich Bomben","Unendlich Pfeile","Maximale Geldbörse","Teleportation","Alter wechseln","Ein-Treffer-Kill","Schadensmultiplikator","Unendlich Steinschleuder-Munition","100 Skulltula-Symbole","Easy Mode"};
    static const char* names_en[]={"Infinite Rupees","Super Jump","Infinite Health","Infinite Magic","No Fall Damage","Infinite Diving","Increased Dive Depth (20)","Infinite Bombs","Infinite Arrows","Maximum Wallet","Teleportation","Switch Age","One Hit Kill","Damage Multiplier","Infinite Slingshot Ammo","100 Gold Skulltula Tokens","Easy Mode"};
    static const char* destinations_de[]={"Kokiri-Wald","Hyrule-Ebene","Kakariko","Marktplatz","Schloss Hyrule / Ganon","Verlorene Wälder","Heilige Lichtung","Hylia-See","Friedhof","Todesberg-Pfad","Todesberg-Krater","Goronia","Zora-Fluss","Zoras Reich","Zoras Quelle","Gerudo-Tal","Gerudo-Festung","Gespensterwüste","Wüstenkoloss","Deku-Baum","Dodongos Höhle","Jabu-Jabus Bauch","Waldtempel","Feuertempel","Wassertempel","Schattentempel","Geistertempel","Grund des Brunnens","Eishöhle","Gerudo-Trainingsarena","Ganons Schloss"};
    static const char* destinations_en[]={"Kokiri Forest","Hyrule Field","Kakariko Village","Market","Hyrule Castle / Ganon","Lost Woods","Sacred Forest Meadow","Lake Hylia","Graveyard","Death Mountain Trail","Death Mountain Crater","Goron City","Zora River","Zora's Domain","Zora's Fountain","Gerudo Valley","Gerudo Fortress","Haunted Wasteland","Desert Colossus","Deku Tree","Dodongo's Cavern","Jabu-Jabu's Belly","Forest Temple","Fire Temple","Water Temple","Shadow Temple","Spirit Temple","Bottom of the Well","Ice Cavern","Gerudo Training Ground","Ganon's Castle"};
    const auto names=de?names_de:names_en;
    const auto destinations=de?destinations_de:destinations_en;
    if(travel) rect(18,82,662,time?293:446,col(8,10,14,92),16);
    else if(category)txt(c.f.strong,18,28,84,white,page==3?tr("SPIELER","PLAYER"):tr("AUSRÜSTUNG & KAMPF","EQUIPMENT & COMBAT"));
    static const char* time_de[]={"Morgen 06:00","Mittag 12:00","Abend 18:00","Mitternacht 00:00"};
    static const char* time_en[]={"Morning 06:00","Noon 12:00","Evening 18:00","Midnight 00:00"};
    static const int player[]={2,3,4,5,6,1,28,29},equipment[]={0,7,8,14,9,15,12,13};
    for(int i=0;i<rows;i++) {
        const int index=travel?start+i:(page==3?player[i]:equipment[i]);
        const float left=travel?23.f:24.f;
        const float right=travel?657.f:panel-24.f;
        const float row=travel?87+i*51:102+i*52;
        const float mid=row+22;
        const int slot=travel?i:index;
        const bool sel=slot==local,on=index==13?values[slot]>1:index==28?values[slot]>100:values[slot]!=0;
        const float f=focus[slot].unit();
        if(!travel)rect(left,row,right,row+44,col(255,255,255,13),11);
        if(f>0.001f)rect(left,row,right,row+44,col(64,142,255,int(35*f)),11);
        if(sel){outline(left,row,right,row+44,col(117,180,255,205),11);rect(left+6,row+12,left+10,row+32,blue,2);}
        if(travel&&i<rows-1)rect(43,row+49,637,row+50,col(255,255,255,15),0);
        txt(sel?c.f.strong:c.f.body,index==14&&!travel?15:19,left+22,mid,white,time?(de?time_de[index]:time_en[index]):travel?destinations[index]:index==28?tr("Laufgeschwindigkeit","Super Speed"):index==29?tr("Noclip & Flugmodus","Noclip & Fly Mode"):names[index]);
        if(travel || (index==9 || index==15)) {
            rect(right-165,row+7,right-12,row+37,col(255,255,255,20),15);
            centre(c.f.strong,15,right-88.5f,mid,sel?blue:soft,time?tr("Setzen","Set"):travel?tr("Reisen","Travel"):index==15?tr("Auffüllen","Fill"):(de?"Freischalten":"Unlock"));
        } else if(index==1 || index==13 || index==28) {
            const bool edit=bgh23_editing()==index && sel;
            rect(right-165,row+7,right-12,row+37,col(edit?64:255,edit?142:255,255,edit?75:20),15);
            if(edit){centre(c.f.strong,19,right-148,mid,blue,"<");centre(c.f.strong,19,right-29,mid,blue,">");}
            char val[16];if(index==28){int v=values[slot];if(v%100)snprintf(val,sizeof val,"%d%s5x",v/100,de?",":".");else snprintf(val,sizeof val,"%dx",v/100);}else if(on||index==13)snprintf(val,sizeof val,"%dx",values[slot]);else snprintf(val,sizeof val,"%s",tr("AUS","OFF"));
            centre(c.f.strong,16,right-88.5f,mid,on?green:soft,val);
        } else {
            centre(c.f.strong,15,right-117,mid,on?green:soft,on?tr("AN","ON"):tr("AUS","OFF"));
            const float p=switches[slot].unit();
            rect(right-76,row+7,right-16,row+37,col(int(75-29*p),int(82+116*p),int(96+23*p)),15);
            c.d->AddCircleFilled(ImVec2(x+(right-61+30*p)*s,y+mid*s),12*s,white);
        }
    }
    if(shop){
        #define BGH30_ROW(de,en,key,kind,icon,tint) {de,en,kind,icon,tint},
        static const struct {const char* de;const char* en;int kind,icon,tint;} goods[]={BGH30_ITEMS(BGH30_ROW)};
        #undef BGH30_ROW
        const int idx=std::max(0,std::min(BGH30_COUNT-1,bgh30_shop_choice()));
        const int first=(idx/7)*7, n=std::min(7,BGH30_COUNT-first);
        txt(c.f.strong,19,28,84,white,tr("SHOP – GRATIS","SHOP – FREE"));
        char pg[32];snprintf(pg,sizeof pg,tr("%d / %d","%d / %d"),idx+1,BGH30_COUNT);centre(c.f.body,14,panel-80,84,soft,pg);
        auto item_icon=[&](int type,int tint,float xx,float yy){
            const ImU32 colors[]={col(196,145,85),col(100,166,255),col(205,215,226),col(244,178,77),col(105,220,147),col(234,92,95)};
            const ImU32 cc=colors[tint];
            auto L=[&](float a,float b,float d,float e,ImU32 q,float thick=2.5f){c.d->AddLine(ImVec2(x+(xx+a)*s,y+(yy+b)*s),ImVec2(x+(xx+d)*s,y+(yy+e)*s),q,thick*s);};
            auto D=[&](float a,float b,float r,ImU32 q){c.d->AddCircleFilled(ImVec2(x+(xx+a)*s,y+(yy+b)*s),r*s,q);};
            auto R=[&](float a,float b,float d,float e,ImU32 q,float rr=2){rect(xx+a,yy+b,xx+d,yy+e,q,rr);};
            if(type==0){L(-11,-11,11,-11,cc);L(-11,-11,-9,4,cc);L(11,-11,9,4,cc);L(-9,4,0,13,cc);L(9,4,0,13,cc);L(0,-7,0,6,cc);}
            if(type==1){L(-6,-11,-14,-4,cc);L(-14,-4,-9,3,cc);L(-9,3,-7,0,cc);L(6,-11,14,-4,cc);L(14,-4,9,3,cc);L(9,3,7,0,cc);R(-7,-8,7,12,cc);L(-6,-11,0,-6,white,1.4f);L(6,-11,0,-6,white,1.4f);}
            if(type==2){R(-11,-12,-3,8,cc);R(2,-12,10,8,cc);R(-11,5,0,12,cc);R(2,5,14,12,cc);}
            if(type==3){L(-10,12,9,-12,cc,5);L(4,-4,-4,-10,cc,3);}
            if(type==4){D(-6,3,7,cc);D(6,-3,7,cc);L(-7,-1,-1,-6,white,1.5f);L(5,-9,10,-5,white,1.5f);}
            if(type==5){D(0,3,10,cc);R(-4,-10,4,-5,soft);L(0,-10,8,-14,col(247,195,70),2);}
            if(type==6){R(-10,-5,10,9,cc,6);L(-9,-5,-12,-12,cc,4);L(9,-5,12,-12,cc,4);D(-4,-1,2,white);D(4,-1,2,white);}
            if(type==7){L(-11,11,11,-11,cc,3);L(11,-11,2,-9,cc);L(11,-11,9,-2,cc);L(-11,5,-11,11,cc);L(-5,11,-11,11,cc);}
            if(type==8){L(-9,10,11,-12,cc,5);L(-8,-1,2,9,soft,3);L(-9,10,-13,14,soft,4);}
            if(type==9){L(0,12,0,0,cc,4);L(0,0,-9,-11,cc,4);L(0,0,9,-11,cc,4);L(-9,-11,9,-11,white,1.5f);}
            if(type==10){L(-7,-13,8,-6,cc,3);L(8,-6,8,6,cc,3);L(8,6,-7,13,cc,3);L(-7,-13,-7,13,soft,1.8f);L(-10,0,12,0,cc,2);}
        };
        for(int i=0;i<n;i++){
            const int j=first+i;const auto& g=goods[j];const bool sel=j==idx;const float t=103+i*56.f,m=t+24;
            rect(24,t,panel-24,t+48,sel?col(64,142,255,42):col(255,255,255,13),11);
            if(sel)outline(24,t,panel-24,t+48,blue,11);
            rect(36,t+6,72,t+42,col(255,255,255,17),9);item_icon(g.icon,g.tint,54,m);
            txt(c.f.strong,19,87,m,white,de?g.de:g.en);
            char q[24];snprintf(q,sizeof q,sel&&g.kind?"< %dx >":"%dx",g.kind?bgh30_shop_amount():1);
            centre(c.f.body,16,panel-239,m,soft,q);
            rect(panel-165,t+8,panel-39,t+40,col(255,255,255,20),15);centre(c.f.strong,15,panel-102,m,sel?blue:soft,tr("X: Holen","X: Get"));
        }
        centre(c.f.strong,14,panel/2,522,white,tr("D-Pad: Auswahl / Menge   X: Holen   Kreis: Zurück","D-pad: Select / Quantity   X: Get   Circle: Back"));
        centre(c.f.body,13,panel/2,550,muted,tr("Kostenlos – Spiel prüft Platz und Voraussetzungen","Free – game checks capacity and requirements"));
        centre(c.f.body,13,panel/2,575,muted,tr("Nach Auswahl: zurück ins Spiel zur Gegenstandsvergabe","After selection: return to gameplay to grant item"));
        return;
    }
    if(home){
        const int ids[]={20,21,19,11,16,10};
        const char* labels[]={tr("Spieler","Player"),tr("Ausrüstung & Kampf","Equipment & Combat"),tr("Tageszeit","Time Control"),tr("Alter wechseln","Switch Age"),"Easy Mode",tr("Teleportation","Teleportation")};
        auto line=[&](float x1,float y1,float x2,float y2,ImU32 cc,float width=2.2f){c.d->AddLine(ImVec2(x+x1*s,y+y1*s),ImVec2(x+x2*s,y+y2*s),cc,width*s);};
        auto dot=[&](float xx,float yy,float rr,ImU32 cc){c.d->AddCircleFilled(ImVec2(x+xx*s,y+yy*s),rr*s,cc);};
        auto icon=[&](int k,float xx,float yy,ImU32 cc){
            if(k==0){dot(xx,yy-9,6,cc);line(xx-11,yy+12,xx-8,yy+3,cc,3);line(xx-8,yy+3,xx+8,yy+3,cc,3);line(xx+8,yy+3,xx+11,yy+12,cc,3);line(xx-11,yy+12,xx+11,yy+12,cc,3);}
            if(k==1){line(xx-11,yy+11,xx+12,yy-12,cc,3);line(xx-12,yy+1,xx-1,yy+12,cc,3);line(xx+11,yy+11,xx-12,yy-12,cc,3);line(xx+12,yy+1,xx+1,yy+12,cc,3);}
            if(k==2){dot(xx-4,yy,7,cc);for(int j=0;j<8;j++){float q=j*0.78539816f;line(xx-4+9*std::cos(q),yy+9*std::sin(q),xx-4+13*std::cos(q),yy+13*std::sin(q),cc,1.8f);}dot(xx+11,yy+7,6,cc);dot(xx+13,yy+4,5,col(34,39,48));}
            if(k==3){line(xx-12,yy-5,xx+12,yy-5,cc,2.5f);line(xx+12,yy-5,xx+6,yy-11,cc);line(xx+12,yy-5,xx+6,yy+1,cc);line(xx+12,yy+6,xx-12,yy+6,cc,2.5f);line(xx-12,yy+6,xx-6,yy,cc);line(xx-12,yy+6,xx-6,yy+12,cc);}
            if(k==4){for(int j=0;j<5;j++){float a=-1.5707963f+j*1.2566371f,b=a+0.6283185f,d=a+1.2566371f;line(xx+13*std::cos(a),yy+13*std::sin(a),xx+5*std::cos(b),yy+5*std::sin(b),cc);line(xx+5*std::cos(b),yy+5*std::sin(b),xx+13*std::cos(d),yy+13*std::sin(d),cc);}}
            if(k==5){dot(xx,yy-5,10,cc);dot(xx,yy-5,4,col(34,39,48));line(xx-7,yy+1,xx,yy+13,cc,3);line(xx+7,yy+1,xx,yy+13,cc,3);}
        };
        for(int k=0;k<6;k++){
            const int id=ids[k];const float l=24+(k%2)*526.f,r=l+506.f,t=82+(k/2)*74.f;const bool sel=selected==id,easy=id==16&&values[16];
            rect(l,t,r,t+64,easy?col(40,112,75,150):col(255,255,255,16),13);
            if(focus[id].unit()>0.001f)rect(l,t,r,t+64,col(64,142,255,int(35*focus[id].unit())),13);
            if(sel)outline(l,t,r,t+64,blue,13);
            rect(l+13,t+12,l+53,t+52,col(255,255,255,17),11);icon(k,l+33,t+32,easy?green:blue);
            txt(c.f.strong,21,l+69,t+26,white,labels[k]);
            txt(c.f.body,13,l+69,t+47,easy?green:soft,k==0?tr("Spielerfähigkeiten","Player abilities"):k==1?tr("Inventar und Kampfeffekte","Inventory and combat"):k==2?tr("4 Tageszeiten","4 times of day"):k==3?tr("Kind / Erwachsen","Child / Adult"):k==4?(easy?tr("AN","ON"):tr("AUS","OFF")):tr("31 Reiseziele","31 destinations"));
            if(k<3||k==5)centre(c.f.strong,20,r-20,t+32,soft,">");
        }
        rect(24,310,panel-24,311,col(255,255,255,26),0);
        txt(c.f.strong,13,28,325,muted,tr("OKARINA-MELODIEN","OCARINA SONGS"));
        static const char* songs_de[]={"Zeldas Wiegenlied","Vogelscheuchenlied","Salias Lied","Hymne der Sonne","Hymne der Zeit","Hymne des Sturms"};
        static const char* songs_en[]={"Zelda's Lullaby","Scarecrow's Song","Saria's Song","Sun's Song","Song of Time","Song of Storms"};
/* Photo-derived monochrome masks from user supplied IMG_1193.jpeg; not raw Nintendo assets. */
static const unsigned long long bgh28_song_icons[6][40]={
    {0x0ULL,0x0ULL,0x0ULL,0x80000ULL,0x1c0000ULL,0x1e0000ULL,0x3e0000ULL,0x7f0000ULL,0x7f0000ULL,0xff8000ULL,0xffc000ULL,0x1ffc000ULL,0x3ffe000ULL,0x3ffe000ULL,0x7fff000ULL,0x7fff800ULL,0xffff800ULL,0xffffc00ULL,0x1ffffc00ULL,0x1ffffe00ULL,0x3c000e00ULL,0x38001f00ULL,0x7c001f80ULL,0xfc003f80ULL,0xfe007fc0ULL,0x1ff007fc0ULL,0x1ff00ffe0ULL,0x3ff80ffe0ULL,0x7ff81fff0ULL,0x7ffc1fff0ULL,0x7ffc3fff8ULL,0xfffe3fffcULL,0x1ffff7fffcULL,0x1ffffffffeULL,0x3ffffffffeULL,0x3ffffffff0ULL,0x3fffc00000ULL,0x0ULL,0x0ULL,0x0ULL},
    {0x0ULL,0x0ULL,0x20000ULL,0x70000ULL,0x1e0000ULL,0x3e0000ULL,0x3e0000ULL,0x3c7e0000ULL,0x7e7f0000ULL,0x1fe7f0000ULL,0x1ff3fe000ULL,0xfe3ff000ULL,0x1fc7ff800ULL,0x3f8fffc00ULL,0xff1ffce00ULL,0xfc3ff0700ULL,0x1f87ff0780ULL,0x1f8fff8fc0ULL,0x3f8fbfffe0ULL,0x3f1fbffff0ULL,0x71f3ffff8ULL,0xf3f1ffffcULL,0xe3f9ffffeULL,0x1e3f8ffffeULL,0x1c3f87fffcULL,0x1c7f83c7fcULL,0x1c7fc003f8ULL,0x187fe001f0ULL,0x18fff00000ULL,0xfff80000ULL,0xfffc0000ULL,0xfffe0000ULL,0xffff0000ULL,0xffff0000ULL,0x7fff8000ULL,0x3fff8000ULL,0x7f80000ULL,0x0ULL,0x0ULL,0x0ULL},
    {0x0ULL,0x0ULL,0x3c0ULL,0x3f80ff0ULL,0x1ff81ff8ULL,0x7ff03ff8ULL,0xffe07ffcULL,0x1ffe0fffeULL,0x3ffc3fffeULL,0x7ff87fffeULL,0x7ff8ffffeULL,0xfff0ffffeULL,0xfff1ffffeULL,0xffe1ffffeULL,0x1ffe3ffffeULL,0x18fc7ffff8ULL,0x38007fffe0ULL,0x38007ff800ULL,0x3860000000ULL,0x38f8000000ULL,0x3c7f0001c0ULL,0x3c7fffe7e0ULL,0x3c7fffc3e0ULL,0x3c7fff83e0ULL,0x3c7fff83e0ULL,0x3c3fff83e0ULL,0x3c3fffc7f0ULL,0x3e0ffffff0ULL,0x3e07fffff8ULL,0x3f007ffff8ULL,0x3f807ffff8ULL,0x1fc07fff00ULL,0xfff7ffe00ULL,0xfff3ffe00ULL,0x7fe3ffc00ULL,0x7fc3ffc00ULL,0x3fc0ff800ULL,0x1c0007800ULL,0x0ULL,0x0ULL},
    {0x0ULL,0x180000ULL,0x180000ULL,0x180000ULL,0x3c0000ULL,0xc0780000ULL,0xf8f80400ULL,0x7cf80c00ULL,0x3c003c00ULL,0x79f1f800ULL,0x37fdf800ULL,0x7fcf020ULL,0xffec070ULL,0x1ffe00f0ULL,0x7dfff03f0ULL,0xfdfff07f0ULL,0x1f9fff0ff8ULL,0x78ffe1ff8ULL,0x8ffc3ff8ULL,0xffc7ff8ULL,0x23f8fff8ULL,0x70c3f7f8ULL,0xf807f7f8ULL,0x1fc0ff3f8ULL,0x3f81ff3f0ULL,0x3807fe3f0ULL,0x201ffe3f0ULL,0x3ffc3e0ULL,0xfff87e0ULL,0x1ffc07c0ULL,0x7fe00fc0ULL,0x1fff03f80ULL,0x1ffffff00ULL,0xfffffc00ULL,0x7ffff800ULL,0x1fffe000ULL,0x7ff8000ULL,0x7c0000ULL,0x0ULL,0x0ULL},
    {0x0ULL,0x0ULL,0x3f8000001eULL,0x3e0000000eULL,0x3c003e0006ULL,0x38003e0002ULL,0x30003e0000ULL,0x20001c0000ULL,0x3e0000ULL,0x7f0018ULL,0x800f78078ULL,0xf01fbe1f8ULL,0xfc3dcf7f8ULL,0xfffbefff8ULL,0xfff7f7ff8ULL,0xffe773ff0ULL,0xee0e38000ULL,0xe31000ULL,0xe777f00ULL,0x7f3e7f00ULL,0x7fbcfe00ULL,0x379de0e0ULL,0x303c3e0f8ULL,0xf07e7f07cULL,0x1f07f7f03cULL,0x1e06ff001cULL,0x18007f0c00ULL,0x10307e0e00ULL,0x703c0f00ULL,0xf03e0780ULL,0xe07f07c0ULL,0x1e0ff03c0ULL,0x3c0ff8380ULL,0x1c1ff8100ULL,0x81ff8000ULL,0x1ff8006ULL,0x2001e0000eULL,0x300000001eULL,0x0ULL,0x0ULL},
    {0x0ULL,0x0ULL,0x0ULL,0xffe000ULL,0xfffff00ULL,0x1fffffe0ULL,0x3ff0ULL,0x7c0007f8ULL,0x7f07f83fcULL,0x1fc1ffc1feULL,0x3f87f181feULL,0x3f0fe00ffeULL,0x3f0ffffffcULL,0x1f07fffff8ULL,0x1f83fffff8ULL,0x1f81ffff80ULL,0xfe00ff800ULL,0xff8000000ULL,0x3fff007c0ULL,0xffffffe0ULL,0x3fffffc0ULL,0xfffff80ULL,0x3ffff80ULL,0x1000fff00ULL,0x1f0000000ULL,0xfff80000ULL,0x7ffffe00ULL,0x3ffffe00ULL,0x1ffffc00ULL,0x3fffc00ULL,0x7800ULL,0xf800ULL,0xff800ULL,0xffc00ULL,0x7ff00ULL,0x1ff00ULL,0x0ULL,0x0ULL,0x0ULL,0x0ULL}
};
        for(int k=0;k<6;k++){
            const int id=k==1?31:22+k;const float l=24+(k%3)*348.f,r=l+336.f,t=339+(k/3)*99.f,xx=l+51,yy=t+44;
            rect(l,t,r,t+88,col(255,255,255,13),13);if(focus[id].unit()>0.001f)rect(l,t,r,t+88,col(64,142,255,int(35*focus[id].unit())),13);if(selected==id)outline(l,t,r,t+88,blue,13);
            dot(xx,yy,31,col(9,15,28,220));
            // Horizontal runs avoid hundreds of separate per-pixel primitives.
            for(int j=0;j<40;j++){auto bits=k==1?bgh29_scarecrow_icon[j]:bgh28_song_icons[k][j];for(int i=0;i<40;){if(!(bits&(1ULL<<i))){++i;continue;}int first=i;while(i<40&&(bits&(1ULL<<i)))++i;rect(xx-24+first*1.2f,yy-24+j*1.2f,xx-24+i*1.2f,yy-24+(j+1)*1.2f,white,0);}}
            txt(c.f.strong,18,l+94,t+35,white,de?songs_de[k]:songs_en[k]);
            txt(c.f.body,12,l+94,t+57,soft,tr("X: Spielen","X: Play"));
        }
        // Footer shortcuts: no rectangular tiles, visible labels.
        const float ex=panel-65,ey=550;const bool horse=selected==23;
        if(horse)dot(ex,ey,24,col(64,142,255,65));
        for(int j=0;j<40;j++){auto bits=bgh28_song_icons[1][j];for(int i=0;i<40;){if(!(bits&(1ULL<<i))){++i;continue;}int first=i;while(i<40&&(bits&(1ULL<<i)))++i;rect(ex-16+first*.8f,ey-16+j*.8f,ex-16+i*.8f,ey-16+(j+1)*.8f,horse?blue:white,0);}}
        centre(c.f.strong,13,ex,581,horse?blue:white,"Epona");
        const float sx=65,sy=550;const bool shop_focus=selected==30;
        if(shop_focus)dot(sx,sy,24,col(64,142,255,65));
        const ImU32 sc=shop_focus?blue:white;
        outline(sx-13,sy-7,sx+13,sy+13,sc,3);
        line(sx-6,sy-7,sx-6,sy-12,sc,2);line(sx-6,sy-12,sx+6,sy-12,sc,2);line(sx+6,sy-12,sx+6,sy-7,sc,2);
        centre(c.f.strong,13,sx,581,sc,"Shop");
    }
    auto footer_text=[&](ImFont* f,float px,float yy,ImU32 cc,const char* t){if(home){float actual=px;while(actual>10&&f->CalcTextSizeA(actual*s,FLT_MAX,0,t).x>(panel-200)*s)actual-=1;centre(f,actual,panel/2,yy,cc,t);}else txt(f,px,26,yy,cc,t);};
    footer_text(c.f.strong,14,time?315:travel?468:550,white,time?tr("D-Pad: Auswahl    X: Setzen    Kreis: Zurück","D-pad: Select    X: Set    Circle: Back"):travel?tr("D-Pad: Ziel / Seite    X: Reisen    Kreis: Zurück","D-pad: Destination / Page    X: Travel    Circle: Back"):bgh23_editing()?tr("Links / Rechts: Wert     X / Kreis: Fertig","Left / Right: Value     X / Circle: Done"):category?tr("D-Pad: Auswahl    X: Aktion / Wert    Kreis: Zurück","D-pad: Select    X: Action / Value    Circle: Back"):tr("D-Pad: Auswahl    X: Aktion    Kreis / L3+R3: Schließen","D-pad: Select    X: Action    Circle / L3+R3: Close"));
    char footer[160];
    if(time)snprintf(footer,sizeof footer,"%s",tr("Nur in normalem Spiel verwenden.","Use during normal gameplay only."));
    else if(travel)snprintf(footer,sizeof footer,tr("Seite %d/5 | Erst speichern! Story-Grenzen beachten.","Page %d/5 | Save first! Respect story limits."),start/7+1);
    else {const int r=bgh23_result();const char* msg=r==16?tr("Shop-Anfrage vorgemerkt","Shop request queued"):r==17?tr("Gegenstand erhalten – Inventar prüfen","Item received – check inventory"):r==18?tr("Gegenstand bereits vorhanden","Item already owned"):r==-12?tr("Shop-Anfrage nicht möglich","Shop request unavailable"):r==-13?tr("Shop: Menge nicht bestätigt – Inventar prüfen","Shop: quantity not confirmed – check inventory"):r==-11?tr("Vogelscheuchenlied: bgh_scarecrow.txt fehlt / ungültig","Scarecrow song: bgh_scarecrow.txt missing / invalid"):r==15?tr("Melodie-Eingabe gesendet – Wirkung prüfen","Song input sent – check effect"):r==-10?tr("Melodie abgebrochen / nicht bereit","Song canceled / not ready"):r==14?tr("Tageszeit angefragt – Ergebnis prüfen","Time request sent – check result"):r==-9?tr("Tageszeit-Anfrage abgelehnt","Time request refused"):r==2?tr("Reiseanfrage angenommen","Travel request accepted"):r==-1?tr("Reiseanfrage abgelehnt","Travel request refused"):r==3?tr("Geldbörsen-Anfrage gesendet","Wallet request sent"):r==4?tr("Geldbörse vorhanden","Wallet already unlocked"):r==-2?tr("Geldbörsen-Anfrage nicht möglich","Wallet request unavailable"):r==8?tr("Alterswechsel angefragt","Age switch requested"):r==9?tr("Alterswechsel angenommen – Ankunft prüfen","Age switch accepted – check arrival"):r==-6?tr("Alterswechsel abgelehnt","Age switch refused"):r==-7?tr("Alterswechsel unklar – Spielstand neu laden","Age switch uncertain – reload save"):r==10?tr("Easy Mode an – Schaden 2x, Inventar vorgemerkt","Easy Mode on – damage 2x, inventory queued"):r==11?tr("Easy Mode aus – Inventar bleibt erhalten","Easy Mode off – inventory retained"):r==12?tr("100 Skulltula-Symbole vorhanden","100 Gold Skulltula Tokens already held"):r==13?tr("Skulltula-Anfrage gesendet – Bestand prüfen","Skulltula request sent – check inventory"):r==-8?tr("Skulltula-Anfrage nicht möglich","Skulltula request unavailable"):page==3?tr("Flug: linker Stick, R2 hoch, L2 runter (experimentell)","Fly: left stick, R2 up, L2 down (experimental)"):tr("Alle Funktionen in einer Übersicht","All functions at a glance");snprintf(footer,sizeof footer,"%s",msg);}
    if(page==3 && selected==29)snprintf(footer,sizeof footer,"%s",tr("Linker Stick: bewegen | R2: hoch | L2: runter (Test)","Left stick: move | R2: up | L2: down (test)"));
    if(home && (selected==17 || selected==18))snprintf(footer,sizeof footer,"%s",bgh26_language_error()?tr("Sprache aktiv – Speichern fehlgeschlagen","Language active – saving failed"):tr("X: Sprache auswählen | Auswahl wird gespeichert","X: Select language | Choice is saved"));
    footer_text(c.f.body,13,time?343:travel?494:576,muted,footer);
}
#else
static bool bgh_overlay_visible(){return false;}
static void bgh_overlay_input(uint32_t,bool){}
static void bgh_overlay_draw(ui::Ctx&){}
#endif
