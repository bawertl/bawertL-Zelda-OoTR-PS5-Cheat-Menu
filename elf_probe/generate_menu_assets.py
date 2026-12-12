#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate real in-game preview textures; no game code or fonts distributed."""
from pathlib import Path
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import argparse,json,math
ROOT=Path(__file__).parent
CAT=json.loads((ROOT/'menu_catalog.json').read_text())
W,H=1080,680
X,Y=26,139
CW,CH=502,106
GX,GY=24,10
RX,RY,RW,RH,RG=26,139,1028,48,5
MX,MY,MW,MH=26,580,1028,42
PER=8
S=2
white=(248,249,252,255); soft=(194,201,214,255); blue=(132,194,255,255); muted=(167,177,192,255)
CARD=(47,53,64,244); EDGE=(102,113,130,220)
ACTIVE=(34,74,103,255); PREVIEW=(65,71,82,255)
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
    # Translucent dark material: alpha only, not a live background blur.
    rr((2,2,W-3,H-3),30,(21,24,31,232),(121,131,149,220),1)
    rr((10,10,W-11,H-11),24,None,(255,255,255,34),1)
    text(28,24,'bawertL Zelda OoTR Cheat Menu',31,white,True)
    text(29,66,'V0.2.5  /  ELF EDITION  /  '+sub,17,soft)
    rr((830,26,1052,62),18,(49,65,84,255),(98,135,174,255))
    text(846,36,'DESIGN PREVIEW',16,blue,True)
    line([(26,94),(1054,94)],(115,127,144,160),1)
    text(28,105,title,22,white,True)
    line([(26,631),(1054,631)],(115,127,144,160),1)
    text(28,643,'RIGHT + R3  Open / Close',17,blue,True)
    text(593,643,'TEST: existing   /   UI TEST: visual only',16,soft)
    return im,rr,text,line,dot

def icon(kind,x,y,rr,line,dot):
    rr((x-24,y-24,x+24,y+24),15,(43,65,89,255))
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
    elif kind=='pin':dot(x,y-5,10,blue);dot(x,y-5,4,(43,65,89,255));L([(-8,1),(0,15),(8,1)])
    elif kind=='music':dot(x-7,y+10,5,blue);L([(-2,10),(-2,-13),(13,-10),(13,6)]);dot(x+8,y+6,5,blue)
    elif kind=='bag':rr((x-13,y-6,x+13,y+13),4,None,blue,2);L([(-6,-6),(-6,-12),(6,-12),(6,-6)])

def home():
    im,rr,text,line,dot=shell('Categories','3 EXISTING TESTS')
    for i,c in enumerate(CAT):
        x=X+(i%2)*(CW+GX);y=Y+(i//2)*(CH+GY)
        rr((x,y,x+CW,y+CH),21,CARD,EDGE)
        icon(c['icon'],x+39,y+CH/2,rr,line,dot)
        text(x+78,y+24,c['title'],25,white,True)
        text(x+78,y+61,c['subtitle'],17,soft)
        line([(x+CW-29,y+45),(x+CW-21,y+53),(x+CW-29,y+61)],blue,2.5)
    text(28,606,'D-pad: Select    X: Open category    Circle: Close',18,soft)
    return im

def page(c,part):
    rows=c['rows'][part*PER:(part+1)*PER];total=(len(c['rows'])+PER-1)//PER
    im,rr,text,line,dot=shell(c['title']+f'    {part+1}/{total}','3 EXISTING TESTS')
    for i,label in enumerate(rows):
        y=RY+i*(RH+RG)
        rr((RX,y,RX+RW,y+RH),15,CARD,EDGE)
        active=label in ('Infinite Health','Infinite Magic','Infinite Bombs')
        dot(RX+17,y+RH/2,3.5,blue if active else muted)
        text(RX+31,y+12,label,22,white)
        rr((RX+RW-143,y+8,RX+RW-12,y+RH-8),16,ACTIVE if active else PREVIEW)
        text(RX+RW-(99 if active else 125),y+15,'TEST' if active else 'UI TEST',16,blue if active else soft,True)
    text(28,606,'D-pad: Select / page    X: Test / preview    Circle: Back',18,soft)
    return im

def border(w,h):
    im,rr,_,_,_=canvas(w,h)
    r=21 if h>60 else 15
    rr((1,1,w-2,h-2),r,None,(60,145,250,255),4)
    rr((6,6,w-7,h-7),max(4,r-5),None,(170,216,255,180),1)
    return im

def message():
    im,rr,text,_,_=canvas(MW,MH)
    rr((0,0,MW-1,MH-1),15,(50,57,71,255),(132,194,255,255))
    text(17,11,'UI TEST  /  Preview only. No game action executed.',19,white,True)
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
