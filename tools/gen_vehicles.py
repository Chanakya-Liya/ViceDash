#!/usr/bin/env python3
"""Writes src/vehicles.inc: every GTA VI vehicle model with its type, speedometer design, era and dial range.

Reads Kerosene's data/vehicles.txt (the 327 models, each in the game's own category, many with a model year in
its English name, e.g. "Stallion (1968)"). The model key the game hands back (GET_ENTITY_MODEL) is the low 64 bits
of MurmurHash3_x64_128 (seed 0) of the lower-case model name, as Kerosene documents.

Each model's design comes from tools/subtypes.txt, or else from its game category (CATEGORY_DESIGN below).

    python tools/gen_vehicles.py ..\\Kerosene\\data\\vehicles.txt src\\vehicles.inc [tools\\subtypes.txt]
"""
import re
import sys

MASK = (1 << 64) - 1


def rotl(x, r):
    return ((x << r) | (x >> (64 - r))) & MASK


def fmix(k):
    k ^= k >> 33
    k = (k * 0xFF51AFD7ED558CCD) & MASK
    k ^= k >> 33
    k = (k * 0xC4CEB9FE1A85EC53) & MASK
    k ^= k >> 33
    return k


def murmur3_x64_128_low(data: bytes, seed=0):
    c1, c2 = 0x87C37B91114253D5, 0x4CF5AD432745937F
    h1 = h2 = seed
    n = len(data)
    nblocks = n // 16
    for i in range(nblocks):
        k1 = int.from_bytes(data[i * 16:i * 16 + 8], "little")
        k2 = int.from_bytes(data[i * 16 + 8:i * 16 + 16], "little")
        k1 = (k1 * c1) & MASK; k1 = rotl(k1, 31); k1 = (k1 * c2) & MASK; h1 ^= k1
        h1 = rotl(h1, 27); h1 = (h1 + h2) & MASK; h1 = (h1 * 5 + 0x52DCE729) & MASK
        k2 = (k2 * c2) & MASK; k2 = rotl(k2, 33); k2 = (k2 * c1) & MASK; h2 ^= k2
        h2 = rotl(h2, 31); h2 = (h2 + h1) & MASK; h2 = (h2 * 5 + 0x38495AB5) & MASK
    tail = data[nblocks * 16:]
    k1 = k2 = 0
    t = len(tail)
    for i in range(t - 1, 7, -1):
        k2 ^= tail[i] << ((i - 8) * 8)
    if t > 8:
        k2 = (k2 * c2) & MASK; k2 = rotl(k2, 33); k2 = (k2 * c1) & MASK; h2 ^= k2
    for i in range(min(t, 8) - 1, -1, -1):
        k1 ^= tail[i] << (i * 8)
    if t > 0:
        k1 = (k1 * c1) & MASK; k1 = rotl(k1, 31); k1 = (k1 * c2) & MASK; h1 ^= k1
    h1 ^= n; h2 ^= n
    h1 = (h1 + h2) & MASK; h2 = (h2 + h1) & MASK
    h1 = fmix(h1); h2 = fmix(h2)
    h1 = (h1 + h2) & MASK
    return h1


assert murmur3_x64_128_low(b"player_story000_00") == 0x6B13B6B43F959856, "model key hash"

# Types (must match enum Type in src/table.inc): what the vehicle is, for what can be read from it
CAR, BIKE, BICYCLE, HEAVY, BOAT, HELI, PLANE, TRAIN = range(8)
# Eras (enum Era): from the model year in the vehicle's English name
CLASSIC, RETRO, Y2K, MODERN = range(4)
# Designs (enum Design): one speedometer design each, in this order
DESIGNS = ["super", "sports", "muscle", "classic_sports", "sedan", "compact", "suv", "pickup", "offroad", "lowrider",
           "superbike", "sport_bike", "cruiser", "dirt_bike", "scooter", "electric_bike", "bicycle",
           "van", "bus", "semi", "industrial", "police", "ambulance_fire", "military",
           "speedboat", "yacht", "jetski", "small_boat", "helicopter", "prop_plane", "jet", "fighter", "train",
           "super_strip", "super_tripod", "super_chiron", "super_pulse", "super_carbon", "sfb", "alvino"]
