"""Genera el pack de iconos navideños (estilo GD) en formato de spritesheet de More Icons.

Cada icono se dibuja a resolución UHD y se exporta en -uhd, -hd y SD, con su .plist.
El dibujo va en la capa "extra" (no se tiñe), así que los colores son fijos.
"""
import math
import sys
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else "resources/icons")
OUT.mkdir(parents=True, exist_ok=True)

K = (12, 12, 16, 255)          # contorno GD
W = (255, 255, 255, 255)
O = 9                          # grosor del contorno a UHD


def rr(d, box, r, fill, outline=K, width=O):
    d.rounded_rectangle(box, r, fill=fill, outline=outline, width=width)


def eyes(d, cx, cy, gap=22, size=16):
    for sx in (-1, 1):
        x = cx + sx * gap
        d.rectangle([x - size // 2, cy - size // 2, x + size // 2, cy + size // 2], fill=W, outline=K, width=5)
        d.rectangle([x - 3, cy - 4, x + 5, cy + 6], fill=K)


def smile(d, cx, cy, w=34):
    d.arc([cx - w // 2, cy - 14, cx + w // 2, cy + 10], 20, 160, fill=K, width=6)


# ---------- cubos (120x120) ----------
def santa():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 10, (220, 36, 44, 255))
    d.rectangle([12, 14, 108, 38], fill=W)
    for x in range(18, 106, 14):
        d.ellipse([x - 6, 30, x + 6, 42], fill=W)
    d.line([12, 40, 108, 40], fill=(205, 215, 230, 255), width=3)
    eyes(d, 60, 62); smile(d, 60, 88)
    rr(d, [5, 5, 115, 115], 10, None)
    return im


def snowman():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 10, (236, 244, 255, 255))
    d.rectangle([12, 82, 108, 98], fill=(34, 160, 72, 255), outline=K, width=4)
    d.rectangle([76, 94, 90, 112], fill=(34, 160, 72, 255), outline=K, width=4)
    for x in (40, 80):
        d.ellipse([x - 8, 34, x + 8, 50], fill=K)
    d.polygon([(56, 56), (64, 56), (92, 66), (60, 70)], fill=(255, 140, 20, 255), outline=K)
    for x in (44, 54, 64, 74):
        d.ellipse([x - 3, 72, x + 3, 78], fill=K)
    rr(d, [5, 5, 115, 115], 10, None)
    return im


def gift():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 10, (40, 170, 90, 255))
    gold = (255, 205, 40, 255)
    d.rectangle([50, 5, 70, 115], fill=gold); d.rectangle([5, 50, 115, 70], fill=gold)
    d.line([50, 5, 50, 115], fill=K, width=4); d.line([70, 5, 70, 115], fill=K, width=4)
    d.line([5, 50, 115, 50], fill=K, width=4); d.line([5, 70, 115, 70], fill=K, width=4)
    d.ellipse([30, 34, 58, 58], fill=gold, outline=K, width=5)
    d.ellipse([62, 34, 90, 58], fill=gold, outline=K, width=5)
    d.ellipse([50, 46, 70, 66], fill=gold, outline=K, width=5)
    rr(d, [5, 5, 115, 115], 10, None)
    return im


def tree():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 10, (18, 70, 46, 255))
    d.polygon([(60, 14), (100, 96), (20, 96)], fill=(46, 180, 80, 255), outline=K, width=6)
    d.rectangle([52, 96, 68, 110], fill=(120, 70, 30, 255), outline=K, width=4)
    for (x, y, c) in [(60, 44, (255, 60, 60)), (46, 70, (60, 140, 255)), (74, 66, (255, 210, 40)),
                      (60, 84, (255, 60, 60)), (36, 88, (255, 210, 40)), (84, 88, (60, 140, 255))]:
        d.ellipse([x - 6, y - 6, x + 6, y + 6], fill=c + (255,), outline=K, width=3)
    star = [(60 + 14 * math.cos(math.radians(-90 + i * 36)) * (1 if i % 2 == 0 else 0.45),
             16 + 14 * math.sin(math.radians(-90 + i * 36)) * (1 if i % 2 == 0 else 0.45)) for i in range(10)]
    d.polygon(star, fill=(255, 220, 40, 255), outline=K)
    rr(d, [5, 5, 115, 115], 10, None)
    return im


def pasa():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 26, (112, 34, 66, 255))
    wr = (78, 20, 44, 255)
    for (a, b, c, e) in [(18, 26, 48, 30), (66, 20, 100, 28), (16, 98, 44, 104), (72, 96, 104, 92), (90, 46, 104, 70)]:
        d.line([a, b, c, e], fill=wr, width=6)
    eyes(d, 60, 52, gap=20, size=20); smile(d, 60, 82, w=40)
    rr(d, [5, 5, 115, 115], 26, None)
    return im


def ola():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    rr(d, [5, 5, 115, 115], 10, (60, 190, 220, 255))
    d.pieslice([14, 8, 110, 70], 180, 360, fill=(140, 230, 245, 255))
    d.arc([14, 8, 110, 70], 180, 330, fill=W, width=10)
    d.ellipse([84, 28, 100, 44], fill=W)
    eyes(d, 60, 66, gap=18, size=16); smile(d, 60, 92)
    rr(d, [5, 5, 115, 115], 10, None)
    return im


# ---------- bola (120x120) ----------
def bauble():
    im = Image.new("RGBA", (120, 120)); d = ImageDraw.Draw(im)
    d.ellipse([6, 12, 114, 118], fill=(220, 36, 44, 255), outline=K, width=O)
    d.rectangle([46, 4, 74, 20], fill=(255, 205, 40, 255), outline=K, width=5)
    d.ellipse([28, 34, 50, 56], fill=(255, 150, 150, 255))
    for x in range(22, 100, 18):
        d.ellipse([x - 4, 62, x + 4, 70], fill=(255, 220, 60, 255))
    return im


