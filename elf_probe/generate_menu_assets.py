#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Erzeugt die PS5-Menü-Texturen im V0.3.0-Referenzlayout (primär Deutsch + DE/EN-Flagge)."""
from pathlib import Path
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import argparse, json, math

ROOT = Path(__file__).parent
CAT_RAW = json.loads((ROOT / 'menu_catalog.json').read_text(encoding='utf-8'))
CAT = CAT_RAW['categories'] if isinstance(CAT_RAW, dict) and 'categories' in CAT_RAW else CAT_RAW
MASK = json.loads((ROOT / 'design_song_masks.json').read_text(encoding='utf-8'))

W, H = 1080, 680
X, Y = 24, 124
CW, CH = 506, 96
GX, GY = 20, 10
RX, RY, RW, RH, RG = 24, 124, 1032, 48, 4
MX, MY, MW, MH = 24, 566, 1032, 34
SW, SH = 178, 38
SX, SY = RW - SW - 10, 5
PER = 8
S = 2

white = (248, 249, 252, 255)
soft = (196, 204, 217, 255)
blue = (119, 185, 255, 255)
cyan = (82, 224, 246, 255)
muted = (166, 177, 194, 255)
green = (102, 231, 157, 255)
CARD = (43, 47, 57, 255)
EDGE = (79, 84, 96, 255)
STATUS_BG = (43, 47, 57, 255)


def font(size, bold=False):
    return ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size * S)


def canvas(w=W, h=H):
    im = Image.new('RGBA', (w * S, h * S))
    d = ImageDraw.Draw(im)

    def rr(box, r, fill, outline=None, width=1):
        d.rounded_rectangle(
            tuple(round(v * S) for v in box),
            radius=round(r * S),
            fill=fill,
            outline=outline,
            width=width * S,
        )

    def text(x, y, t, size, color, bold=False, anchor='lt'):
        d.text((round(x * S), round(y * S)), t, font=font(size, bold), fill=color, anchor=anchor)

    def line(points, color, width=2):
        d.line([(round(a * S), round(b * S)) for a, b in points], fill=color, width=round(width * S), joint='curve')

    def dot(x, y, r, color):
        d.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S), fill=color)

    return im, rr, text, line, dot


def draw_language_flags(rr, text, line, active_de=True):
    """Zeichnet die DE- und EN-Flaggen-Schaltflächen oben rechts wie im V0.3.0-Referenzbild."""
    text(958, 10, 'Sprache / Language', 11, soft, False, anchor='mt')
    for k in range(2):
        is_de = (k == 0)
        chosen = active_de if is_de else (not active_de)
        l = 874 + k * 90
        r = l + 84
        t, b = 22, 54
        fill = (40, 112, 75, 220) if chosen else (43, 47, 57, 255)
        out = green if chosen else (79, 84, 96, 255)
        rr((l, t, r, b), 9, fill, out, 2 if chosen else 1)

        fx, fy, fw, fh = l + 10, t + 9, 24, 14
        if is_de:
            rr((fx, fy, fx + fw, fy + fh / 3), 0, (20, 20, 20, 255))
            rr((fx, fy + fh / 3, fx + fw, fy + fh * 2 / 3), 0, (221, 0, 0, 255))
            rr((fx, fy + fh * 2 / 3, fx + fw, fy + fh), 0, (255, 206, 0, 255))
        else:
            rr((fx, fy, fx + fw, fy + fh), 0, (20, 48, 100, 255))
            line([(fx + 1, fy + 1), (fx + fw - 1, fy + fh - 1)], (250, 250, 250, 255), 2.5)
            line([(fx + 1, fy + fh - 1), (fx + fw - 1, fy + 1)], (250, 250, 250, 255), 2.5)
            line([(fx + 1, fy + 1), (fx + fw - 1, fy + fh - 1)], (200, 20, 45, 255), 1.0)
            line([(fx + 1, fy + fh - 1), (fx + fw - 1, fy + 1)], (200, 20, 45, 255), 1.0)
            rr((fx, fy + 5, fx + fw, fy + 9), 0, (250, 250, 250, 255))
            rr((fx + 10, fy, fx + 14, fy + fh), 0, (250, 250, 250, 255))
            rr((fx, fy + 6, fx + fw, fy + 8), 0, (200, 20, 45, 255))
            rr((fx + 11, fy, fx + 13, fy + fh), 0, (200, 20, 45, 255))

        text(l + 58, t + 16, 'DE' if is_de else 'EN', 14, green if chosen else white, True, anchor='mm')


