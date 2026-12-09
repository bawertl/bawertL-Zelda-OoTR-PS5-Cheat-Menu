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
static void bgh_overlay_draw(ui::Ctx& c) {
    static BghSpring material, switches[20], focus[20];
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
    const bool travel=page!=0;
    const int choice=std::max(0,std::min(time?3:30,bgh23_destination()));
    const int start=travel&&!time?(choice/7)*7:0;
    const int rows=time?4:travel?std::min(7,31-start):14;
    const int local=travel?choice-start:selected;
    static int prevPage=-1, prevTravel=-1;
    const bool pageChanged=prevPage!=start||prevTravel!=page;
    prevPage=start;prevTravel=page;
    int values[20]={}, active=0;
    for(int i=0;i<9;i++)if(bgh_menu_value(i))++active;
    if(bgh_menu_value(12))++active;
    if(bgh_menu_value(13)>1)++active;
    if(bgh_menu_value(14))++active;
    for(int i=0;i<20;i++)values[i]=travel?0:bgh_menu_value(i);
    if(fresh) material.snap(0);
    if(fresh||pageChanged)for(int i=0;i<20;i++){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
    if(reduced) material.snap(open?1.f:0.f); else material.step(open?1.f:0.f,dt,0.30f);
    const float a=material.unit();
    if(!open && a<0.003f) { material.snap(0); last=0; bgh_material_fade.store(false,std::memory_order_relaxed); return; }
    for(int i=0;i<20;i++) {
        if(reduced){switches[i].snap(values[i]?1.f:0.f);focus[i].snap(i==local?1.f:0.f);}
        else {switches[i].step(values[i]?1.f:0.f,dt,0.30f);focus[i].step(i==local?1.f:0.f,dt,0.30f);}
    }
    const float panel=travel?680.f:1080.f;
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
    txt(c.f.body,14,26,57,soft,"V0.2.7-dev1  |  PS5");
    const bool de=bgh26_language()!=0;
    auto tr=[&](const char* german,const char* english){return de?german:english;};
    char count[32];if(time)snprintf(count,sizeof count,tr("Tageszeit","Time Control"));else if(travel)snprintf(count,sizeof count,tr("Ziel %d/31","Destination %d/31"),choice+1);else snprintf(count,sizeof count,tr("%d / 12 aktiv","%d / 12 active"),active);
    const float counter_right=travel?panel-25:panel-215;
    rect(counter_right-132,19,counter_right,49,col(255,255,255,15),15);
    centre(c.f.strong,14,counter_right-66,34,active?green:soft,count);
    if(!travel){
        centre(c.f.body,12,panel-112,12,soft,tr("Sprache / Language","Language / Sprache"));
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
    static const char* names_de[]={"Unendlich Rubine","Super Jump","Unendlich Leben","Unendlich Magie","Kein Fallschaden","Unendlich Tauchen","Erhöhte Tauchtiefe (20)","Unendlich Bomben","Unendlich Pfeile","Maximale Geldbörse","Teleportation","Alter wechseln","One Hit Kill","Schadensmultiplikator","Unendlich Steinschleuder-Munition","100 Skulltula-Symbole","Easy Mode"};
    static const char* names_en[]={"Infinite Rupees","Super Jump","Infinite Health","Infinite Magic","No Fall Damage","Infinite Diving","Increased Dive Depth (20)","Infinite Bombs","Infinite Arrows","Maximum Wallet","Teleportation","Switch Age","One Hit Kill","Damage Multiplier","Infinite Slingshot Ammo","100 Gold Skulltula Tokens","Easy Mode"};
    static const char* destinations_de[]={"Kokiri-Wald","Hyrule-Ebene","Kakariko","Marktplatz","Schloss Hyrule / Ganon","Verlorene Wälder","Heilige Lichtung","Hylia-See","Friedhof","Todesberg-Pfad","Todesberg-Krater","Goronia","Zora-Fluss","Zoras Reich","Zoras Quelle","Gerudo-Tal","Gerudo-Festung","Gespensterwüste","Wüstenkoloss","Deku-Baum","Dodongos Höhle","Jabu-Jabus Bauch","Waldtempel","Feuertempel","Wassertempel","Schattentempel","Geistertempel","Grund des Brunnens","Eishöhle","Gerudo-Trainingsarena","Ganons Schloss"};
    static const char* destinations_en[]={"Kokiri Forest","Hyrule Field","Kakariko Village","Market","Hyrule Castle / Ganon","Lost Woods","Sacred Forest Meadow","Lake Hylia","Graveyard","Death Mountain Trail","Death Mountain Crater","Goron City","Zora River","Zora's Domain","Zora's Fountain","Gerudo Valley","Gerudo Fortress","Haunted Wasteland","Desert Colossus","Deku Tree","Dodongo's Cavern","Jabu-Jabu's Belly","Forest Temple","Fire Temple","Water Temple","Shadow Temple","Spirit Temple","Bottom of the Well","Ice Cavern","Gerudo Training Ground","Ganon's Castle"};
    const auto names=de?names_de:names_en;
    const auto destinations=de?destinations_de:destinations_en;
    if(travel) rect(18,82,662,time?293:446,col(8,10,14,92),16);
    else {
        txt(c.f.strong,13,28,84,muted,tr("SPIELER","PLAYER"));
        txt(c.f.strong,13,552,84,muted,tr("AUSRÜSTUNG & KAMPF","EQUIPMENT & COMBAT"));
    }
    static const char* time_de[]={"Morgen 06:00","Mittag 12:00","Abend 18:00","Mitternacht 00:00"};
    static const char* time_en[]={"Morning 06:00","Noon 12:00","Evening 18:00","Midnight 00:00"};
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
        txt(sel?c.f.strong:c.f.body,index==14&&!travel?15:19,left+22,mid,white,time?(de?time_de[index]:time_en[index]):travel?destinations[index]:names[index]);
        if(travel || (index==9 || index==15)) {
            rect(right-165,row+7,right-12,row+37,col(255,255,255,20),15);
            centre(c.f.strong,15,right-88.5f,mid,sel?blue:soft,time?tr("Setzen","Set"):travel?tr("Reisen","Travel"):index==15?tr("Auffüllen","Fill"):(de?"Freischalten":"Unlock"));
        } else if(index==1 || index==13) {
            const bool edit=bgh23_editing()==index && sel;
            rect(right-165,row+7,right-12,row+37,col(edit?64:255,edit?142:255,255,edit?75:20),15);
            if(edit){centre(c.f.strong,19,right-148,mid,blue,"<");centre(c.f.strong,19,right-29,mid,blue,">");}
            char val[16];if(on||index==13)snprintf(val,sizeof val,"%dx",values[slot]);else snprintf(val,sizeof val,"%s",tr("AUS","OFF"));
            centre(c.f.strong,16,right-88.5f,mid,on?green:soft,val);
        } else {
            ui::text_mid_right(c,c.f.strong,15*s,x+(right-91)*s,y+mid*s,on?green:soft,on?tr("AN","ON"):tr("AUS","OFF"));
            const float p=switches[slot].unit();
            rect(right-76,row+7,right-16,row+37,col(int(75-29*p),int(82+116*p),int(96+23*p)),15);
            c.d->AddCircleFilled(ImVec2(x+(right-61+30*p)*s,y+mid*s),12*s,white);
        }
    }
    if(!travel){
        rect(24,449,panel-24,450,col(255,255,255,28),0);
        txt(c.f.strong,12,28,463,muted,tr("SCHNELLAKTIONEN","QUICK ACTIONS"));
        const int ids[]={16,11,19,10};const char* labels[]={"Easy Mode",tr("Alter wechseln","Switch Age"),tr("Tageszeit","Time Control"),"Teleportation"};
        for(int k=0;k<4;k++){
            const int id=ids[k];const float l=24+k*262.f,r=l+246.f;const bool sel=selected==id;
            const bool easy=k==0&&values[16];const float f=focus[id].unit();
            rect(l,477,r,531,easy?col(40,112,75,150):col(255,255,255,16),12);
            if(f>0.001f)rect(l,477,r,531,col(64,142,255,int(35*f)),12);
            if(sel)outline(l,477,r,531,col(117,180,255,205),12);
            txt(c.f.strong,18,l+15,494,white,labels[k]);
            txt(c.f.body,13,l+15,516,easy?green:soft,k==0?(easy?tr("AN – X: Ausschalten","ON – X: Disable"):tr("AUS – X: Aktivieren","OFF – X: Enable")):k==1?tr("Kind / Erwachsen","Child / Adult"):k==2?tr("4 Tageszeiten","4 times of day"):tr("31 Reiseziele","31 destinations"));
        }
    }
    txt(c.f.strong,14,26,time?315:travel?468:550,white,time?tr("D-Pad: Auswahl    X: Setzen    Kreis: Zurück","D-pad: Select    X: Set    Circle: Back"):travel?tr("D-Pad: Ziel / Seite    X: Reisen    Kreis: Zurück","D-pad: Destination / Page    X: Travel    Circle: Back"):bgh23_editing()?tr("Links / Rechts: Wert     X / Kreis: Fertig","Left / Right: Value     X / Circle: Done"):tr("D-Pad: Auswahl    X: Aktion / Wert    Kreis / L3+R3: Schliessen","D-pad: Select    X: Action / Value    Circle / L3+R3: Close"));
    char footer[160];
    if(time)snprintf(footer,sizeof footer,"%s",tr("Nur in normalem Spiel verwenden.","Use during normal gameplay only."));
    else if(travel)snprintf(footer,sizeof footer,tr("Seite %d/5 | Erst speichern! Story-Grenzen beachten.","Page %d/5 | Save first! Respect story limits."),start/7+1);
    else {const int r=bgh23_result();const char* msg=r==14?tr("Tageszeit angefragt – Ergebnis prüfen","Time request sent – check result"):r==-9?tr("Tageszeit-Anfrage abgelehnt","Time request refused"):r==2?tr("Reiseanfrage angenommen","Travel request accepted"):r==-1?tr("Reiseanfrage abgelehnt","Travel request refused"):r==3?tr("Geldbörsen-Anfrage gesendet","Wallet request sent"):r==4?tr("Geldbörse vorhanden","Wallet already unlocked"):r==-2?tr("Geldbörsen-Anfrage nicht möglich","Wallet request unavailable"):r==8?tr("Alterswechsel angefragt","Age switch requested"):r==9?tr("Alterswechsel angenommen – Ankunft prüfen","Age switch accepted – check arrival"):r==-6?tr("Alterswechsel abgelehnt","Age switch refused"):r==-7?tr("Alterswechsel unklar – Spielstand neu laden","Age switch uncertain – reload save"):r==10?tr("Easy Mode an – Schaden 2x, Inventar vorgemerkt","Easy Mode on – damage 2x, inventory queued"):r==11?tr("Easy Mode aus – Inventar bleibt erhalten","Easy Mode off – inventory retained"):r==12?tr("100 Skulltula-Symbole vorhanden","100 Gold Skulltula Tokens already held"):r==13?tr("Skulltula-Anfrage gesendet – Bestand prüfen","Skulltula request sent – check inventory"):r==-8?tr("Skulltula-Anfrage nicht möglich","Skulltula request unavailable"):tr("Alle Funktionen in einer Übersicht","All functions at a glance");snprintf(footer,sizeof footer,"%s",msg);}
    if(!travel && (selected==17 || selected==18))snprintf(footer,sizeof footer,"%s",bgh26_language_error()?tr("Sprache aktiv – Speichern fehlgeschlagen","Language active – saving failed"):tr("X: Sprache auswählen | Auswahl wird gespeichert","X: Select language | Choice is saved"));
    txt(c.f.body,13,26,time?343:travel?494:576,muted,footer);
}
#else
static bool bgh_overlay_visible(){return false;}
static void bgh_overlay_input(uint32_t,bool){}
static void bgh_overlay_draw(ui::Ctx&){}
#endif
