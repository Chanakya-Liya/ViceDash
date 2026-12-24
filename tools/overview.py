#!/usr/bin/env python3
"""Makes docs/previews/_overview.png: every preview of tests/preview.sh on one labelled sheet, 8 across.

    bash tests/preview.sh build/preview && python3 tools/overview.py build/preview docs/previews/_overview.png
"""
import re
import sys
from PIL import Image, ImageDraw, ImageFont

DESIGNS = ["super", "sports", "muscle", "classic_sports", "sedan", "compact", "suv", "pickup", "offroad", "lowrider",
           "superbike", "sport_bike", "cruiser", "dirt_bike", "scooter", "electric_bike", "bicycle",
           "van", "bus", "semi", "industrial", "police", "ambulance_fire", "military",
           "speedboat", "yacht", "jetski", "small_boat", "helicopter", "prop_plane", "jet", "fighter", "train",
           "super_strip", "super_tripod", "super_chiron", "super_pulse", "super_carbon", "sfb", "alvino"]
LABEL = {"sports": "Sports", "muscle": "Muscle", "classic_sports": "Classic sports", "sedan": "Sedan",
         "compact": "Compact", "suv": "SUV", "pickup": "Pickup", "offroad": "Off-road", "lowrider": "Lowrider",
         "superbike": "Superbike", "sport_bike": "Sport bike", "cruiser": "Cruiser", "dirt_bike": "Dirt bike",
         "scooter": "Scooter", "electric_bike": "E-bike", "bicycle": "Bicycle", "van": "Van", "bus": "Bus",
         "semi": "Truck", "industrial": "Industrial", "police": "Police", "ambulance_fire": "Rescue",
         "military": "Military", "speedboat": "Speedboat", "yacht": "Yacht", "jetski": "Jet ski",
         "small_boat": "Small boat", "helicopter": "Helicopter", "prop_plane": "Prop plane", "jet": "Jet",
         "fighter": "Fighter", "train": "Train"}
ERA_WORD = ["classic look", "retro look", "Y2K look", "modern look"]
EXTRA = {"bike_alvino_aids": "aids lit", "big_bus_stop": "stopped", "air_train_brake": "braking",
         "bike_ebike_regen": "regen"}
GROUPS = ["super_", "bike_sfb", "bike_alvino", "car_", "bike_", "big_", "air_"]
COLS, CW, CH, BAR = 8, 270, 200, 20
CROP = (330, 220, 900, 600)  # the corner of each 900 x 600 preview the speedometer sits in


def main(folder, out):
    vehicles = {}
    for line in open("src/vehicles.inc", encoding="utf-8"):
        m = re.match(r'\{0x[0-9A-F]+ull, (\d+), (\d+), (\d+), \d+, (\d+), 0x[0-9A-F]+u, "(.*)"\},\s+// (\S+)', line)
        if m:
            vehicles[m.group(6)] = (int(m.group(2)), int(m.group(3)), int(m.group(4)), m.group(5))
    cases = re.findall(r'\{"(\w+)", "(\w+)",(?:[^,]*,){16}\s*(-?\d+), (-?\d+), (-?\d+)\}', open("tests/cases.inc").read())
    first = {}
    for i, c in enumerate(cases):
        first.setdefault(c[1], i)
    # by group, then each vehicle's pictures together, in the order of tests/cases.inc
    order = {c[0]: i for i, c in enumerate(cases)}
    cases.sort(key=lambda c: (next(i for i, g in enumerate(GROUPS) if c[0].startswith(g)), first[c[1]], order[c[0]]))
    rows = (len(cases) + COLS - 1) // COLS
    sheet = Image.new("RGB", (COLS * CW, rows * CH), (12, 12, 16))
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("/usr/share/fonts/opentype/inter/Inter-SemiBold.otf", 14)
    for i, (file, model, era, design, units) in enumerate(cases):
        d, e, year, name = vehicles[model]
        d = int(design) if int(design) >= 0 else d
        name = re.sub(r" \(\d{4}\)$", "", name)
        kind = DESIGNS[d]
        bits = []
        if int(era) >= 0:
            bits.append(ERA_WORD[int(era)])
        elif year and year < 2010:
            bits.append(f"{year // 10 % 10}0s")
        if int(units) == 1:
            bits.append("mph")
        if file in EXTRA:
            bits.append(EXTRA[file])
        if kind == "super" or kind.startswith("super_"):
            label = "Super: " + name + "".join(", " + b for b in bits)
        elif kind in ("sfb", "alvino"):
            label = "Special: " + name + "".join(", " + b for b in bits)
        else:
            label = LABEL[kind] + "".join(", " + b for b in bits) + f" ({name})"
        x, y = i % COLS * CW, i // COLS * CH
        pic = Image.open(f"{folder}/{file}.png").convert("RGB").crop(CROP).resize((CW, CH - BAR), Image.LANCZOS)
        sheet.paste(pic, (x, y + BAR))
        draw.text((x + 5, y + 2), label, font=font, fill=(235, 238, 242))
    sheet.save(out)
    print(f"{len(cases)} pictures -> {out}")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
