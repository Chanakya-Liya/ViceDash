# Paints the draw calls tests/preview.cpp recorded (JSON) into PNGs: the bottom-right corner of a 1080p screen, drawn
# at twice the size and scaled down (the overlay smooths its edges too). Fonts are stand-ins (Inter, DejaVu) for the
# Windows fonts, placed on the Windows fonts' baselines as DirectWrite places them.
#   python3 tests/render.py <json folder> <png folder> [only names with this in them]
import json, os, sys
from PIL import Image, ImageDraw, ImageFont

W, H = 1920, 1080
CW, CH = 900, 600          # the corner kept
SS = 2                     # drawn at twice the size
OX, OY = W - CW, H - CH
INTER = "/usr/share/fonts/opentype/inter/"
DEJAVU = "/usr/share/fonts/truetype/dejavu/"
# font number -> stand-in, the Windows font's ascent (em), how much narrower the Windows font is
BUILTIN = {
    0: (INTER + "Inter-SemiBold.otf", 1.079, 1.0),          # Segoe UI Semibold
    1: (INTER + "InterDisplay-Black.otf", 1.009, 0.80),     # Impact
    2: (INTER + "Inter-Bold.otf", 1.02, 0.80),              # Bahnschrift Bold Condensed
    3: (INTER + "Inter-SemiBold.otf", 1.02, 0.90),          # Bahnschrift SemiBold SemiCondensed
    4: (INTER + "Inter-Light.otf", 1.02, 1.0),              # Bahnschrift Light
    5: (DEJAVU + "DejaVuSerif.ttf", 0.917, 0.92),           # Georgia
}
CUSTOM = {
    ("Segoe UI", 300, 0): (INTER + "Inter-Light.otf", 1.079, 1.0),
    ("Segoe UI", 900, 0): (INTER + "Inter-Black.otf", 1.079, 1.0),
    ("Segoe UI", 900, 1): (INTER + "Inter-BlackItalic.otf", 1.079, 1.0),
    ("Segoe UI", 700, 1): (INTER + "Inter-BoldItalic.otf", 1.079, 1.0),
    ("Georgia", 700, 0): (DEJAVU + "DejaVuSerif-Bold.ttf", 0.917, 0.92),
}
fonts = {}
cache = {}


def load_fonts(folder):
    path = os.path.join(folder, "fonts.txt")
    if os.path.exists(path):
        for line in open(path):
            n, fam, wt, it = line.strip().split("|")
            fonts[int(n)] = CUSTOM.get((fam, int(wt), int(it)), BUILTIN[0])


def font(fid, px):
    spec = fonts.get(fid, BUILTIN.get(fid, BUILTIN[0]))
    k = (spec[0], px)
    if k not in cache:
        cache[k] = ImageFont.truetype(spec[0], max(4, px))
    return cache[k], spec[1], spec[2]


def col(c):
    return ((c >> 24) & 255, (c >> 16) & 255, (c >> 8) & 255, c & 255)


def background():
    im = Image.new("RGBA", (CW * SS, CH * SS))
    d = ImageDraw.Draw(im)
    for y in range(CH * SS):
        t = (y / SS + OY) / H
        d.line([(0, y), (CW * SS, y)], fill=(int(70 + 90 * t), int(92 + 58 * t), int(124 - 44 * t), 255))
    road = [((x - OX) * SS, (y - OY) * SS) for x, y in [(700, H), (1100, 560), (1200, 560), (1900, H)]]
    d.polygon(road, fill=(58, 58, 63, 255))
    return im


BG = background()
textures = {}


def tex(folder, i):
    if i not in textures:
        raw = open(os.path.join(folder, f"tex{i}.raw"), "rb").read()
        w = int.from_bytes(raw[0:4], "little")
        h = int.from_bytes(raw[4:8], "little")
        im = Image.frombuffer("RGBA", (w, h), raw[8:], "raw", "BGRA", 0, 1)
        textures[i] = im.convert("RGBa").convert("RGBA")  # premultiplied in, straight out
    return textures[i]


