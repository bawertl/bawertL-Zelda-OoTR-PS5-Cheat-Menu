#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate real in-game preview textures; no game code or fonts distributed."""
from pathlib import Path
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import argparse,json,math
ROOT=Path(__file__).parent
CAT=json.loads((ROOT/'menu_catalog.json').read_text())
DE={'Player': 'Spieler', 'Player abilities': 'Spielerfähigkeiten', 'Equipment & Combat': 'Ausrüstung & Kampf', 'Inventory and combat': 'Inventar und Kampf', 'Time Control': 'Zeitsteuerung', '4 times of day': '4 Tageszeiten', 'Switch Age': 'Alterswechsel', 'Child / Adult': 'Kind / Erwachsener', 'Easy Mode': 'Easy Mode', 'Preset': 'Voreinstellung', 'Teleportation': 'Teleportation', '31 destinations': '31 Ziele', 'Ocarina Songs': 'Okarina-Lieder', 'One-Push-Ocarina / Epona': 'Direktauswahl im Untermenü', 'Shop': 'Shop', '19 items': '19 Gegenstände', 'Infinite Health': 'Unendlich Leben', 'Infinite Magic': 'Unendlich Magie', 'No Fall Damage': 'Kein Fallschaden', 'Infinite Diving': 'Unendlich tauchen', 'Increased Dive Depth (20)': 'Erhöhte Tauchtiefe (20)', 'Super Jump': 'Supersprung', 'Super Speed': 'Supertempo', 'Noclip & Fly Mode': 'Noclip & Flugmodus', 'Infinite Rupees': 'Unendlich Rubine', 'Infinite Bombs': 'Unendlich Bomben', 'Infinite Arrows': 'Unendlich Pfeile', 'Infinite Slingshot Ammo': 'Unendlich Schleudermunition', 'Maximum Wallet': 'Maximaler Geldbeutel', '100 Gold Skulltula Tokens': '100 goldene Skulltula-Symbole', 'One Hit Kill': 'Ein-Treffer-Kill', 'Damage Multiplier': 'Schadensmultiplikator', 'Morning 06:00': 'Morgen 06:00', 'Noon 12:00': 'Mittag 12:00', 'Evening 18:00': 'Abend 18:00', 'Midnight 00:00': 'Mitternacht 00:00', 'Switch Age (Child / Adult)': 'Alter wechseln (Kind / Erwachsener)', 'Easy Mode preset': 'Easy Mode – Voreinstellung', 'Kokiri Forest': 'Kokiri-Wald', 'Hyrule Field': 'Hylianische Steppe', 'Kakariko Village': 'Kakariko', 'Market': 'Marktplatz', 'Hyrule Castle / Ganon': 'Schloss Hyrule / Ganon', 'Lost Woods': 'Verlorene Wälder', 'Sacred Forest Meadow': 'Heilige Lichtung', 'Lake Hylia': 'Hylia-See', 'Graveyard': 'Friedhof', 'Death Mountain Trail': 'Todesberg-Pfad', 'Death Mountain Crater': 'Todesberg-Krater', 'Goron City': 'Goronia', 'Zora River': 'Zora-Fluss', "Zora's Domain": 'Zoras Reich', "Zora's Fountain": 'Zoras Quelle', 'Gerudo Valley': 'Gerudotal', 'Gerudo Fortress': 'Gerudo-Festung', 'Haunted Wasteland': 'Gespensterwüste', 'Desert Colossus': 'Wüstenkoloss', 'Deku Tree': 'Deku-Baum', "Dodongo's Cavern": 'Dodongos Höhle', "Jabu-Jabu's Belly": 'Jabu-Jabus Bauch', 'Forest Temple': 'Waldtempel', 'Fire Temple': 'Feuertempel', 'Water Temple': 'Wassertempel', 'Shadow Temple': 'Schattentempel', 'Spirit Temple': 'Geistertempel', 'Bottom of the Well': 'Brunnen', 'Ice Cavern': 'Eishöhle', 'Gerudo Training Ground': 'Gerudo-Trainingsarena', "Ganon's Castle": 'Ganons Schloss', "Zelda's Lullaby": 'Zeldas Wiegenlied', "Scarecrow's Song": 'Vogelscheuchenlied', "Saria's Song": 'Sarias Lied', "Sun's Song": 'Hymne der Sonne', 'Song of Time': 'Hymne der Zeit', 'Song of Storms': 'Hymne des Sturms', "Epona's Song": 'Eponas Lied', 'Deku Shield': 'Deku-Schild', 'Hylian Shield': 'Hylia-Schild', 'Mirror Shield': 'Spiegelschild', 'Goron Tunic': 'Goronen-Rüstung', 'Zora Tunic': 'Zora-Rüstung', 'Iron Boots': 'Eisenstiefel', 'Hover Boots': 'Gleitstiefel', 'Deku Sticks': 'Deku-Stäbe', 'Deku Nuts': 'Deku-Nüsse', 'Bombs': 'Bomben', 'Bombchus': 'Krabbelminen', 'Arrows': 'Pfeile', 'Deku Seeds': 'Deku-Kerne', 'Magic Beans': 'Wundererbsen', 'Kokiri Sword': 'Kokiri-Schwert', "Giant's Knife": 'Langschwert', "Biggoron's Sword": 'Biggoron-Schwert', 'Fairy Slingshot': 'Feenschleuder', 'Fairy Bow': 'Feenbogen'}
W,H=1080,680
X,Y=26,139
CW,CH=502,106
GX,GY=24,10
RX,RY,RW,RH,RG=26,139,1028,48,5
MX,MY,MW,MH=26,580,1028,42
PER=8
S=2
white=(248,249,252,255); soft=(211,215,223,255); blue=(139,217,248,255); muted=(178,184,195,255)
def font(size,bold=False): return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*S)
def canvas(w=W,h=H):
    im=Image.new('RGBA',(w*S,h*S));d=ImageDraw.Draw(im)
    def rr(box,r,fill,outline=None,width=1):d.rounded_rectangle(tuple(round(v*S) for v in box),radius=round(r*S),fill=fill,outline=outline,width=width*S)
    def text(x,y,t,size,color,bold=False):d.text((round(x*S),round(y*S)),t,font=font(size,bold),fill=color,anchor='lt')
    def line(points,color,width=2):d.line([(round(a*S),round(b*S)) for a,b in points],fill=color,width=round(width*S),joint='curve')
    def dot(x,y,r,color):d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),fill=color)
    return im,rr,text,line,dot

