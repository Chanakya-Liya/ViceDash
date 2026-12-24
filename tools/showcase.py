#!/usr/bin/env python3
"""Makes the README's pictures in docs/showcase: the banner, one sheet for each group of vehicles, and the animation.

    python3 tools/showcase.py

Every speedometer is drawn by the mod's own code through tests/preview.cpp, so these match what the mod draws, on a
made-up background. Needs what tests/preview.sh needs (clang, Pillow, the Inter and DejaVu fonts).
"""
import os
import subprocess
import sys
import tempfile
from multiprocessing import Pool

sys.path.insert(0, "tests")
import render as R
from PIL import Image, ImageDraw, ImageFont

OUT = "docs/showcase"
SECTIONS = {
    "supercars": [("super_tempesta", "Tempesta"), ("super_zorrusso", "Zorrusso"), ("super_emerus", "Emerus"),
                  ("super_furia", "Furia"), ("super_thrax", "Thrax"), ("super_vitello", "Vitello")],
    "cars": [("car_sports", "Sports"), ("car_muscle_modern", "Muscle"), ("car_classic_cream", "Classic sports"),
             ("car_sedan", "Sedan"), ("car_compact", "Compact"), ("car_suv", "SUV"), ("car_pickup", "Pickup"),
             ("car_offroad", "Off-road"), ("car_lowrider", "Lowrider")],
    "bikes": [("bike_alvino", "Alvino V1"), ("bike_sfb1000", "SFB 1000"), ("bike_superbike", "Superbike"),
              ("bike_sport", "Sport bike"), ("bike_cruiser", "Cruiser"), ("bike_dirt", "Dirt bike"),
              ("bike_scooter", "Scooter"), ("bike_ebike", "Electric bike"), ("bike_bicycle", "Bicycle")],
    "working": [("big_van", "Van"), ("big_bus", "Bus"), ("big_semi_retro", "Semi truck"),
                ("big_industrial", "Industrial"), ("big_police", "Police"), ("big_ambulance", "Ambulance"),
                ("big_fire", "Fire engine"), ("big_military", "Military"), ("air_train", "Train")],
    "air-water": [("air_speedboat", "Speedboat"), ("air_yacht", "Yacht"), ("air_jetski", "Jet ski"),
                  ("air_smallboat", "Small boat"), ("air_heli", "Helicopter"), ("air_prop", "Prop plane"),
                  ("air_jet", "Jet"), ("air_fighter", "Fighter")],
    "eras": [("car_muscle_vintage", "Muscle, 1968"), ("car_muscle_retro", "Muscle, 1982"),
             ("car_muscle_modern", "Muscle, today"), ("car_sports_retro", "Sports, 1988"),
             ("car_sports_y2k", "Sports, 1990"), ("car_sports", "Sports, today"),
             ("car_pickup_classic", "Pickup, 1967"), ("car_pickup_y2k", "Pickup, 1995"),
             ("car_pickup", "Pickup, today")],
}
# the banner: preview, centre, width
HERO = [("super_thrax", 205, 470, 290), ("car_muscle_modern", 540, 505, 330), ("bike_alvino", 885, 505, 330),
        ("super_furia", 1255, 485, 370)]
# the animation: name, model, top speed, redline, gears
MOTION = [("zorrusso", "zorrusso", 330, 8000, 7), ("alvino", "alvinov1", 290, 13000, 6),
          ("furia", "furia", 320, 8500, 7), ("dominator", "dominator9", 260, 6200, 6)]
FRAMES, FPS = 72, 16


def text_font(name, px):
    return ImageFont.truetype(R.INTER + name + ".otf", px)


def dusk(w, h):
    """a purple to orange evening sky"""
    stops = [(0, (24, 14, 48)), (.5, (92, 28, 98)), (.8, (205, 62, 112)), (1, (246, 138, 92))]
    line = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / (h - 1)
        for (a, ca), (b, cb) in zip(stops, stops[1:]):
            if t <= b:
                k = (t - a) / (b - a)
                line.putpixel((0, y), tuple(round(p + (q - p) * k) for p, q in zip(ca, cb)))
                break
    return line.resize((w, h)).convert("RGBA")


def cut(job):
    """one preview on nothing, cropped to the speedometer"""
    folder, name, box = job
    if folder != cut.folder:  # texture numbers mean something else in another folder
        R.textures.clear()
        cut.folder = folder
    R.load_fonts(folder)
    R.SS = 3
    R.BG = Image.new("RGBA", (R.CW * R.SS, R.CH * R.SS), (0, 0, 0, 0))
    im = R.paint(folder, f"{folder}/{name}.json")
    return name, im.crop(box or im.getbbox())


cut.folder = None


def fit(im, w, h):
    k = min(w / im.width, h / im.height)
    return im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)


def stick(base, im, cx, cy):
    x, y = round(cx - im.width / 2), round(cy - im.height / 2)
    base.alpha_composite(im, (x, y))