def shell(title, show_flags=False):
    im, rr, text, line, dot = canvas()
    rr((1, 5, W - 2, H - 1), 30, (0, 0, 0, 35))
    rr((5, 7, W - 6, H - 3), 28, (0, 0, 0, 55))
    rr((9, 3, W - 10, H - 8), 24, (22, 25, 32, 246), (255, 255, 255, 46), 1)
    text(26, 20, 'bawertL Zelda OoTR Cheat Menu', 25, white, True)
    text(26, 52, '0.2.7 Etappe 2  |  PS5 ELF', 14, soft)

    counter_right = 858 if show_flags else 1048
    rr((counter_right - 142, 21, counter_right, 51), 15, (37, 40, 47, 255), (79, 84, 96, 255), 1)
    text(counter_right - 71, 36, 'ELF AKTIV', 14, green, True, anchor='mm')

    if show_flags:
        draw_language_flags(rr, text, line, active_de=True)

    if title:
        line([(24, 76), (1056, 76)], (255, 255, 255, 26), 1)
        text(26, 86, title, 18, white, True)

    line([(24, 632), (1056, 632)], (255, 255, 255, 26), 1)
    text(26, 642, 'RECHTS + R3  Öffnen / Schließen', 14, cyan, True)
    text(410, 642, 'AN/AUS: Speicher-Probe & Auslese-Log aktiv', 14, soft)
    return im, rr, text, line, dot


def icon(kind, x, y, rr, line, dot):
    rr((x - 22, y - 22, x + 22, y + 22), 11, (58, 63, 74, 255))
    p = lambda pts: [(x + a, y + b) for a, b in pts]
    L = lambda pts, w=2.6: line(p(pts), cyan, w)
    if kind == 'person':
        dot(x, y - 8, 6, cyan)
        L([(-12, 12), (-8, 2), (8, 2), (12, 12), (-12, 12)])
    elif kind == 'swords':
        L([(-12, 12), (12, -12)], 2.8)
        L([(-12, -12), (12, 12)], 2.8)
        L([(-12, 2), (-2, 12)])
        L([(2, 12), (12, 2)])
    elif kind == 'sun':
        dot(x - 3, y, 7, cyan)
        for j in range(8):
            a = j * math.pi / 4
            L([(-3 + 9 * math.cos(a), 9 * math.sin(a)), (-3 + 14 * math.cos(a), 14 * math.sin(a))], 1.8)
        dot(x + 10, y + 6, 5, cyan)
    elif kind == 'arrows':
        L([(-13, -6), (13, -6), (7, -12)])
        L([(13, -6), (7, 0)])
        L([(13, 6), (-13, 6), (-7, 0)])
        L([(-13, 6), (-7, 12)])
    elif kind == 'star':
        pts = [
            ((13 if j % 2 == 0 else 5.5) * math.sin(j * math.pi / 5), -(13 if j % 2 == 0 else 5.5) * math.cos(j * math.pi / 5))
            for j in range(10)
        ]
        L(pts + [pts[0]])
    elif kind == 'pin':
        dot(x, y - 5, 9, cyan)
        dot(x, y - 5, 3.8, (58, 63, 74, 255))
        L([(-7, 1), (0, 14), (7, 1)])


def mask_icon(im, bits, x, y, size, color=white):
    m = Image.new('L', (40, 40))
    m.putdata([255 if bits[j] & (1 << i) else 0 for j in range(40) for i in range(40)])
    m = m.resize((round(size * S), round(size * S)), Image.Resampling.NEAREST)
    im.paste(color, (round((x - size / 2) * S), round((y - size / 2) * S)), m)


def melody_bits(k):
    return MASK['scarecrow'] if k == 1 else MASK['songs'][1] if k == 6 else MASK['songs'][k]