def shell(title,sub):
    im,rr,text,line,dot=canvas()
    rr((2,2,W-3,H-3),26,(22,24,30,225),(95,101,114,210),1)
    text(26,24,'bawertL Zelda OoTR Cheat Menu',27,white,True)
    text(27,65,'DESIGN V0.4.0  |  ELF EDITION  |  '+sub,15,soft)
    rr((818,28,1053,63),15,(62,66,77,230))
    text(836,36,'EXPERIMENTAL',15,blue,True)
    text(26,105,title,22,white,True)
    text(26,639,'RECHTS + R3  Öffnen / Schließen',18,blue,True)
    text(755,639,'TEST: SIEHE HINWEISE',16,muted,True)
    return im,rr,text,line,dot

def icon(kind,x,y,rr,line,dot):
    rr((x-24,y-24,x+24,y+24),12,(66,73,86,255))
    p=lambda pts: [(x+a,y+b) for a,b in pts]
    L=lambda pts,w=2.7:line(p(pts),blue,w)
    if kind=='person':
        dot(x,y-8,6,blue);L([(-13,13),(-9,2),(9,2),(13,13),(-13,13)])
    elif kind=='swords':L([(-13,13),(13,-13)],3);L([(-13,-13),(13,13)],3);L([(-13,2),(-2,13)]);L([(2,13),(13,2)])
    elif kind=='sun':
        dot(x,y,7,blue)
        for j in range(8):
            a=j*math.pi/4;L([(10*math.cos(a),10*math.sin(a)),(15*math.cos(a),15*math.sin(a))],2)
    elif kind=='arrows':L([(-14,-7),(14,-7),(7,-14)]);L([(14,-7),(7,0)]);L([(14,7),(-14,7),(-7,0)]);L([(-14,7),(-7,14)])
    elif kind=='star':
        pts=[((14 if j%2==0 else 6)*math.sin(j*math.pi/5),-(14 if j%2==0 else 6)*math.cos(j*math.pi/5)) for j in range(10)];L(pts+[pts[0]])
    elif kind=='pin':dot(x,y-5,10,blue);dot(x,y-5,4,(66,73,86,255));L([(-8,1),(0,15),(8,1)])
    elif kind=='music':dot(x-7,y+10,5,blue);L([(-2,10),(-2,-13),(13,-10),(13,6)]);dot(x+8,y+6,5,blue)
    elif kind=='bag':rr((x-13,y-6,x+13,y+13),4,None,blue,2);L([(-6,-6),(-6,-12),(6,-12),(6,-6)])

