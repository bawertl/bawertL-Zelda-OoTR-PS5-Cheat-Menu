#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate real in-game preview textures; no game code or fonts distributed."""
from pathlib import Path
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import argparse,json,math,base64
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
white=(248,249,252,255); soft=(201,207,218,255); blue=(139,208,248,255); muted=(175,183,195,255)
def font(size,bold=False): return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*S)
def canvas(w=W,h=H):
    im=Image.new('RGBA',(w*S,h*S));d=ImageDraw.Draw(im)
    def rr(box,r,fill,outline=None,width=1):d.rounded_rectangle(tuple(round(v*S) for v in box),radius=round(r*S),fill=fill,outline=outline,width=round(width*S))
    def text(x,y,t,size,color,bold=False):d.text((round(x*S),round(y*S)),t,font=font(size,bold),fill=color,anchor='lt')
    def line(points,color,width=2):d.line([(round(a*S),round(b*S)) for a,b in points],fill=color,width=round(width*S),joint='curve')
    def dot(x,y,r,color):d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),fill=color)
    return im,rr,text,line,dot

def shell(title,sub):
    im,rr,text,line,dot=canvas()
    rr((2,2,W-3,H-3),23,(22,25,31,243),(95,101,114,210),1)
    text(26,26,'bawertL Zelda OoTR Cheat Menu',26,white,True)
    text(27,63,'DESIGN V0.4.1  |  ELF EDITION  |  '+sub,15,soft)
    rr((866,30,1053,61),15,(36,39,47,244))
    text(884,37,'EXPERIMENTAL',14,soft,True)
    line([(26,93),(1054,93)],(72,77,87,180),1)
    text(26,107,title,19,soft,True)
    text(26,639,'RECHTS + R3  Öffnen / Schließen',16,blue,True)
    text(820,639,'TEST: SIEHE HINWEISE',14,muted,True)
    return im,rr,text,line,dot

def icon(kind,x,y,rr,line,dot):
    rr((x-24,y-24,x+24,y+24),12,(48,53,62,255))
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
    elif kind=='pin':dot(x,y-5,10,blue);dot(x,y-5,4,(48,53,62,255));L([(-8,1),(0,15),(8,1)])
    elif kind=='music':dot(x-7,y+10,5,blue);L([(-2,10),(-2,-13),(13,-10),(13,6)]);dot(x+8,y+6,5,blue)
    elif kind=='bag':rr((x-13,y-6,x+13,y+13),4,None,blue,2);L([(-6,-6),(-6,-12),(6,-12),(6,-6)])

