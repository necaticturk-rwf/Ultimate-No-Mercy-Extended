"""Generate the design boards from the native compositor's transparent output."""
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
from export import OUT, font

DOC = Path(__file__).resolve().parents[2] / 'docs/nmu_hud'
rng = random.Random(2001)
W, H = 1920, 1080


def stage():
    # Fictional arena built from scratch. No capture, ROM or game assets.
    base = Image.new('RGB', (W, H), '#0a0a0a')
    draw = ImageDraw.Draw(base)
    for y in range(680):
        t = int(30 * y / 680)
        draw.line((0, y, W, y), (9 + t, 10 + t, 12 + t))
    for y, r in [(242, 5), (311, 6), (365, 7), (458, 9), (537, 10), (620, 13)]:
        for x in range(0, W + 40, 2 * r):
            a, b = x + rng.randint(-10, 10), y + rng.randint(-20, 20)
            c = rng.choice(['#121316', '#313335', '#141414', '#282932', '#0b0b0c', '#151515', '#521717'])
            draw.ellipse((a-r, b-r, a+r, b+r), c)
            draw.ellipse((a-2*r, b+r, a+2*r, b+6*r), c)
    for y in (277, 410, 590):
        draw.rectangle((0, y, W, y+16), '#0d0e10')
        draw.line((0, y, W, y), '#414145', 3)
    for x in range(0, W, 48):
        draw.line((x, 144, x+24, 174, x+48, 144), '#33363a', 3)
    for y in (144, 174):
        draw.line((0, y, W, y), '#4a4a4a', 3)
    lights = Image.new('RGBA', base.size)
    lamp = ImageDraw.Draw(lights)
    for x in (178, 252, 326, 780, 854, 1066, 1140, 1594, 1668, 1742):
        lamp.polygon([(x-15, 181), (x+15, 181), ((x+W//2)//2+192, 775),
                      ((x+W//2)//2-192, 775)], (213, 222, 240, 26))
        lamp.ellipse((x-39, 146, x+39, 220), (232, 236, 249, 160))
        draw.ellipse((x-17, 176, x+17, 191), '#f2f2f2')
    glow = lights.filter(ImageFilter.GaussianBlur(34))
    base.paste(glow, mask=glow.getchannel('A'))
    base = base.filter(ImageFilter.GaussianBlur(3))
    d = ImageDraw.Draw(base)
    d.polygon([(373, 636), (1547, 636), (2110, 961), (-190, 961)], '#66696f')
    for y in range(636, 962):
        t = int(125 - 41 * (y - 636) / 326)
        x = 373 - int((y - 636) * 1.74)
        d.line((x, y, W-x, y), (t, t+2, t+6))
    for x in (351, 1569):
        d.rectangle((x-17, 312, x+17, 649), '#101113')
        d.line((x-11, 315, x-11, 647), '#696969', 3)
        d.line((x+13, 313, x+13, 647), '#313236', 5)
    for y in (356, 454, 552):
        for dy, c, weight in [(4, '#210707', 9), (0, '#901010', 8), (-3, '#c44e4e', 2)]:
            d.line((354, y+dy, 960, y+dy+5, 1566, y+dy), c, weight)
            d.line((-6, y+117+dy, 354, y+dy), c, weight+2)
            d.line((1566, y+dy, W+6, y+117+dy), c, weight+2)
        for x in (378, 1542):
            d.rounded_rectangle((x-36, y-24, x+36, y+28), 11, '#101113', '#454549', 3)
            d.line((x-23, y-17, x+22, y-17), '#65656a', 2)
    base = base.filter(ImageFilter.GaussianBlur(2))
    draw = ImageDraw.Draw(base)
    draw.rectangle((58, 58, 64, 118), '#c40000')
    draw.text((82, 50), 'NMU LIVE HUD    /    DESIGN MOCKUP', font=font(35, True), fill='#f2f2f2')
    draw.text((83, 94), 'SYNTHETIC SCENE    •    NO GAMEPLAY', font=font(20), fill='#c8c8c8')
    return base


def layout(panel):
    board = Image.new('RGB', (W, 660), '#151515')
    d = ImageDraw.Draw(board)
    d.text((160, 35), 'RECENT FORM    /    ASSET PLACEMENT', font=font(47, True))
    d.text((160, 99), '1920 × 1080 viewport     /     x 160   y 806     /     1600 × 220 plate     /     54 px bottom margin',
           font=font(27), fill='#c8c8c8')
    board.paste(panel, (160, 236), panel)
    for x, label in [(98, 'ORIGINAL LOGO'), (800, 'STATIC TITLE'), (1480, 'STEEL TRIM')]:
        d.text((160+x, 183), label, font=font(24), anchor='mm')
        d.line((160+x, 206, 160+x, 235), '#e11a1a', 3)
    for x, label in [(205, 'NAME + RECORD'), (595, '5 SLOTS'), (800, 'DIVIDER'), (1005, '5 SLOTS'), (1395, 'NAME + RECORD')]:
        d.line((160+x, 456, 160+x, 486), '#e11a1a', 3)
        d.text((160+x, 511), label, font=font(24), anchor='mm')
    d.text((160, 590), 'DYNAMIC RESULT SKINS', font=font(24), anchor='lm')
    for i, (state, name) in enumerate([('w','WIN'), ('l','LOSS'), ('d','DRAW'), ('nc','NO CONTEST'), ('empty','EMPTY')]):
        img = Image.open(OUT / (state+'.png'))
        x = 506 + i*251
        board.paste(img, (x, 553), img)
        d.text((x+78, 590), name, font=font(24), anchor='lm', fill='#c8c8c8')
    return board


if __name__ == '__main__':
    panel = Image.open(DOC / 'recent_form.png').convert('RGBA')
    scene = stage()
    scene.save(DOC / 'stage.png')
    scene.paste(panel, (160, 806), panel)
    scene.save(DOC / 'mockup_1920x1080.png')
    layout(panel).save(DOC / 'placement.png')