def section(cuts, items, path):
    cols, w, h, gap = 3, 520, 340, 20
    rows = (len(items) + cols - 1) // cols
    out = Image.new("RGBA", (cols * w + (cols + 1) * gap, rows * h + (rows + 1) * gap), (0, 0, 0, 0))
    sky = dusk(w, h * 2).crop((0, 0, w, h))
    mask = Image.new("L", (w * 2, h * 2), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, w * 2 - 1, h * 2 - 1], 44, fill=255)
    mask = mask.resize((w, h), Image.LANCZOS)
    lab = text_font("Inter-SemiBold", 24)
    for i, (name, label) in enumerate(items):
        left = len(items) - i // cols * cols
        shift = (cols - left) * (w + gap) // 2 if left < cols else 0  # a short last row sits in the middle
        x, y = gap + i % cols * (w + gap) + shift, gap + i // cols * (h + gap)
        card = sky.copy()
        stick(card, fit(cuts[name], w - 70, h - 96), w / 2, (h - 46) / 2)
        ImageDraw.Draw(card).text((w / 2, h - 28), label, font=lab, fill=(255, 255, 255, 235), anchor="mm")
        out.paste(card, (x, y), mask)
    out.save(path)


def banner(cuts, path):
    w, h = 1480, 700
    im = dusk(w, h)
    d = ImageDraw.Draw(im)
    d.text((w / 2, 135), "VICEDASH", font=text_font("InterDisplay-BlackItalic", 150), fill="white", anchor="mm")
    d.text((w / 2, 250), "A speedometer for every vehicle in GTA VI", font=text_font("Inter-SemiBold", 38),
           fill=(255, 226, 214), anchor="mm")
    for name, cx, cy, width in HERO:
        stick(im, fit(cuts[name], width, 330), cx, cy)
    im.convert("RGB").save(path)


def motion_cases():
    """each vehicle pulls away through its gears, then brakes"""
    out = ["const Case kCases[] = {"]
    for name, model, top, red, gears in MOTION:
        peak = 0
        for i in range(FRAMES):
            t = i / FRAMES
            f = 1 - (1 - t / .72) ** 2 if t < .72 else (1 - (t - .72) / .28) ** 1.4
            pull = (.62 if t < .4 else .3) if t < .72 else -.9
            kmh = top * .97 * f
            peak = max(peak, kmh)
            place = f * gears * .97
            gear = min(gears, int(place) + 1)
            rpm = red * (.42 + .52 * (place - gear + 1)) if gear > 1 else max(900, red * .94 * place)
            lean = 26 * f if model == "alvinov1" else 0
            out.append(f'{{"{name}_{i:03d}", "{model}", {kmh:.2f}, {rpm:.1f}, {red}, {gear}, {gears}, 60, 12, 0, '
                       f'{lean:.2f}, 0, 0, {pull}f, {peak:.2f}, {3 + t:.2f}, {lean:.2f}, 0, -1, -1, -1}},')
    return "\n".join(out + ["};"])


def animation(pool, folder, path):
    boxes = {}
    for name, *_ in MOTION:
        # one crop for all of a vehicle's frames, so nothing jumps
        boxes[name] = cut((folder, f"{name}_{FRAMES // 2:03d}", (0, 0, 2700, 1800)))[1].getbbox()
    jobs = [(folder, f"{n}_{i:03d}", boxes[n]) for n, *_ in MOTION for i in range(FRAMES)]
    w, h = 400, 250
    small = dict(pool.imap_unordered(shrink, [(j, w - 40, h - 30) for j in jobs], chunksize=4))
    sky = Image.new("RGBA", (w * 2, h * 2), (43, 20, 68, 255))  # flat, to leave the GIF's colours to the dials
    frames = []
    for i in range(FRAMES):
        im = sky.copy()
        for k, (n, *_) in enumerate(MOTION):
            stick(im, small[f"{n}_{i:03d}"], w / 2 + k % 2 * w, h / 2 + k // 2 * h)
        frames.append(im.convert("RGB"))
    # one palette, taken from a few frames together
    pick = Image.new("RGB", (w * 2, h * 2 * 4))
    for k in range(4):
        pick.paste(frames[k * FRAMES // 4 + 5], (0, k * h * 2))
    pal = pick.quantize(255, method=Image.Quantize.MEDIANCUT)
    frames = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    frames[0].save(path, save_all=True, append_images=frames[1:], duration=round(1000 / FPS), loop=0, optimize=False)


def shrink(job):
    spec, w, h = job
    name, im = cut(spec)
    return name, fit(im, w, h)


def preview(folder, cases=None):
    """builds tests/preview.cpp and writes its frames to FOLDER"""
    exe = f"{folder}/preview"
    define = [f'-DSPEEDO_CASES="{cases}"'] if cases else []
    subprocess.run(["clang++", "-std=c++17", "-O1", "-fdeclspec", "-w", "-D__fastcall=", "-D__stdcall=", "-idirafter",
                    "src/compat", "-Isdk/vicehook/inc", "-Isrc", *define, "tests/preview.cpp", "-o", exe], check=True)
    subprocess.run([exe, folder] + (["_"] if cases else []), check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as still, tempfile.TemporaryDirectory() as moving, Pool() as pool:
        preview(still)
        names = {n for items in SECTIONS.values() for n, _ in items} | {h[0] for h in HERO}
        cuts = dict(pool.imap_unordered(cut, [(still, n, None) for n in sorted(names)]))
        banner(cuts, f"{OUT}/banner.png")
        for name, items in SECTIONS.items():
            section(cuts, items, f"{OUT}/{name}.png")
        with open(f"{moving}/motion.inc", "w") as f:
            f.write(motion_cases())
        preview(moving, f"{moving}/motion.inc")
        animation(pool, moving, f"{OUT}/motion.gif")
    print("pictures ->", OUT)


if __name__ == "__main__":
    main()
