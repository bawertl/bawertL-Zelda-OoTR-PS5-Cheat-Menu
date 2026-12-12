#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rasterize the native Draw commands. No independent layout coordinates."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import argparse, json, subprocess, tempfile, os
ROOT=Path(__file__).resolve().parent
S=2

def flags():
    de=Image.new('RGBA',(69,42));d=ImageDraw.Draw(de)
    for i,c in enumerate(['#151515','#dc2525','#ffd94a']):d.rectangle((0,i*14,69,(i+1)*14-1),fill=c)
    de.save(ROOT/'assets/de.png')
    en=Image.new('RGBA',(69,42),'#243a75');d=ImageDraw.Draw(en)
    for a,b in [((0,0),(69,42)),((0,42),(69,0))]:
        d.line((a,b),fill='white',width=10);d.line((a,b),fill='#c82c40',width=4)
    d.rectangle((0,15,69,27),fill='white');d.rectangle((28,0,41,42),fill='white')
    d.rectangle((0,18,69,24),fill='#c82c40');d.rectangle((32,0,37,42),fill='#c82c40')
    en.save(ROOT/'assets/en.png')

def raster(draws):
    im=Image.new('RGBA',(1080*S,604*S));boxes=[]
    for kind,x,y,w,h,r,g,b,a,detail,text,center,bold in draws:
        layer=Image.new('RGBA',im.size);d=ImageDraw.Draw(layer);c=(r,g,b,a)
        box=(x*S,y*S,(x+w)*S-1,(y+h)*S-1)
        if kind in (0,1):d.rounded_rectangle(box,radius=detail*S,fill=c if kind==0 else None,outline=c if kind==1 else None,width=S)
        elif kind==4:d.ellipse(box,fill=c)
        elif kind==3:
            icon=Image.open(ROOT/text).convert('RGBA').resize((w*S,h*S),Image.Resampling.LANCZOS);layer.alpha_composite(icon,(x*S,y*S))
        elif kind==2:
            font=ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',detail*S)
            anchor='mm' if center else 'lm'
            bounds=d.textbbox((x*S,y*S),text,font=font,anchor=anchor)
            assert bounds[0]>=0 and bounds[1]>=0 and bounds[2]<=1080*S and bounds[3]<=604*S,(text,bounds)
            for previous,old in boxes:
                assert bounds[2]<=old[0] or old[2]<=bounds[0] or bounds[3]<=old[1] or old[3]<=bounds[1],(previous,text)
            boxes.append((text,bounds));d.text((x*S,y*S),text,font=font,fill=c,anchor=anchor)
        else:raise ValueError(kind)
        im=Image.alpha_composite(im,layer)
    return im.resize((1080,604),Image.Resampling.LANCZOS)

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,default=ROOT/'generated');args=p.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    flags()
    with tempfile.TemporaryDirectory() as tmp:
        exe=str(Path(tmp)/'draws')
        subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-Wall','-Wextra','-Werror','-pedantic',str(ROOT/'menu.cpp'),str(ROOT/'export_draws.cpp'),'-o',exe],check=True)
        frames=json.loads(subprocess.check_output([exe],text=True))
    # This release exports the main page only.
    frames=[f for f in frames if f['name'].startswith('home_')]
    saved=[]
    for frame in frames:
        im=raster(frame['draws'])
        # Base textures only. Selection is rendered from the native rect at runtime.
        if frame['name'].startswith('home_') and frame['name'].endswith('_-1'):
            name=frame['name'].replace('_-1','');path=args.output/(name+'.png');im.save(path);saved.append(path)
        elif frame['name'] in ('home_de_2','home_en_2'):
            path=args.output/(frame['name']+'.png');im.save(path);saved.append(path)
        elif frame['name'].startswith('list_') and int(frame['name'].split('_')[-1])%7==0:
            # Remove only the row selection outline for reusable page textures.
            im=raster([d for d in frame['draws'] if not(d[0]==1 and d[1]==24)])
            path=args.output/(frame['name']+'.png');im.save(path);saved.append(path)
    with (args.output/'menu_assets.h').open('w') as f:
        f.write('// SPDX-License-Identifier: GPL-3.0-only\n#pragma once\n// Standalone UI home textures, not a drop-in ELF header.\n')
        for path in saved:
            f.write('static const unsigned char bgh_ui042_'+path.stem+'[] = {\n')
            data=path.read_bytes()
            for i in range(0,len(data),16):f.write(','.join(str(b) for b in data[i:i+16])+',\n')
            f.write('};\n')
    print(f'PASS {len(frames)} native frames in DE/EN, text bounds and text overlap. Exported {len(saved)} PNG textures and C header.')
if __name__=='__main__':main()