ASTRA_ICONS={'person': 'iVBORw0KGgoAAAANSUhEUgAAACgAAAAoCAYAAACM/rhtAAAE5klEQVR4nO2YTWhcZRSGn/e7985fmrYpqOiqqYLSIkjRhRtREBWlWttmCkJFF9ZVFrX1pyLcjEuxFV2J4C9uOiOIKDVVQ1KMulAQwRYEoQGxtg3G9CeZn/tzXKQJKplJ7iTFTd9hNpfv+857zvvdc94ZuIqVQat5mJlp4VDJVvPsFSEcNX+eXKdn/wNM/INE+KOtD3+09Xt/sGDhWWhuJRG6znBBTskOjtigHLvSmFsFyHFWPp/Xp3jt8KP6rVo1r1xW0k2crrIzMw0NIUl28Ev7oLSWN5y4S6KPue8t+SL7Cus4vv8T6y+XlYTWXSW7quBA1by+v3B9m3i71MuemWlaEh42l7AJMyMulMglEafSlHvz40wwBBUpzRIrc1bhqPm1spJ1G3mqt2+BXA7w0NxH4JzINWeIciX604R3KhWlJ2vZC5KZ4MlJbO8PFjjY05glRXjt1soR1C+SeAF3PjNst9S6kDrTYjNTrazEO8MaYHPSxM3L2nZPiuUKBHlxGwBj2WJ23wJElhvcdbfITNDMVJqihTEpjxTRcWJIKIlJYvEHwJbJzutXRFCSPf0W/qHHNUPKp8U1ODPiduvNSII8XlTn94lpvgtDc7t3Z+uHmSt4/WmSMDQXicOzFzhVKJGzlGgxcs4DOZDjQK2s1pYtyDJO6K7uRmjmKlK6/xPrz/cykivSP3seYKGaLsjjnAf1S+x59UF92O006eolqUhptWreoUd0anaKe6MmI35As9iLX+zFv0zul8YMj736oD4MR83vdtStyG3MVxLgpXG7mZRbASzi3OSvfPfW04oGqubVuiS3KjAztbNVA1Vr28SXi8wVrJp5J8YW2TeJ27Bm7vmvwIYii1Zt6G4SXREzu4rmM4uR9Zd96uWsnx227V5AkLTAyyCgiTTfg4vPMy7pjzA0V6ks7WyWzsRMBgwdo6/uuE7Gz4VeXBKBMtQ0TaCnDy7+yV61+CwoMFm5hwQ6y71kmwnH8CRZXbxY7OF7MxpxMxs5AOfB9FliicOx+GpiAt9s6XM6SizNXeqpo5bH2J7E9DifNG7xtRlnNJd+5wpcLkGaEMhxf5qwJldk83XXs1XSt0s18I4EjxwxT1Jy4Jjd7ufpj5qYxPSZ09z3/pNqdNq7GJ4/Zkf8HAPOIWAX8O2Jazpfs44E5zc7Y6fv4bw8NOuMbHyCVrjRCtDeKPw3zslJIomP5ChHTUBsGzxqB4fupvWyoN2MbkvwX/KKbVET/Dw4R60ipeGoxZV7tCyCZpZIsn3DNmJ1piQ2BHk2pU1ul/RNJ5nbEvynvEGeTUkLWnWm44scD0fNv6EXhaO2rDY1NDb3Wwa40GgyFpTYIeGcsRP4ppPMbQPMb/KMHZ6HcwVozPDxoZ06txxSiyAGODhsbxpsj1s4jG2Dr3eWeVGClzt9MvGuFUzsiFsLvu7SC1/YQGp4TouPsnZIE+Q8LIlZmzZoYBRzJW7SZu6QNN5O5kUJ1mq4clnJc8O2NZdnXdSiaS08P8egFzCYhdh/YQatBomg6QfEUYOHgPF2MrfV3sw09CnFRi/XEnGqtBbiiCW63jKguTNK6+DCWfamolrwmWn3wnW85JWHNTtQtdM3rue9xkV60hQzW/lfdoLE+XhJyk+vPKDzq2HLrhyWcDbLqkZbD7hCXDlveBVXsXr4G6gPO1DrkWwfAAAAAElFTkSuQmCC', 'swords': 'iVBORw0KGgoAAAANSUhEUgAAACgAAAAoCAYAAACM/rhtAAAE6klEQVR4nO2YO2xbZRiGn8/n4pOcNBehLogBia3tRgEJVSopTTsQqQPYQq1dCaE2IAYGaC4qku0BNSBFqsRFpGMSItUeYGpKEillQF3aAQnKVrcMZUBKm4tvx/b5GBInqWM7cZJWDPkmX/S+/+Pj73//7xzYr/3ar91VLKaBWEwD/0vfmFYZqMquDPfSt2LS/4v2Dc3qZOUz3SXk6B21APqn1n1XGGv7mvXg7qWQgZv6sWHzjeNiDMxoKSFy/l5SDVX1RUR3Atd3VIoDNzRiOvxgOTA4o6LwURyWVJVq35o9cDiFHDqIqHDccTGW58m2HiA6OK3jqbCUwymavpIb4ew2xktFvGIeAgG6gY44aDzOJs+agOEQPrfwvz4t72cWGHc7ac0skG1pJ7ITyGo4L49nBbFVSRdyvPFVj/wdB0kkxK/W1l1AVSUOkhDxB6d1vKWdSGaBrNtBa26RieFTEg0l1UiGaPh314Pzy6QLS7w9ckbSyaQa4bCUa+lr9iCAiKiqci+pxvApiQ5OK27HGmRkcFoZPiXRcIOe3A5cbE7NcLeU6nE0zCER0WQIP7QKmVtkwu3Y3t+9XbhEA7gtAXcKuVdw0KAHq0tVJZwikApLuV5PxlQDpDATYfH2Aq4pwK0g80uMX+mR8wCXpjTquIztFq5pwEaQbV20ZuYZFeVXy2VyL+C2BVg50DdmVDVkayeR5XlKVnAlFYoFfMclUPJ4UFjmRC24Wr5NA8ZUAwnZYKAqrMbJGuSf6MAxvrNsLng5FMC0CQC/F5Z4d+SMpJOqRljWc66Rb3XV3cUVk6eGBZDKThURPXQIg4T4vsctAqgIKkLZsAj4Zf4aOSPpi3fUCsEazOgdtRIi/lPDwkrm7u2w0HcXM3FEvEtTGnXaGPOylA0T07ChsEzR7eLs0KzqlaMSebxB81yGhfgtjGurCzkuY8U8XtDFKBf5w8sy6XZhZR6Td9o4V0vTzLBQuwdVJRZfObwHZnSs9QDRtcxbYnK4R859fkMjLRtzzictGbq/7JWHQ7M64bRxbktNmXQhS/dIrzzc1JcNAakzLDzBC7rYhQy3gdfEIGDZBGpFSTOaRsNCw138VJzM6I+2w9n8MkXbxfKyqGGBCA+y85y8+p7cT6oaIfCb0WyVjVvmoKpK313Ma0elODCtv9lB3vTyFCSAaZh4C/9y+NuwpCvn70419WrLYaGy0KUpjZo2R7wCJSDol1ER7LZOvgCVR69SrkTFTjQ7uoKVxl07+HNowET8EmXDwih5lNq6MLMLDYaFeppFJoZ7JFq54vWG3rqAlSx8pZMLhsX3pSJFK4hd8njol3hH4DP3BT5Yfry2U9cWrB4WqjWZeXIt7bQUslz3lT7nJEtx0FqQdSfqwymEg0jO4y3HQWAlFvIFTl7tlfuofjg0i+l2EM0+IdfaSaT/ppYCwm0jyKiXo2g5tTVOO9FiAYDjrGTg4moGbgKs24Mbb5xyiySBfzILnLjaK/cvjqoVA7nSI+dzi0w47bQUC4BwTOG0ZYNpY1WipFpTyJBE+adQ4vVGN0xbVqWBY0m1P/lZXwQIJdWofFd5PTij1y/P6aP+G/rS6vvk5Tl99OlP+jJAbE7Nen6bnjI0X+u7rPpZSq0FV8E3/aDt+O2CUaW+2fqC1ZFRV9PQ71lU9YLPHWC/9uvZ1X8b6FyUIM04MgAAAABJRU5ErkJggg==', 'sun': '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', 'arrows': 'iVBORw0KGgoAAAANSUhEUgAAACgAAAAoCAYAAACM/rhtAAAEL0lEQVR4nO2YT2gcVRjAf9+bmZ3upklIpQgFlbQi6Ioi9KJeDLS09b5LtUnES6MHBanNll4mOdlYEI+2in+6aQsbUKo1NPYvolSheGpy8CCIgoeAmnaT3dmdmc/DdrCU2X+NtTnkdxt4b/jN9773fe8NrLPOOut0hOep8Tw199sjAZXbnzxdS5KqotoQLJzXU+NzOgZw7Jo6nb5C2g+5e0olteY3I1Wf4sYH2Fu5idZ9Xjm6R4rHrqkztl3q7d5xT8M9n0MXFlHg20qZKApRN82JwpwOj22XeieRbB9BVdFbA7ULuXj8DJi8SPj21zq6YSOfBXUi28bUVxiZelGm20Xyni5xjKqKiOj4nO51XIphgLEdTL3KyNQumfZUzaRI1L2gqhQu0Fe1Ef5enWTGxUmVWar0sd9xeS+oYzkpTM3nte1LfDSfQ5Mk7WSvxhfvn6FP+/kpE9IXpkFWEe9QkUo/RmC57mMBkbExVBjK5+VYSdVKmpcoGLMpgxGLrZl+CIPVCUJjfhgyUL3RqI6BT2A7PF34Uh/OwW9xYDoWrP9JzX6QT5aX6IlCVO42ZxVUsBAqGrLVcXku8AlTGZxqmeukWZoAmUjYh//LJol5/aQObNrChSjkKbcHu1pm+shOGYF/06prwZKqNX8FyS6iF7Zijt8qCV5JU2wmcefFZBfRebAm81J764w+mu7lkrF4yHLAX27I5UpqlXJESXJd4V1WG+DAV/rkwW/0JWgcAFrO8dSoqhRm9ZnDl/SXwxdVve9VD53XIkCupFbcCpvRUSfxLqs9OSTBgTM6mEpzNp3h1Picji1kkVbNP5ulsWyGx+0Ug6kM1FYodhO5toK3y7m9XBThEdMoCENPbEayM83TJJ+XsFRSa2q3nKrcYMxf5vQ7O2XUUzWdLmvL8N4pZwyDtguVMqc3fMcwWex2eQiwpReJ25l3We0/fkZ27Ceav4JMvEDYSrSpYNx+bpdTpR6GfHBkh7zZTuq/IlEwTv7aszyGw6xlMxjUiIBfo4hxpJEaGqJWYv1vT6Tohl6k6nP13SH5vVmZSSzUC1lk4C/MgPB+Os3gyhJ1MTgog24PM0B3R5skwRDcNNTKvAycnriCBQR3jkvcJDng+JjUUT4MA3wxGFUw9q12t0q5bmjZ6tSggIsQOCk08PnCv8nHCP1iaHsabkWkqF9BIoerABMvEE4mjGu6SXIltWbyEhZmddjpoRjUiCyHG7UqI0d3y9nVyHVDR2WmMKvDToZiGIDtQq3Mq1N75FPvuqZYbF9mWnHXZSYmPpIX5nTYcSkGdSLLxtSqjGZ+4ORCFpnJS7gayVa07STx5WZql0z7FUYtG0HAcTmx8jzbZnJEa+KuG9/ADp7TfZM/6tKhc7pPVSVXSj4J3xfiSL3xuW673y5NiSXXxLI2Y43+BFpnnXvCP9hQ9qBUC6p6AAAAAElFTkSuQmCC', 'star': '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', 'pin': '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'}
def draw_category_icon(im,kind,x,y,rr,line,dot):
    if kind not in ASTRA_ICONS:
        icon(kind,x,y,rr,line,dot); return
    image=Image.open(BytesIO(base64.b64decode(ASTRA_ICONS[kind]))).convert("RGBA")
    image=image.resize((48*S,48*S),Image.Resampling.LANCZOS)
    im.alpha_composite(image,(round((x-24)*S),round((y-24)*S)))

