#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate real in-game preview textures; no game code or fonts distributed."""
from pathlib import Path
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import argparse,json,math
ROOT=Path(__file__).parent
CAT=json.loads((ROOT/'menu_catalog.json').read_text())
MASK=json.loads((ROOT/'design_song_masks.json').read_text())
W,H=1080,680
X,Y=24,124
CW,CH=506,96
GX,GY=20,10
RX,RY,RW,RH,RG=24,124,1032,48,4
MX,MY,MW,MH=24,566,1032,34
SW,SH=178,38
SX,SY=RW-SW-10,5
PER=8
S=2
white=(248,249,252,255); soft=(196,204,217,255); blue=(82,224,246,255); muted=(166,177,194,255); green=(102,231,157,255)
CARD=(43,47,57,255); EDGE=(79,84,96,255)
STATUS_BG=(43,47,57,255)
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
    # Palette and corner radii from src/bgh_v030_menu.inc; static material, no live blur.
    rr((1,5,W-2,H-1),30,(0,0,0,35))
    rr((5,7,W-6,H-3),28,(0,0,0,55))
    rr((9,3,W-10,H-8),24,(14,19,29,248),(255,255,255,46),1)
    text(26,23,'bawertL Zelda OoTR Cheat Menu',27,white,True)
    text(26,57,'0.2.7 Etappe 1',15,soft)
    rr((850,25,1048,55),15,(37,40,47,255))
    text(866,32,'ELF MENU',15,soft,True)
    line([(24,85),(1056,85)],(255,255,255,26),1)
    text(26,95,title,19,white,True)
    line([(24,630),(1056,630)],(255,255,255,26),1)
    text(26,640,'RIGHT + R3  Open / Close',15,blue,True)
    text(438,640,'AN/AUS: Auswahlansicht; Spielwirkung unbestaetigt',15,soft)
    return im,rr,text,line,dot

def icon(kind,x,y,rr,line,dot):
    rr((x-24,y-24,x+24,y+24),11,(74,79,91,255))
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
    elif kind=='pin':dot(x,y-5,10,blue);dot(x,y-5,4,(74,79,91,255));L([(-8,1),(0,15),(8,1)])
    elif kind=='music':dot(x-7,y+10,5,blue);L([(-2,10),(-2,-13),(13,-10),(13,6)]);dot(x+8,y+6,5,blue)
    elif kind=='bag':rr((x-13,y-6,x+13,y+13),4,None,blue,2);L([(-6,-6),(-6,-12),(6,-12),(6,-6)])

def mask_icon(im,bits,x,y,size,color=white):
    m=Image.new('L',(40,40));m.putdata([255 if bits[j]&(1<<i) else 0 for j in range(40) for i in range(40)])
    m=m.resize((round(size*S),round(size*S)),Image.Resampling.NEAREST)
    im.paste(color,(round((x-size/2)*S),round((y-size/2)*S)),m)

def melody_bits(k):
    return MASK['scarecrow'] if k==1 else MASK['songs'][1] if k==6 else MASK['songs'][k]