# A model that tools/subtypes.txt doesn't list takes its game category's design
CATEGORY_DESIGN = {
    "Super": "super", "Sports": "sports", "Sports Classics": "classic_sports", "Muscle": "muscle",
    "Coupes & Sedans": "sedan", "SUVs & Pickups": "suv", "Off-Road": "offroad", "Motorcycles & Bicycles": "sport_bike",
    "Emergency & Military": "police", "Helicopters": "helicopter", "Planes": "prop_plane", "Boats": "speedboat",
    "Industrial & Utility": "industrial", "Vans & Buses": "van", "Trailers & Trains": "semi",
}
DESIGN_TYPE = {
    "superbike": BIKE, "sport_bike": BIKE, "cruiser": BIKE, "dirt_bike": BIKE, "scooter": BIKE, "electric_bike": BIKE,
    "sfb": BIKE, "alvino": BIKE, "bicycle": BICYCLE, "bus": HEAVY, "semi": HEAVY, "industrial": HEAVY, "ambulance_fire": HEAVY,
    "military": HEAVY, "speedboat": BOAT, "yacht": BOAT, "jetski": BOAT, "small_boat": BOAT, "helicopter": HELI,
    "prop_plane": PLANE, "jet": PLANE, "fighter": PLANE, "train": TRAIN,
}
# Models whose type isn't their design's: pushed or pedalled, so no engine to read
NAME_TYPE = {"mobilityscooter": BICYCLE, "wheelchair": BICYCLE}
# How far each design's dial goes (km/h)
DESIGN_DIAL = {
    "super": 360, "sports": 320, "muscle": 280, "classic_sports": 260, "sedan": 260, "compact": 200, "suv": 220,
    "pickup": 200, "offroad": 180, "lowrider": 200, "superbike": 320, "sport_bike": 280, "cruiser": 220,
    "dirt_bike": 180, "scooter": 120, "electric_bike": 160, "bicycle": 60, "van": 180, "bus": 140, "semi": 160,
    "industrial": 80, "police": 280, "ambulance_fire": 200, "military": 160, "speedboat": 140, "yacht": 80,
    "jetski": 120, "small_boat": 40, "helicopter": 400, "prop_plane": 400, "jet": 1000, "fighter": 1600, "train": 200,
    "super_strip": 360, "super_tripod": 360, "super_chiron": 500, "super_pulse": 360, "super_carbon": 360, "sfb": 320,
    "alvino": 320,
}
NAME_DIAL = {"mobilityscooter": 20, "wheelchair": 20, "golfcarthotrod": 120, "caddy": 60, "caddy2": 60, "kayak": 20,
             "inflatableflamingo": 20, "inflatabletowring": 20, "rhino": 100, "apc": 140}
# Each super car's own colour, and the emergency services' (0: the design's own)
NAME_ACCENT = {"tempesta": 0xFFC400FF, "zorrusso": 0x7CFF3AFF, "emerus": 0xFF8000FF, "furia": 0xE21B1BFF,
               "thrax": 0x2F7BFFFF, "vitello": 0xB45CFFFF, "firetruk2": 0xFFD200FF, "brigade": 0xFFD200FF,
               "ambulance": 0xFFFFFFFF, "ambulance2": 0xFFFFFFFF}
# Models with no year in their name that are plainly old designs
NAME_ERA = {"wymankitcar": CLASSIC, "duster": CLASSIC, "duster2": RETRO, "mallard": CLASSIC, "zombieb": RETRO}


def era_of(year):
    if year < 1970:
        return CLASSIC
    if year < 1990:
        return RETRO
    if year < 2010:
        return Y2K
    return MODERN


def read_subtypes(path):
    out = {}
    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        model, _, design = line.partition("|")
        model, design = model.strip().lower(), design.strip().lower()
        if design not in DESIGNS:
            sys.exit(f"{path}:{n}: no design called {design!r}")
        out[model] = design
    return out


def main(src, out, subtypes):
    designs = read_subtypes(subtypes)
    rows = []
    seen = set()
    for line in open(src, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        parts = line.split("|")
        if len(parts) < 4 or not parts[3].startswith("title="):
            continue  # versions of a model (police kits, wraps): the base model's row covers them
        cat, model, title = parts[0], parts[1].strip().lower(), parts[3][len("title="):]
        if model in seen:
            continue
        seen.add(model)
        m = re.search(r"\((\d{4})\)\s*$", title)
        year = int(m.group(1)) if m else 0
        design = designs.get(model, CATEGORY_DESIGN.get(cat, "sedan"))
        vtype = NAME_TYPE.get(model, DESIGN_TYPE.get(design, CAR))
        if year:
            era = era_of(year)
        elif model in NAME_ERA:
            era = NAME_ERA[model]
        elif cat == "Sports Classics":
            era = CLASSIC
        else:
            era = MODERN  # GTA VI is set today: a model with no year is a current one
        dial = NAME_DIAL.get(model, DESIGN_DIAL[design])
        accent = NAME_ACCENT.get(model, 0)
        key = murmur3_x64_128_low(model.encode())
        rows.append((key, vtype, DESIGNS.index(design), era, dial, year, accent, title.replace('"', "'"), model, design))
    unused = set(designs) - seen
    if unused:
        sys.exit(f"{subtypes} names models the game doesn't have: {', '.join(sorted(unused))}")
    rows.sort()
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Generated by tools/gen_vehicles.py from Kerosene's data/vehicles.txt and tools/subtypes.txt.\n")
        f.write("// Do not edit by hand. key (low 64 bits of MurmurHash3_x64_128 of the model name), type, design, era,\n")
        f.write("// dial km/h, year, accent colour (0: the design's own), name\n")
        for key, vtype, design, era, dial, year, accent, title, model, dname in rows:
            f.write(f'{{0x{key:016X}ull, {vtype}, {design}, {era}, {dial}, {year}, 0x{accent:08X}u, "{title}"}},'
                    f'  // {model} {dname}\n')
    counts = {}
    for r in rows:
        counts[r[9]] = counts.get(r[9], 0) + 1
    print(f"{len(rows)} vehicles -> {out}")
    print("  " + ", ".join(f"{d} {counts.get(d, 0)}" for d in DESIGNS))


if __name__ == "__main__":
    here = __import__("os").path.dirname(__file__)
    main(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else __import__("os").path.join(here, "subtypes.txt"))
