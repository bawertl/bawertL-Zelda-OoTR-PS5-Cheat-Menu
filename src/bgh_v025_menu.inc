/* SPDX-License-Identifier: GPL-3.0-only */
/* Native menu, no additional GPU pass or font asset. */
#if defined(__PROSPERO__)
extern "C" int bgh_menu_visible(void);
extern "C" int bgh_menu_value(int);
extern "C" int bgh_menu_selection(void);
extern "C" int bgh23_page(void);
extern "C" int bgh23_editing(void);
extern "C" int bgh23_destination(void);
extern "C" int bgh23_result(void);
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
static void bgh_overlay_draw(ui::Ctx& c) {
    static BghSpring material, switches[17], focus[17];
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
    const bool travel=bgh23_page()!=0;
    const int choice=bgh23_destination();
    const int start=travel?(choice/7)*7:0;
    const int rows=travel?std::min(7,31-start):14;
    const int local=travel?choice-start:selected;
    static int prevPage=-1, prevTravel=-1;
    const bool pageChanged=prevPage!=start||prevTravel!=(int)travel;
    prevPage=start;prevTravel=travel;
    int values[17]={}, active=0;
    for(int i=0;i<9;i++)if(bgh_menu_value(i))++active;
    if(bgh_menu_value(12))++active;
    if(bgh_menu_value(13)>1)++active;
    if(bgh_menu_value(14))++active;
    for(int i=0;i<17;i++)values[i]=travel?0:bgh_menu_value(i);
    if(fresh) material.snap(0);
    if(fresh||pageChanged)for(int i=0;i<17;i++){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
    if(reduced) material.snap(open?1.f:0.f); else material.step(open?1.f:0.f,dt,0.30f);
    const float a=material.unit();
    if(!open && a<0.003f) { material.snap(0); last=0; bgh_material_fade.store(false,std::memory_order_relaxed); return; }
    for(int i=0;i<17;i++) {
        if(reduced){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
        else {switches[i].step(values[i]?1.f:0.f,dt,0.30f);focus[i].step(i==local?1.f:0.f,dt,0.30f);}
    }
    const float panel=travel?680.f:1080.f;
    const float ph=travel?522.f:604.f;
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
        ui::text_mid(c,f,px*s,x+l*s,y+t*s,color,text);
    };
    auto centre=[&](ImFont* f,float px,float l,float t,ImU32 color,const char* text){
        ui::text_mid_centre(c,f,px*s,x+l*s,y+t*s,color,text);
    };
    const ImU32 white=col(248,249,252), soft=col(196,204,217), muted=col(166,177,194), green=col(102,231,157), blue=col(119,185,255);
    // Dark translucent material, subtle depth and a light-catching edge.
    // The game remains visible; no scrim or background blur render pass.
    rect(-7,1,panel+7,ph+11,col(0,0,0,35),30);
    rect(-3,4,panel+3,ph+7,col(0,0,0,55),28);
    rect(0,0,panel,ph,col(22,25,32,243),24);
    outline(0,0,panel,ph,col(255,255,255,46),24);
    txt(c.f.strong,24,26,32,white,"bawertL Zelda OoTR Cheat Menu");
    txt(c.f.body,14,26,57,soft,"V0.2.5  |  PS5");
    char count[32];if(travel)snprintf(count,sizeof count,"Ziel %d/31",choice+1);else snprintf(count,sizeof count,"%d / 12 aktiv",active);
    rect(panel-138,19,panel-25,49,col(255,255,255,15),15);
    centre(c.f.strong,14,panel-81.5f,34,active?green:soft,count);
    static const char* names[]={"Unendlich Rubine","Super Jump","Unendlich Leben","Unendlich Magie","Kein Fallschaden","Unendlich Tauchen","Erhöhte Tauchtiefe (20)","Unendlich Bomben","Unendlich Pfeile","Maximale Geldbörse","Teleportation","Alter wechseln","One Hit Kill","Schadensmultiplikator","Unendlich Steinschleuder-Munition","100 Skulltula-Symbole","Easy Mode"};
    static const char* destinations[]={"Kokiri-Wald","Hyrule-Ebene","Kakariko","Marktplatz","Schloss Hyrule / Ganon","Verlorene Wälder","Heilige Lichtung","Hylia-See","Friedhof","Todesberg-Pfad","Todesberg-Krater","Goronia","Zora-Fluss","Zoras Reich","Zoras Quelle","Gerudo-Tal","Gerudo-Festung","Gespensterwüste","Wüstenkoloss","Deku-Baum","Dodongos Höhle","Jabu-Jabus Bauch","Waldtempel","Feuertempel","Wassertempel","Schattentempel","Geistertempel","Grund des Brunnens","Eishöhle","Gerudo-Trainingsarena","Ganons Schloss"};
    if(travel) rect(18,82,662,446,col(8,10,14,92),16);
    else {
        txt(c.f.strong,13,28,84,muted,"SPIELER");
        txt(c.f.strong,13,552,84,muted,"AUSRÜSTUNG & KAMPF");
    }
    static const int order[]={2,0,3,4,5,6,1,7,8,14,9,15,12,13};
    for(int i=0;i<rows;i++) {
        const int index=travel?start+i:order[i];
        const float left=travel?23.f:i<7?24.f:550.f;
        const float right=travel?657.f:left+506.f;
        const float row=travel?87+i*51:99+(i%7)*49;
        const float mid=row+22;
        const int slot=travel?i:index;
        const bool sel=slot==local,on=index==13?values[slot]>1:values[slot]!=0;
        const float f=focus[slot].unit();
        if(!travel)rect(left,row,right,row+44,col(255,255,255,13),11);
        if(f>0.001f)rect(left,row,right,row+44,col(64,142,255,int(35*f)),11);
        if(sel){outline(left,row,right,row+44,col(117,180,255,205),11);rect(left+6,row+12,left+10,row+32,blue,2);}
        if(travel&&i<rows-1)rect(43,row+49,637,row+50,col(255,255,255,15),0);
        txt(sel?c.f.strong:c.f.body,index==14&&!travel?15:19,left+22,mid,white,travel?destinations[index]:names[index]);
        if(travel || (index==9 || index==15)) {
            rect(right-165,row+7,right-12,row+37,col(255,255,255,20),15);
            centre(c.f.strong,15,right-88.5f,mid,sel?blue:soft,travel?"Reisen":index==15?"Auffüllen":"Freischalten");
        } else if(index==1 || index==13) {
            const bool edit=bgh23_editing()==index && sel;
            rect(right-165,row+7,right-12,row+37,col(edit?64:255,edit?142:255,255,edit?75:20),15);
            if(edit){centre(c.f.strong,19,right-148,mid,blue,"<");centre(c.f.strong,19,right-29,mid,blue,">");}
            char val[16];if(on||index==13)snprintf(val,sizeof val,"%dx",values[slot]);else snprintf(val,sizeof val,"AUS");
            centre(c.f.strong,16,right-88.5f,mid,on?green:soft,val);
        } else {
            ui::text_mid_right(c,c.f.strong,15*s,x+(right-91)*s,y+mid*s,on?green:soft,on?"AN":"AUS");
            const float p=switches[slot].unit();
            rect(right-76,row+7,right-16,row+37,col(int(75-29*p),int(82+116*p),int(96+23*p)),15);
            c.d->AddCircleFilled(ImVec2(x+(right-61+30*p)*s,y+mid*s),12*s,white);
        }
    }
    if(!travel){
        rect(24,449,panel-24,450,col(255,255,255,28),0);
        txt(c.f.strong,12,28,463,muted,"SCHNELLAKTIONEN");
        const int ids[]={16,11,10};const char* labels[]={"Easy Mode","Alter wechseln","Teleportation"};
        for(int k=0;k<3;k++){
            const int id=ids[k];const float l=24+k*350.f,r=l+332.f;const bool sel=selected==id;
            const bool easy=k==0&&values[16];const float f=focus[id].unit();
            rect(l,477,r,531,easy?col(40,112,75,150):col(255,255,255,16),12);
            if(f>0.001f)rect(l,477,r,531,col(64,142,255,int(35*f)),12);
            if(sel)outline(l,477,r,531,col(117,180,255,205),12);
            txt(c.f.strong,18,l+15,494,white,labels[k]);
            txt(c.f.body,13,l+15,516,easy?green:soft,k==0?(easy?"AN – X: Ausschalten":"AUS – X: Aktivieren"):k==1?"Kind / Erwachsen":"31 Reiseziele");
        }
    }
    txt(c.f.strong,14,26,travel?468:550,white,travel?"D-Pad: Ziel / Seite    X: Reisen    Kreis: Zurück":bgh23_editing()?"Links / Rechts: Wert     X / Kreis: Fertig":"D-Pad: Auswahl    X: Aktion / Wert    Kreis / L3+R3: Schliessen");
    char footer[160];
    if(travel)snprintf(footer,sizeof footer,"Seite %d/5 | Erst speichern! Story-Grenzen beachten.",start/7+1);
    else {const int r=bgh23_result();const char* msg=r==2?"Reiseanfrage angenommen":r==-1?"Reiseanfrage abgelehnt":r==3?"Geldbörsen-Anfrage gesendet":r==4?"Geldbörse vorhanden":r==-2?"Geldbörsen-Anfrage nicht möglich":r==8?"Alterswechsel angefragt":r==9?"Alterswechsel angenommen – Ankunft prüfen":r==-6?"Alterswechsel abgelehnt":r==-7?"Alterswechsel unklar – Spielstand neu laden":r==10?"Easy Mode an – Inventar-Anfragen vorgemerkt":r==11?"Easy Mode aus – Inventar bleibt erhalten":r==12?"100 Skulltula-Symbole vorhanden":r==13?"Skulltula-Anfrage gesendet – Bestand prüfen":r==-8?"Skulltula-Anfrage nicht möglich":"Alle Funktionen in einer Übersicht";snprintf(footer,sizeof footer,"%s",msg);}
    txt(c.f.body,13,26,travel?494:576,muted,footer);
}
#else
static bool bgh_overlay_visible(){return false;}
static void bgh_overlay_input(uint32_t,bool){}
static void bgh_overlay_draw(ui::Ctx&){}
#endif