class Canvas:
    def __init__(self):
        self.im = BG.copy()
        self.clips = []

    def P(self, x, y):  # window fractions -> canvas pixels
        return (x * W - OX) * SS, (y * H - OY) * SS

    def clip_box(self):
        x0, y0, x1, y1 = 0, 0, CW * SS, CH * SS
        for c in self.clips:
            x0, y0, x1, y1 = max(x0, c[0]), max(y0, c[1]), min(x1, c[2]), min(y1, c[3])
        return x0, y0, x1, y1

    def put(self, layer, x, y):
        """composite LAYER with its top left at canvas pixel (x, y), inside the clip"""
        x, y = int(round(x)), int(round(y))
        cx0, cy0, cx1, cy1 = self.clip_box()
        lx0, ly0 = max(cx0, x), max(cy0, y)
        lx1, ly1 = min(cx1, x + layer.width), min(cy1, y + layer.height)
        if lx1 <= lx0 or ly1 <= ly0:
            return
        part = layer.crop((lx0 - x, ly0 - y, lx1 - x, ly1 - y))
        self.im.alpha_composite(part, (int(lx0), int(ly0)))

    def shape(self, pts, draw_fn, pad=2):
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        x0, y0 = int(min(xs)) - pad, int(min(ys)) - pad
        w, h = int(max(xs)) - x0 + pad + 1, int(max(ys)) - y0 + pad + 1
        if w <= 0 or h <= 0 or w > 6000 or h > 6000:
            return
        layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        draw_fn(ImageDraw.Draw(layer), x0, y0)
        self.put(layer, x0, y0)


def gradient(w, h, c1, c2, across):
    a, b = col(c1), col(c2)
    if across:
        line = Image.new("RGBA", (w, 1))
        line.putdata([tuple(int(a[k] + (b[k] - a[k]) * (i / max(1, w - 1))) for k in range(4)) for i in range(w)])
        return line.resize((w, h))
    line = Image.new("RGBA", (1, h))
    line.putdata([tuple(int(a[k] + (b[k] - a[k]) * (i / max(1, h - 1))) for k in range(4)) for i in range(h)])
    return line.resize((w, h))