def home():
    im,rr,text,line,dot=shell('Alle Funktionen im Überblick','3 TESTFUNKTIONEN')
    for i,c in enumerate(CAT):
        x=X+(i%2)*(CW+GX);y=Y+(i//2)*(CH+GY)
        rr((x,y,x+CW,y+CH),16,(52,55,64,230),(83,88,99,160))
        icon(c['icon'],x+39,y+CH/2,rr,line,dot)
        text(x+78,y+22,DE.get(c['title'],c['title']),23,white,True);text(x+78,y+60,DE.get(c['subtitle'],c['subtitle']),15,soft)
        text(x+CW-31,y+40,'>',22,blue,True)
    text(26,606,'Steuerkreuz: Auswahl    X: Öffnen    Kreis: Schließen',19,soft)
    return im

def page(c,part):
    rows=c['rows'][part*PER:(part+1)*PER];total=(len(c['rows'])+PER-1)//PER
    im,rr,text,line,dot=shell(DE.get(c['title'],c['title'])+f'    {part+1}/{total}','3 TESTFUNKTIONEN')
    for i,label in enumerate(rows):
        y=RY+i*(RH+RG)
        rr((RX,y,RX+RW,y+RH),11,(52,55,64,230),(83,88,99,160))
        text(RX+20,y+11,DE.get(label,label),21,white)
        rr((RX+RW-143,y+8,RX+RW-12,y+RH-8),15,(55,60,71,255))
        text(RX+RW-124,y+15,'TEST' if label in ('Infinite Health','Infinite Magic','Infinite Bombs') else 'GESPERRT',14,soft,True)
    text(26,606,'Steuerkreuz: Auswahl / Seite    X: Aktion    Kreis: Zurück',19,soft)
    return im

def border(w,h):
    im,rr,_,_,_=canvas(w,h);rr((2,2,w-3,h-3),12,None,blue,2);return im

def message():
    im,rr,text,_,_=canvas(MW,MH);rr((0,0,MW-1,MH-1),12,(57,42,30,255));text(17,10,'Nicht verfügbar: Funktion unbestätigt. Keine Aktion ausgeführt.',18,(255,213,147,255),True);return im

def png(im,w,h):
    im=im.resize((w,h),Image.Resampling.LANCZOS).quantize(colors=128,method=Image.Quantize.FASTOCTREE,dither=Image.Dither.NONE)
    b=BytesIO();im.save(b,format='PNG',optimize=True);return b.getvalue()

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,default=ROOT/'menu_assets.h');args=p.parse_args()
    counts=[len(c['rows']) for c in CAT];starts=[];n=0
    for count in counts:starts.append(n);n+=(count+PER-1)//PER
    (args.output.parent/'menu_catalog.h').write_text('/* SPDX-License-Identifier: GPL-3.0-only; generated from menu_catalog.json */\n#ifndef BGH_MENU_CATALOG_H\n#define BGH_MENU_CATALOG_H\n#define BGH_MENU_ITEMS '+str(len(CAT))+'u\n#define BGH_ROWS_PER_PAGE '+str(PER)+'u\n#define BGH_DETAIL_PAGES '+str(n)+'u\nstatic const unsigned bgh_row_counts[]={'+','.join(map(str,counts))+'};\nstatic const unsigned bgh_page_starts[]={'+','.join(map(str,starts))+'};\n#endif\n')
    result=['/* SPDX-License-Identifier: GPL-3.0-only */','/* Generated real in-game UI textures. */','#ifndef BGH_MENU_ASSETS_H','#define BGH_MENU_ASSETS_H','#include "menu_catalog.h"']
    for k,v in dict(MENU_W=W,MENU_H=H,CARD_X=X,CARD_Y=Y,CARD_W=CW,CARD_H=CH,CARD_GX=GX,CARD_GY=GY,ROW_X=RX,ROW_Y=RY,ROW_W=RW,ROW_H=RH,ROW_GY=RG,MSG_X=MX,MSG_Y=MY,MSG_W=MW,MSG_H=MH).items():result.append(f'#define BGH_{k} {v}')
    imgs=[('base',home(),W,H),('selection',border(CW,CH),CW,CH),('row',border(RW,RH),RW,RH),('blocked',message(),MW,MH)]
    for ci,c in enumerate(CAT):
        for part in range((counts[ci]+PER-1)//PER):imgs.append((f'page{starts[ci]+part}',page(c,part),W,H))
    total=0
    for name,im,w,h in imgs:
        data=png(im,w,h);total+=len(data);print(name,len(data))
        result.append(f'static const unsigned char bgh_png_{name}[] = {{')
        for i in range(0,len(data),16):result.append('    '+','.join(f'0x{x:02x}' for x in data[i:i+16])+',')
        result.append('};')
    result.append('struct bgh_asset {const char* name;const unsigned char* bytes;unsigned size;};')
    result.append('static const struct bgh_asset bgh_assets[]={')
    for name,*_ in imgs:result.append(f'{{"{name}.png",bgh_png_{name},sizeof bgh_png_{name}}},')
    result+=['};','#endif'];args.output.write_text('\n'.join(result)+'\n');print('Total PNG bytes',total)
if __name__=='__main__':main()