def home():
    im,rr,text,line,dot=shell('Alle Funktionen im Überblick','3 TESTFUNKTIONEN')
    for i,c in enumerate(CAT):
        x=X+(i%2)*(CW+GX);y=Y+(i//2)*(CH+GY)
        rr((x,y,x+CW,y+CH),14,(36,39,47,244))
        draw_category_icon(im,c['icon'],x+39,y+CH/2,rr,line,dot)
        text(x+78,y+27,DE.get(c['title'],c['title']),23,white,True);text(x+78,y+57,DE.get(c['subtitle'],c['subtitle']),15,soft)
        text(x+CW-30,y+43,'>',19,soft,True)
    text(26,606,'Steuerkreuz: Auswahl    X: Öffnen    Kreis: Schließen',16,soft)
    return im

def page(c,part):
    rows=c['rows'][part*PER:(part+1)*PER];total=(len(c['rows'])+PER-1)//PER
    im,rr,text,line,dot=shell(DE.get(c['title'],c['title'])+f'    {part+1}/{total}','3 TESTFUNKTIONEN')
    for i,label in enumerate(rows):
        y=RY+i*(RH+RG)
        rr((RX,y,RX+RW,y+RH),10,(36,39,47,244))
        text(RX+20,y+11,DE.get(label,label),21,white)
        rr((RX+RW-143,y+8,RX+RW-12,y+RH-8),15,(48,53,62,255))
        text(RX+RW-124,y+15,'TEST' if label in ('Infinite Health','Infinite Magic','Infinite Bombs') else 'GESPERRT',14,soft,True)
    text(26,606,'Steuerkreuz: Auswahl / Seite    X: Aktion    Kreis: Zurück',16,soft)
    return im

def border(w,h):
    im,rr,_,_,_=canvas(w,h);rr((2,2,w-3,h-3),12,None,blue,1.5);return im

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