def paint(folder, src):
    """the frame as an image SS times the size, on whatever BG is"""
    items = json.load(open(src))
    cv = Canvas()
    for it in items:
        k = it["k"]
        if k == "end":
            continue
        if k == "clip":
            x0, y0 = cv.P(it["v"][0], it["v"][1])
            x1, y1 = cv.P(it["v"][0] + it["v"][2], it["v"][1] + it["v"][3])
            cv.clips.append((x0, y0, x1, y1))
            continue
        if k == "unclip":
            if cv.clips:
                cv.clips.pop()
            continue
        v = it["v"]
        if k == "rect":
            x0, y0 = cv.P(v[0], v[1])
            w, h = max(1, round(v[2] * W * SS)), max(1, round(v[3] * H * SS))
            cv.put(Image.new("RGBA", (w, h), col(it["c"])), x0, y0)
        elif k == "line":
            a, b = cv.P(v[0], v[1]), cv.P(v[2], v[3])
            wpx = max(1, round(v[4] * H * SS))
            cv.shape([a, b], lambda d, x0, y0: d.line([(a[0] - x0, a[1] - y0), (b[0] - x0, b[1] - y0)], fill=col(it["c"]), width=wpx), pad=wpx + 2)
        elif k == "poly":
            pts = [cv.P(v[i], v[i + 1]) for i in range(0, len(v), 2)]
            cv.shape(pts, lambda d, x0, y0: d.polygon([(x - x0, y - y0) for x, y in pts], fill=col(it["c"])))
        elif k == "grad":
            x0, y0 = cv.P(v[0], v[1])
            w, h = max(1, round(v[2] * W * SS)), max(1, round(v[3] * H * SS))
            rad, line = v[4] * H * SS, v[5] * H * SS
            g = gradient(w, h, it["c"], it["c2"], it["x"])
            mask = Image.new("L", (w, h), 0)
            md = ImageDraw.Draw(mask)
            md.rounded_rectangle([0, 0, w - 1, h - 1], radius=max(0, rad), fill=255)
            if line > 0:
                inner = max(0, rad - line)
                md.rounded_rectangle([line, line, w - 1 - line, h - 1 - line], radius=inner, fill=0)
            ga = g.getchannel("A")
            from PIL import ImageChops
            g.putalpha(ImageChops.multiply(ga, mask))
            cv.put(g, x0, y0)
        elif k == "img":
            x0, y0 = cv.P(v[0], v[1])
            w, h = max(1, round(v[2] * W * SS)), max(1, round(v[3] * H * SS))
            im = tex(folder, it["id"]).resize((w, h), Image.BILINEAR)
            if it["o"] < 0.999:
                a = im.getchannel("A").point(lambda p: int(p * it["o"]))
                im.putalpha(a)
            cv.put(im, x0, y0)
        elif k == "text":
            px = max(4, round(v[2] * H * SS))
            f, asc, squeeze = font(it["f"], px)
            t = it["t"]
            x, ytop = cv.P(v[0], v[1])
            base = ytop + asc * px
            bb = f.getbbox(t, anchor="ls")
            tw, th = bb[2] - bb[0] + 4, bb[3] - bb[1] + 4
            if tw <= 4 or th <= 4:
                continue
            m = Image.new("L", (tw, th), 0)
            ImageDraw.Draw(m).text((2 - bb[0], 2 - bb[1]), t, font=f, fill=255, anchor="ls")
            adv = f.getlength(t) * squeeze
            if squeeze != 1.0:
                m = m.resize((max(1, round(tw * squeeze)), th), Image.LANCZOS)
            left = x - (adv / 2 if it["a"] == 1 else adv if it["a"] == 2 else 0)
            layer = Image.new("RGBA", m.size, col(it["c"])[:3] + (0,))
            c = col(it["c"])
            layer.putalpha(m.point(lambda p: p * c[3] // 255))
            cv.put(layer, left + (bb[0] - 2) * squeeze, base + bb[1] - 2)
    return cv.im


def render(folder, src, dst):
    paint(folder, src).resize((CW, CH), Image.LANCZOS).convert("RGB").save(dst)


def sheet(folder, names, dst, cols=3, scale=0.5):
    ims = [Image.open(os.path.join(folder, n + ".png")) for n in names]
    if not ims:
        return
    tw, th = int(CW * scale), int(CH * scale)
    rows = (len(ims) + cols - 1) // cols
    out = Image.new("RGB", (cols * tw, rows * (th + 22)), (24, 26, 30))
    d = ImageDraw.Draw(out)
    lab = ImageFont.truetype(INTER + "Inter-SemiBold.otf", 15)
    for i, (n, im) in enumerate(zip(names, ims)):
        x, y = (i % cols) * tw, (i // cols) * (th + 22)
        out.paste(im.resize((tw, th), Image.LANCZOS), (x, y + 22))
        d.text((x + 6, y + 3), n, font=lab, fill=(230, 232, 236))
    out.save(dst)


if __name__ == "__main__":
    src, dst = sys.argv[1], sys.argv[2]
    only = sys.argv[3] if len(sys.argv) > 3 else ""
    load_fonts(src)
    names = []
    for f in sorted(os.listdir(src)):
        if f.endswith(".json") and only in f:
            render(src, os.path.join(src, f), os.path.join(dst, f[:-5] + ".png"))
            names.append(f[:-5])
    sheet(dst, names, os.path.join(dst, "_sheet.png"))
    print(len(names), "drawn")
