"""Rebuild the static plates, indicator skins and type atlas. No match data is read."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ART = Path(__file__).resolve().parent / 'art'
OUT = ART.parents[2] / 'exe/WWFNoMercyRecomp/assets/nmu_hud'
rng = np.random.default_rng(2001)


def font(size, heading=False):
    if heading:
        return ImageFont.truetype(ART / 'BarlowCondensed-Bold.ttf', size)
    face = ImageFont.truetype(ART / 'RobotoCondensed.ttf', size)
    face.set_variation_by_name('Bold')
    return face


def metal(size, stops, grain=1.0):
    """Cold rolled steel, with a fine horizontal grain and sparse tooling marks."""
    w, h = size
    stops = [bytes.fromhex(c) for c in stops]
    y = np.linspace(0, len(stops) - 1, h)
    base = np.stack([np.interp(y, np.arange(len(c)), c) for c in zip(*stops)], -1)
    grit = rng.normal(0, 2.2, (h, w)) + rng.normal(0, 2, (h, 1))
    for scale, strength in ((9, 2.7), (80, 2.1)):
        streaks = rng.normal(0, strength, (h, max(2, w // scale))).astype('f')
        grit += np.asarray(Image.fromarray(streaks).resize(size, Image.Resampling.BILINEAR))
    for _ in range(w * h // 440):
        x, y = rng.integers(w), rng.integers(h)
        grit[y, x:x + rng.integers(4, 41)] += rng.uniform(-22, 20)
    rgb = np.clip(base[:, None, :] + grain * grit[:, :, None], 0, 255)
    return Image.fromarray(rgb.astype('uint8')).convert('RGBA')


def plate(image, points, fill, edge=None):
    d = ImageDraw.Draw(image)
    if isinstance(fill, str):
        d.polygon(points, fill)
    else:
        mask = Image.new('L', image.size)
        ImageDraw.Draw(mask).polygon(points, 255)
        image.paste(fill, mask=mask)
    if edge:
        d.line(points + [points[0]], edge)


def panel():
    size = 1600, 220
    image = Image.new('RGBA', size)
    d = ImageDraw.Draw(image)
    steel = metal(size, ['bfc2c4', '343840', '87898d', '151515', '747980', '202025'])
    field = metal(size, ['343840', '26282c', '17181b', '101012', '202124'], .7)
    red = metal(size, ['e11a1a', 'c40000', '5a0a0a'])
    case = [(0, 30), (26, 4), (1573, 4), (1599, 30), (1599, 174),
            (1557, 216), (42, 216), (0, 174)]
    plate(image, case, '#0A0A0A')
    plate(image, [(4, 32), (29, 8), (1570, 8), (1595, 32), (1595, 172),
                  (1555, 212), (44, 212), (4, 172)], steel, '#858990')
    plate(image, [(10, 37), (34, 14), (1565, 14), (1589, 37), (1589, 169),
                  (1551, 206), (48, 206), (10, 169)], field, '#0a0a0a')
    # Recessed centre bed. Reversed flanges keep both participants equally weighted.
    for mirror in (False, True):
        def part(points, fill, edge=None):
            plate(image, [(1599 - x if mirror else x, y) for x, y in points], fill, edge)
        part([(12, 65), (464, 65), (394, 204), (48, 204), (12, 168)], steel, '#070707')
        part([(12, 66), (458, 66), (389, 202), (49, 202), (12, 166)], field)
        part([(14, 81), (29, 81), (29, 178), (14, 163)], red)
        part([(42, 145), (390, 145), (388, 147), (42, 147)], '#45474b')
        part([(42, 145), (137, 145), (135, 148), (42, 148)], '#c40000')
        part([(425, 190), (761, 190), (754, 197), (422, 197)], '#0a0a0a', '#343840')
        for x in range(437, 751, 9):
            part([(x, 192), (x + 3, 192), (x, 195), (x - 3, 195)], '#393b40')
        part([(47, 206), (764, 206), (758, 211), (52, 211)], red)
        part([(750, 58), (800, 58), (800, 218), (778, 218)], '#0a0a0a')
        part([(755, 62), (776, 62), (794, 213), (781, 213)], steel, '#747980')
        part([(779, 62), (800, 62), (800, 211)], red)
        # Narrow light catch on the shoulder of the housing.
        part([(13, 39), (38, 13), (519, 13), (557, 66), (13, 66)], '#101013')
        part([(13, 39), (38, 13), (501, 13), (528, 53), (13, 53)], steel)
        part([(13, 56), (531, 56), (537, 64), (13, 64)], red)
        for x in (466, 484, 502):
            part([(x, 10), (x + 10, 10), (x + 50, 69), (x + 40, 69)], '#0a0a0a')
        for x in range(225, 446, 12):
            part([(x, 25), (x + 5, 25), (x - 5, 43), (x - 10, 43)], '#141519', '#45464a')
    # Main title, embossed insert and red stripe along its top lip.
    plate(image, [(498, 1), (1101, 1), (1054, 71), (545, 71)], '#090909', '#64666a')
    plate(image, [(507, 5), (1092, 5), (1051, 65), (548, 65)], field, '#54565c')
    plate(image, [(505, 4), (1094, 4), (1091, 8), (508, 8)], '#c40000')
    title = 'RECENT FORM — LAST 5 MATCHES'
    d.text((800, 35), title, font=font(39, True), anchor='mm', fill='#f2f2f2',
           stroke_width=1, stroke_fill='#0a0a0a')
    # The untouched transparent logo sits on a light metal insert, at its original aspect.
    badge = [(7, 29), (32, 4), (202, 4), (164, 78), (7, 78)]
    plate(image, badge, '#0a0a0a')
    silver = metal(size, ['a5a7ab', 'f2f2f2', 'c8c8c8', '808287', '111111'], .6)
    plate(image, [(11, 31), (34, 8), (194, 8), (161, 73), (11, 73)], silver, '#f2f2f2')
    image.alpha_composite(Image.open(ART / 'nmu_logo.png').convert('RGBA').resize(
        (111, 74), Image.Resampling.LANCZOS), (38, 3))
    for i in range(3):
        x = 1419 + 41 * i
        plate(image, [(x, 14), (x + 30, 14), (x + 7, 53), (x - 23, 53)], '#0a0a0a')
        plate(image, [(x + 1, 17), (x + 24, 17), (x + 5, 50), (x - 18, 50)], red)
    for x in (190, 1372, 1562):
        for r, c in ((7, '#161618'), (5, '#87888a'), (4, '#43454a'), (2, '#151515')):
            d.ellipse((x-r, 34-r, x+r, 34+r), fill=c)
    return image


def indicator(colours):
    img = Image.new('RGBA', (60, 74))
    plate(img, [(0, 10), (10, 0), (59, 0), (59, 63), (49, 73), (0, 73)], '#0a0a0a', '#52555b')
    plate(img, [(3, 11), (11, 3), (56, 3), (56, 62), (48, 70), (3, 70)],
          metal(img.size, colours, .7), '#' + colours[0])
    d = ImageDraw.Draw(img)
    d.line((11, 4, 55, 4), '#b3b3b38a')
    d.line((4, 69, 48, 69), '#0a0a0a')
    return img


def atlas():
    # Three sizes, 16 columns of ASCII per face. Each cell has a fixed baseline.
    image = Image.new('L', (16 * 64, 3 * 6 * 72))
    d = ImageDraw.Draw(image)
    for row, (size, baseline) in enumerate([(55, 56), (31, 47), (44, 52)]):
        face = font(size)
        for code in range(33, 127):
            y, x = divmod(code - 32, 16)
            d.text((64 * x + 32, 72 * (6 * row + y) + baseline), chr(code),
                   font=face, anchor='ms', fill=255)
    return image


if __name__ == '__main__':
    OUT.mkdir(exist_ok=True, parents=True)
    panel().save(OUT / 'plate.png')
    atlas().save(OUT / 'type.png')
    for state, colours in {
        'w': ['e11a1a', 'c40000', '940000'],
        'l': ['454953', '343840', '26282c'],
        'd': ['929292', '68696c', '56575a'],
        'nc': ['781818', '5a0a0a', '390707'],
        'empty': ['26282c', '151515', '0a0a0a'],
    }.items():
        indicator(colours).save(OUT / f'{state}.png')