def home():
    im,rr,text,line,dot=shell('Kategorien','')
    for i,c in enumerate(CAT):
        x=X+(i%2)*(CW+GX);y=Y+(i//2)*(CH+GY)
        rr((x,y,x+CW,y+CH),13,CARD,EDGE)
        if i==6:
            # Six songs and Epona remain one existing selectable category.
            text(x+16,y+12,'Okarina-Melodien / Epona',20,white,True)
            for k in range(7):
                xx=x+37+k*61;yy=y+65
                dot(xx,yy,22,(14,19,29,255));mask_icon(im,melody_bits(k),xx,yy,32)
        else:
            icon(c['icon'],x+39,y+CH/2,rr,line,dot)
            text(x+78,y+22,c['title'],23,white,True)
            text(x+78,y+57,c['subtitle'],15,soft)
        line([(x+CW-29,y+45),(x+CW-21,y+53),(x+CW-29,y+61)],white,2.5)
    text(28,606,'Steuerkreuz: Auswaehlen    X: Kategorie oeffnen    Kreis: Schliessen',18,soft)
    return im

def switch(im_rr_text_dot,on,x,y):
    rr,text,dot=im_rr_text_dot
    rr((x,y,x+SW-1,y+SH-1),9,STATUS_BG)
    text(x+10,y+11,'ON' if on else 'OFF',17,green if on else soft,True)
    rr((x+100,y+4,x+160,y+34),15,(46,198,119,255) if on else (75,82,96,255))
    dot(x+(145 if on else 115),y+19,12,white)

def shop_icon(k,tint,x,y,rr,line,dot):
 colors=[(196,145,85,255),(100,166,255,255),(205,215,226,255),(244,178,77,255),(105,220,147,255),(234,92,95,255)]
 cc=colors[tint];L=lambda pts,w=2.5,c=cc:line([(x+a,y+b) for a,b in pts],c,w)
 D=lambda a,b,r,c=cc:dot(x+a,y+b,r,c)
 R=lambda a,b,d,e,r=2,c=cc:rr((x+a,y+b,x+d,y+e),r,c)
 if k==0:L([(-11,-11),(11,-11),(9,4),(0,13),(-9,4),(-11,-11)]);L([(0,-7),(0,6)])
 if k==1:L([(-6,-11),(-14,-4),(-9,3),(-7,0)]);L([(6,-11),(14,-4),(9,3),(7,0)]);R(-7,-8,7,12);L([(-6,-11),(0,-6),(6,-11)],1.4,white)
 if k==2:R(-11,-12,-3,8);R(2,-12,10,8);R(-11,5,0,12);R(2,5,14,12)
 if k==3:L([(-10,12),(9,-12)],5);L([(4,-4),(-4,-10)],3)
 if k==4:D(-6,3,7);D(6,-3,7);L([(-7,-1),(-1,-6)],1.5,white);L([(5,-9),(10,-5)],1.5,white)
 if k==5:D(0,3,10);R(-4,-10,4,-5,c=soft);L([(0,-10),(8,-14)],2,(247,195,70,255))
 if k==6:R(-10,-5,10,9,6);L([(-9,-5),(-12,-12)],4);L([(9,-5),(12,-12)],4);D(-4,-1,2,white);D(4,-1,2,white)
 if k==7:L([(-11,11),(11,-11),(2,-9)],3);L([(11,-11),(9,-2)],3);L([(-11,5),(-11,11),(-5,11)],3)
 if k==8:L([(-9,10),(11,-12)],5);L([(-8,-1),(2,9)],3,soft);L([(-9,10),(-13,14)],4,soft)
 if k==9:L([(0,12),(0,0),(-9,-11)],4);L([(0,0),(9,-11)],4);L([(-9,-11),(9,-11)],1.5,white)
 if k==10:L([(-7,-13),(8,-6),(8,6),(-7,13)],3);L([(-7,-13),(-7,13)],1.8,soft);L([(-10,0),(12,0)],2)


def page(c,part):
    rows=c['rows'][part*PER:(part+1)*PER];total=(len(c['rows'])+PER-1)//PER
    im,rr,text,line,dot=shell(c['title']+f'    {part+1}/{total}','')
    for i,label in enumerate(rows):
        y=RY+i*(RH+RG)
        rr((RX,y,RX+RW,y+RH),11,CARD)
        if c is CAT[6]:
            dot(RX+27,y+RH/2,19,(14,19,29,255))
            mask_icon(im,melody_bits(part*PER+i),RX+27,y+RH/2,30)
            text(RX+58,y+12,label,21,white)
        elif c is CAT[7]:
            glyph,tint=[(0,0),(0,1),(0,2),(1,5),(1,1),(2,2),(2,3),(3,0),(4,3),(5,1),(6,3),(7,2),(4,1),(4,4),(8,4),(8,0),(8,3),(9,0),(10,3)][part*PER+i]
            rr((RX+8,y+5,RX+46,y+43),9,(74,79,91,255))
            shop_icon(glyph,tint,RX+27,y+RH/2,rr,line,dot)
            text(RX+58,y+12,label,21,white)
        else:
            text(RX+22,y+12,label,21,white)
        switch((rr,text,dot),False,RX+SX,y+SY)
    text(26,608,'Steuerkreuz: Auswaehlen / Seite    X: Umschalten    Kreis: Zurueck',17,soft)
    return im

def switch_on():
    im,rr,text,_,dot=canvas(SW,SH)
    switch((rr,text,dot),True,0,0)
    return im

def border(w,h):
    im,rr,_,_,_=canvas(w,h)
    r=13 if h>60 else 11
    rr((1,1,w-2,h-2),r,None,(82,224,246,230),2)
    if h<=60: rr((6,12,10,h-12),2,blue)
    return im

def message():
    im,rr,text,_,_=canvas(MW,MH)
    rr((0,0,MW-1,MH-1),11,(37,40,47,255),(82,224,246,180))
    text(15,8,'Nur Vorschau: Dieser Schalter sendet keine Spielaktion.',16,soft)
    return im

def png(im,w,h):
    im=im.resize((w,h),Image.Resampling.LANCZOS).quantize(colors=128,method=Image.Quantize.FASTOCTREE,dither=Image.Dither.NONE)
    b=BytesIO();im.save(b,format='PNG',optimize=True);return b.getvalue()

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,default=ROOT/'menu_assets.h');args=p.parse_args()
    counts=[len(c['rows']) for c in CAT];starts=[];n=0
    for count in counts:starts.append(n);n+=(count+PER-1)//PER
    (args.output.parent/'menu_catalog.h').write_text('/* SPDX-License-Identifier: GPL-3.0-only; generated from menu_catalog.json */\n#ifndef BGH_MENU_CATALOG_H\n#define BGH_MENU_CATALOG_H\n#define BGH_MENU_ITEMS '+str(len(CAT))+'u\n#define BGH_ROWS_PER_PAGE '+str(PER)+'u\n#define BGH_DETAIL_PAGES '+str(n)+'u\nstatic const unsigned bgh_row_counts[]={'+','.join(map(str,counts))+'};\nstatic const unsigned bgh_page_starts[]={'+','.join(map(str,starts))+'};\n#endif\n')
    result=['/* SPDX-License-Identifier: GPL-3.0-only */','/* Generated real in-game UI textures. */','#ifndef BGH_MENU_ASSETS_H','#define BGH_MENU_ASSETS_H','#include "menu_catalog.h"']
    for k,v in dict(MENU_W=W,MENU_H=H,CARD_X=X,CARD_Y=Y,CARD_W=CW,CARD_H=CH,CARD_GX=GX,CARD_GY=GY,ROW_X=RX,ROW_Y=RY,ROW_W=RW,ROW_H=RH,ROW_GY=RG,MSG_X=MX,MSG_Y=MY,MSG_W=MW,MSG_H=MH,SWITCH_X=SX,SWITCH_Y=SY,SWITCH_W=SW,SWITCH_H=SH).items():result.append(f'#define BGH_{k} {v}')
    imgs=[('base',home(),W,H),('selection',border(CW,CH),CW,CH),('row',border(RW,RH),RW,RH),('blocked',message(),MW,MH),('on',switch_on(),SW,SH)]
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