def home():
    """Hauptansicht exakt nach V0.3.0-Referenzbild auf Deutsch."""
    im, rr, text, line, dot = shell('', show_flags=True)

    cards_de = [
        ('Spieler', 'Spielerfähigkeiten', 'person', True),
        ('Ausrüstung & Kampf', 'Inventar und Kampfeffekte', 'swords', True),
        ('Tageszeit', '4 Tageszeiten', 'sun', True),
        ('Alter wechseln', 'Kind / Erwachsen (Direkt-Taste)', 'arrows', False),
        ('Easy Mode', 'AUS / AN (Direkt-Taste)', 'star', False),
        ('Teleportation', '31 Reiseziele', 'pin', True),
    ]
    for k, (title_de, sub_de, ic, has_arrow) in enumerate(cards_de):
        l = 24 + (k % 2) * 526
        r = l + 506
        t = 82 + (k // 2) * 74
        rr((l, t, r, t + 64), 13, CARD, EDGE)
        icon(ic, l + 34, t + 32, rr, line, dot)
        text(l + 68, t + 14, title_de, 20, white, True)
        text(l + 68, t + 40, sub_de, 13, soft)
        if has_arrow:
            line([(r - 24, t + 26), (r - 17, t + 32), (r - 24, t + 38)], soft, 2.2)

    line([(24, 310), (1056, 310)], (255, 255, 255, 26), 1)
    text(28, 318, 'OKARINA-MELODIEN', 13, muted, True)
    songs_de = [
        'Zeldas Wiegenlied',
        'Vogelscheuchenlied',
        'Salias Lied',
        'Hymne der Sonne',
        'Hymne der Zeit',
        'Hymne des Sturms',
    ]
    for k in range(6):
        l = 24 + (k % 3) * 348
        r = l + 336
        t = 340 + (k // 3) * 98
        xx, yy = l + 48, t + 44
        rr((l, t, r, t + 86), 13, CARD, EDGE)
        dot(xx, yy, 29, (12, 16, 26, 240))
        mask_icon(im, melody_bits(k), xx, yy, 36)
        text(l + 90, t + 23, songs_de[k], 17, white, True)
        text(l + 90, t + 48, 'X: Spielen', 12, soft)

    sx, sy = 64, 560
    rr((sx - 13, sy - 7, sx + 13, sy + 13), 3, None, white, 2)
    line([(sx - 6, sy - 7), (sx - 6, sy - 12), (sx + 6, sy - 12), (sx + 6, sy - 7)], white, 2)
    text(sx, 586, 'Shop', 13, white, True, anchor='mm')

    ex, ey = 1016, 560
    mask_icon(im, MASK['songs'][1], ex, ey, 32, white)
    text(ex, 586, 'Epona', 13, white, True, anchor='mm')

    text(540, 554, 'Steuerkreuz: Auswahl    X: Aktion    Kreis / L3+R3: Schließen', 15, white, True, anchor='mm')
    text(540, 580, 'Primär Deutsch | Oben rechts: DE / EN Sprachwahl', 13, muted, False, anchor='mm')
    return im


def switch(im_rr_text_dot, on, x, y):
    rr, text, dot = im_rr_text_dot
    rr((x, y, x + SW - 1, y + SH - 1), 9, STATUS_BG)
    text(x + 12, y + 10, 'AN' if on else 'AUS', 17, green if on else soft, True)
    rr((x + 100, y + 4, x + 160, y + 34), 15, (46, 198, 119, 255) if on else (75, 82, 96, 255))
    dot(x + (145 if on else 115), y + 19, 12, white)


def shop_icon(k, tint, x, y, rr, line, dot):
    colors = [
        (196, 145, 85, 255),
        (100, 166, 255, 255),
        (205, 215, 226, 255),
        (244, 178, 77, 255),
        (105, 220, 147, 255),
        (234, 92, 95, 255),
    ]
    cc = colors[tint]
    L = lambda pts, w=2.5, c=cc: line([(x + a, y + b) for a, b in pts], c, w)
    D = lambda a, b, r, c=cc: dot(x + a, y + b, r, c)
    R = lambda a, b, d, e, r=2, c=cc: rr((x + a, y + b, x + d, y + e), r, c)
    if k == 0:
        L([(-11, -11), (11, -11), (9, 4), (0, 13), (-9, 4), (-11, -11)])
        L([(0, -7), (0, 6)])
    if k == 1:
        L([(-6, -11), (-14, -4), (-9, 3), (-7, 0)])
        L([(6, -11), (14, -4), (9, 3), (7, 0)])
        R(-7, -8, 7, 12)
        L([(-6, -11), (0, -6), (6, -11)], 1.4, white)
    if k == 2:
        R(-11, -12, -3, 8)
        R(2, -12, 10, 8)
        R(-11, 5, 0, 12)
        R(2, 5, 14, 12)
    if k == 3:
        L([(-10, 12), (9, -12)], 5)
        L([(4, -4), (-4, -10)], 3)
    if k == 4:
        D(-6, 3, 7)
        D(6, -3, 7)
        L([(-7, -1), (-1, -6)], 1.5, white)
        L([(5, -9), (10, -5)], 1.5, white)
    if k == 5:
        D(0, 3, 10)
        R(-4, -10, 4, -5, c=soft)
        L([(0, -10), (8, -14)], 2, (247, 195, 70, 255))
    if k == 6:
        R(-10, -5, 10, 9, 6)
        L([(-9, -5), (-12, -12)], 4)
        L([(9, -5), (12, -12)], 4)
        D(-4, -1, 2, white)
        D(4, -1, 2, white)
    if k == 7:
        L([(-11, 11), (11, -11), (2, -9)], 3)
        L([(11, -11), (9, -2)], 3)
        L([(-11, 5), (-11, 11), (-5, 11)], 3)
    if k == 8:
        L([(-9, 10), (11, -12)], 5)
        L([(-8, -1), (2, 9)], 3, soft)
        L([(-9, 10), (-13, 14)], 4, soft)
    if k == 9:
        L([(0, 12), (0, 0), (-9, -11)], 4)
        L([(0, 0), (9, -11)], 4)
        L([(-9, -11), (9, -11)], 1.5, white)
    if k == 10:
        L([(-7, -13), (8, -6), (8, 6), (-7, 13)], 3)
        L([(-7, -13), (-7, 13)], 1.8, soft)
        L([(-10, 0), (12, 0)], 2)


DE_CAT_TITLES = [
    'SPIELER',
    'AUSRÜSTUNG & KAMPF',
    'TAGESZEIT',
    'ALTER WECHSELN',
    'EASY MODE',
    'TELEPORTATION',
    'OKARINA-MELODIEN / EPONA',
    'SHOP – GRATIS',
]

DE_PLAYER_ROWS = [
    'Unendlich Leben',
    'Unendlich Magie',
    'Kein Fallschaden',
    'Unendlich Tauchen',
    'Erhöhte Tauchtiefe (20)',
    'Supersprung',
    'Laufgeschwindigkeit',
    'Noclip & Flugmodus',
]

DE_EQUIP_ROWS = [
    'Unendlich Rubine',
    'Unendlich Bomben',
    'Unendlich Pfeile',
    'Unendlich Steinschleuder-Munition',
    'Maximale Geldbörse',
    '100 Skulltula-Symbole',
    'Ein-Treffer-Kill',
    'Schadensmultiplikator',
]


def localized_rows(ci, rows):
    if ci == 0:
        return DE_PLAYER_ROWS[:len(rows)]
    if ci == 1:
        return DE_EQUIP_ROWS[:len(rows)]
    return rows


def page(ci, c, part):
    all_rows = localized_rows(ci, c['rows'])
    rows = all_rows[part * PER:(part + 1) * PER]
    total = (len(all_rows) + PER - 1) // PER
    cat_title = DE_CAT_TITLES[ci] if ci < len(DE_CAT_TITLES) else c['title']
    im, rr, text, line, dot = shell(f'{cat_title}    {part + 1}/{total}', show_flags=False)
    for i, label in enumerate(rows):
        y = RY + i * (RH + RG)
        rr((RX, y, RX + RW, y + RH), 11, CARD)
        if ci == 6:
            dot(RX + 27, y + RH / 2, 19, (14, 19, 29, 255))
            mask_icon(im, melody_bits(part * PER + i), RX + 27, y + RH / 2, 30)
            text(RX + 58, y + 12, label, 20, white)
        elif ci == 7:
            glyph, tint = [
                (0, 0), (0, 1), (0, 2), (1, 5), (1, 1), (2, 2), (2, 3),
                (3, 0), (4, 3), (5, 1), (6, 3), (7, 2), (4, 1), (4, 4),
                (8, 4), (8, 0), (8, 3), (9, 0), (10, 3),
            ][part * PER + i]
            rr((RX + 8, y + 5, RX + 46, y + 43), 9, (74, 79, 91, 255))
            shop_icon(glyph, tint, RX + 27, y + RH / 2, rr, line, dot)
            text(RX + 58, y + 12, label, 20, white)
        else:
            text(RX + 22, y + 12, label, 20, white)
        switch((rr, text, dot), False, RX + SX, y + SY)
    text(26, 608, 'Steuerkreuz: Auswahl / Seite    X: Umschalten    Kreis: Zurück', 17, soft)
    return im


def switch_on():
    im, rr, text, _, dot = canvas(SW, SH)
    switch((rr, text, dot), True, 0, 0)
    return im


def border(w, h):
    im, rr, _, _, _ = canvas(w, h)
    r = 13 if h > 60 else 11
    rr((1, 1, w - 2, h - 2), r, None, (82, 224, 246, 230), 2)
    if h <= 60:
        rr((6, 12, 10, h - 12), 2, blue)
    return im


def message():
    im, rr, text, _, _ = canvas(MW, MH)
    rr((0, 0, MW - 1, MH - 1), 11, (37, 40, 47, 255), (82, 224, 246, 180))
    text(15, 8, 'Hinweis: Diese Zeile benötigt einen EBOOT-Hook und sendet keinen ELF-Speicherwert.', 15, soft)
    return im


def png(im, w, h):
    im = im.resize((w, h), Image.Resampling.LANCZOS).quantize(
        colors=128, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE
    )
    b = BytesIO()
    im.save(b, format='PNG', optimize=True)
    return b.getvalue()


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--output', type=Path, default=ROOT / 'menu_assets.h')
    args = p.parse_args()
    counts = [len(c['rows']) for c in CAT]
    starts = []
    n = 0
    for count in counts:
        starts.append(n)
        n += (count + PER - 1) // PER
    (args.output.parent / 'menu_catalog.h').write_text(
        '/* SPDX-License-Identifier: GPL-3.0-only; generated from menu_catalog.json */\n'
        '#ifndef BGH_MENU_CATALOG_H\n'
        '#define BGH_MENU_CATALOG_H\n'
        f'#define BGH_MENU_ITEMS {len(CAT)}u\n'
        f'#define BGH_ROWS_PER_PAGE {PER}u\n'
        f'#define BGH_DETAIL_PAGES {n}u\n'
        'static const unsigned bgh_row_counts[]={' + ','.join(map(str, counts)) + '};\n'
        'static const unsigned bgh_page_starts[]={' + ','.join(map(str, starts)) + '};\n'
        '#endif\n',
        encoding='utf-8',
    )
    result = [
        '/* SPDX-License-Identifier: GPL-3.0-only */',
        '/* Generated real in-game UI textures (DE primary + V0.3.0 reference layout). */',
        '#ifndef BGH_MENU_ASSETS_H',
        '#define BGH_MENU_ASSETS_H',
        '#include "menu_catalog.h"',
    ]
    for k, v in dict(
        MENU_W=W, MENU_H=H, CARD_X=X, CARD_Y=Y, CARD_W=CW, CARD_H=CH, CARD_GX=GX, CARD_GY=GY,
        ROW_X=RX, ROW_Y=RY, ROW_W=RW, ROW_H=RH, ROW_GY=RG, MSG_X=MX, MSG_Y=MY, MSG_W=MW, MSG_H=MH,
        SWITCH_X=SX, SWITCH_Y=SY, SWITCH_W=SW, SWITCH_H=SH,
    ).items():
        result.append(f'#define BGH_{k} {v}')
    imgs = [
        ('base', home(), W, H),
        ('selection', border(CW, CH), CW, CH),
        ('row', border(RW, RH), RW, RH),
        ('blocked', message(), MW, MH),
        ('on', switch_on(), SW, SH),
    ]
    for ci, c in enumerate(CAT):
        for part in range((counts[ci] + PER - 1) // PER):
            imgs.append((f'page{starts[ci] + part}', page(ci, c, part), W, H))
    total = 0
    for name, im, w, h in imgs:
        data = png(im, w, h)
        total += len(data)
        print(name, len(data))
        result.append(f'static const unsigned char bgh_png_{name}[] = {{')
        for i in range(0, len(data), 16):
            result.append('    ' + ','.join(f'0x{x:02x}' for x in data[i:i + 16]) + ',')
        result.append('};')
    result.append('struct bgh_asset {const char* name;const unsigned char* bytes;unsigned size;};')
    result.append('static const struct bgh_asset bgh_assets[]={')
    for name, *_ in imgs:
        result.append(f'{{"{name}.png",bgh_png_{name},sizeof bgh_png_{name}}},')
    result += ['};', '#endif']
    args.output.write_text('\n'.join(result) + '\n', encoding='utf-8')
    print('Total PNG bytes', total)


if __name__ == '__main__':
    main()