# ---------- nave (168x112) ----------
def sleigh():
    im = Image.new("RGBA", (168, 112)); d = ImageDraw.Draw(im)
    gold = (255, 205, 40, 255)
    d.line([10, 98, 150, 98], fill=K, width=14); d.line([10, 98, 150, 98], fill=gold, width=6)
    d.arc([128, 66, 164, 102], 270, 90, fill=K, width=14); d.arc([128, 66, 164, 102], 270, 90, fill=gold, width=6)
    for x in (40, 110):
        d.line([x, 70, x, 98], fill=K, width=8)
    d.polygon([(8, 24), (40, 36), (140, 36), (154, 70), (20, 76)], fill=(214, 30, 40, 255), outline=K, width=O)
    d.line([30, 56, 140, 56], fill=gold, width=6)
    d.ellipse([62, 8, 96, 40], fill=(120, 70, 30, 255), outline=K, width=6)
    return im


# ---------- ovni (152x112) ----------
def ufo():
    im = Image.new("RGBA", (152, 112)); d = ImageDraw.Draw(im)
    d.pieslice([44, 8, 108, 72], 180, 360, fill=(170, 230, 255, 255), outline=K, width=7)
    d.ellipse([6, 38, 146, 92], fill=(46, 160, 80, 255), outline=K, width=O)
    for i, x in enumerate(range(22, 136, 19)):
        c = [(255, 60, 60), (255, 210, 40), (60, 140, 255)][i % 3]
        d.ellipse([x - 7, 58, x + 7, 72], fill=c + (255,), outline=K, width=3)
    return im


# ---------- onda (96x88) ----------
def candy():
    im = Image.new("RGBA", (96, 88)); d = ImageDraw.Draw(im)
    tri = [(6, 6), (90, 44), (6, 82)]
    d.polygon(tri, fill=W)
    mask = Image.new("L", im.size, 0); ImageDraw.Draw(mask).polygon(tri, fill=255)
    stripes = Image.new("RGBA", im.size); sd = ImageDraw.Draw(stripes)
    for x in range(-100, 200, 26):
        sd.polygon([(x, 0), (x + 13, 0), (x - 75, 88), (x - 88, 88)], fill=(220, 36, 44, 255))
    im.paste(stripes, (0, 0), Image.composite(stripes.split()[3], Image.new("L", im.size, 0), mask))
    d = ImageDraw.Draw(im); d.polygon(tri, outline=K, width=8)
    return im


ICONS = {
    "icon": {"xmas_santa": santa, "xmas_muneco": snowman, "xmas_regalo": gift, "xmas_arbol": tree,
             "xmas_pasa": pasa, "xmas_ola": ola},
    "ball": {"xmas_bola": bauble},
    "ship": {"xmas_trineo": sleigh},
    "ufo": {"xmas_ovni": ufo},
    "wave": {"xmas_baston": candy},
}

EMPTY_SUFFIXES = {"icon": ["", "_2", "_glow"], "ball": ["", "_2", "_glow"], "ship": ["", "_2", "_glow"],
                  "ufo": ["", "_2", "_3", "_glow"], "wave": ["", "_2", "_glow"]}


def frame(name, x, y, w, h, sw, sh):
    return (f"<key>{name}</key><dict><key>aliases</key><array/>"
            f"<key>spriteOffset</key><string>{{0,0}}</string>"
            f"<key>spriteSize</key><string>{{{w},{h}}}</string>"
            f"<key>spriteSourceSize</key><string>{{{sw},{sh}}}</string>"
            f"<key>textureRect</key><string>{{{{{x},{y}}},{{{w},{h}}}}}</string>"
            f"<key>textureRotated</key><false/></dict>")


def export(folder, name, img):
    d = OUT / folder
    d.mkdir(parents=True, exist_ok=True)
    for suffix, div in (("-uhd", 1), ("-hd", 2), ("", 4)):
        w, h = max(1, img.width // div), max(1, img.height // div)
        art = img.resize((w, h), Image.LANCZOS)
        atlas = Image.new("RGBA", (w + 6, max(h, 2) + 2))
        atlas.paste(art, (1, 1))
        fname = f"{name}{suffix}"
        atlas.save(d / f"{fname}.png")
        frames = [frame(f"{name}_extra_001.png", 1, 1, w, h, w, h)]
        for s in EMPTY_SUFFIXES[folder]:
            frames.append(frame(f"{name}{s}_001.png", w + 3, 1, 2, 2, w, h))
        plist = ('<?xml version="1.0" encoding="UTF-8"?>\n'
                 '<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n'
                 '<plist version="1.0"><dict><key>frames</key><dict>' + "".join(frames) +
                 '</dict><key>metadata</key><dict><key>format</key><integer>3</integer>'
                 '<key>pixelFormat</key><string>RGBA8888</string><key>premultiplyAlpha</key><false/>'
                 f'<key>realTextureFileName</key><string>{fname}.png</string>'
                 f'<key>size</key><string>{{{atlas.width},{atlas.height}}}</string>'
                 f'<key>textureFileName</key><string>{fname}.png</string></dict></dict></plist>\n')
        (d / f"{fname}.plist").write_text(plist)


preview = Image.new("RGBA", (180 * 10, 180), (40, 60, 120, 255))
i = 0
for folder, items in ICONS.items():
    for name, fn in items.items():
        img = fn()
        export(folder, name, img)
        preview.paste(img, (i * 180 + (180 - img.width) // 2, (180 - img.height) // 2), img)
        i += 1
preview.save(OUT.parent / "preview.png")
print("ok", i)
