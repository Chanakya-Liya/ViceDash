<p align="center">
  <img src="docs/showcase/banner.png" alt="ViceDash: a speedometer for every vehicle in GTA VI">
</p>

<p align="center">
  <a href="../../releases/latest"><b>Download</b></a> ·
  <a href="#install">Install</a> ·
  <a href="#the-designs">Designs</a> ·
  <a href="#settings-speedometerini">Settings</a> ·
  <a href="#building">Build it yourself</a>
</p>

# ViceDash

A speedometer for GTA VI story mode that matches whatever you're driving. A superbike gets a race display with a lean
meter, a bus gets an amber destination sign, a yacht gets a chart plotter and a fighter jet gets a head-up display.

![Four speedometers accelerating through the gears](docs/showcase/motion.gif)

- **40 designs for 327 vehicles.** Cars, bikes, trucks, boats, aircraft, trains and even bicycles. The six super cars,
  the SFB 1000 and the Alvino V1 each have their own.
- **It fits the year too.** A 1968 muscle car gets cream dials, and an 80s sports car gets amber digits.
- **Speed, RPM and gear.** RPM and gear need Xbox Series build 1.0.2.1. Speed works without it.
- **It gets out of the way.** It hides in mod shops, cutscenes, fades, the pause menu and the map. **End** hides it
  whenever you like.
- **km/h or mph,** any size, and you can use your favourite design on every vehicle.
- **It stands alone.** It's one [ViceHook](https://github.com/0x000NULL/vicehook) plugin and a settings file. Kerosene
  isn't needed.

The mod's files are called `Speedometer.asi` and `Speedometer.ini`. The pictures on this page are drawn by the mod's own
code outside the game, on a made-up background with similar fonts, so they aren't in-game screenshots.

## Install

These steps are for the Vodka launcher.

1. Close the game. In the Vodka launcher, open **Mods → Folders → Open folder**. This is the `mods` folder next to
   `vodka.exe`.
2. If `ViceHook.dll` isn't in it yet, get ViceHook 0.27.0 or newer from
   [its releases page](https://github.com/0x000NULL/vicehook/releases). Run `install.bat -Menu None`, or copy
   `ViceHook.dll` into that folder by hand. Vodka loads it from there by itself. Kerosene isn't needed.
3. Download the zip from the [latest release](../../releases/latest) and unzip it. Copy
   `Speedometer.asi` and `Speedometer.ini` into the `mods` folder, not into a subfolder. When updating, replace the old
   ones.
4. Go back to the launcher so it refreshes the Mods list. Make sure `Speedometer.asi` and `ViceHook.dll` are switched on.
5. Start the game with **Play**, then get in any vehicle. Press **End** to hide or show the speedometer.

These steps follow [Vodka's README](https://github.com/skuza-oss/vodka#mods) and ViceHook's
[docs/INSTALL.md](https://github.com/0x000NULL/vicehook/blob/HEAD/docs/INSTALL.md). If it doesn't appear, check the
launcher's **System → Logs** and `ViceHook.log`. Other emulators work the same way: put the two files in whatever mods
folder holds `ViceHook.dll`.

## The designs

### Super cars

![The six super car speedometers](docs/showcase/supercars.png)

<details>
<summary>What each one shows, with the SFB 1000 and the Alvino V1</summary>

| Vehicle | Design |
|---|---|
| Tempesta | An angular screen with carbon-fibre panels, a slanted rev bar, the gear in a hexagon |
| Zorrusso | A round carbon-fibre dial ringed by a 54-step rev light, the gear at the bottom |
| Emerus | A slim race strip: speed, rev bar, gear, best speed |
| Furia | A yellow rev counter between two angled screens: drive modes, best speed, g-meter, heading, clock |
| Thrax | A brushed-aluminium dial to 500 km/h with rev and power arcs on either side |
| Vitello | Floating arcs round a big speed figure |
| SFB 1000 | Tri-colour stripes, a sweeping rev arc, race mode, and a lean scale that keeps your furthest lean each way |
| Alvino V1 | Principe's race screen in carbon: a round rev counter with the gear in its middle and a lean fan under it, CORSA mode and the tricolore, a stopwatch, a g bar, and the rider aids lit when they'd be at work (TC when it pulls hard, WC on a wheelie, ABS under hard braking, QS on an upshift) |

</details>

### Cars

![Nine car speedometers](docs/showcase/cars.png)

<details>
<summary>What each one shows</summary>

| Type | Design |
|---|---|
| Sports (Comet, Elegy...) | A race data display: a rev bar that flashes at the shift point, a huge gear, best speed. 80s cars get amber seven-segment digits |
| Muscle (Dominator, Stallion...) | Twin big dials on a striped plate, the gear on a shift knob. Cream faces before 1970, black with orange or yellow until 2009, red now |
| Classic sports (Coquette 1964...) | A walnut fascia with chrome-ringed dials, a clock in the middle, a mileage counter and a brass name plate |
| Sedan (Schafter, Emperor...) | A wide virtual cockpit with speed and rev rings, a moving road and PRND. Green VFD in the 80s, blue and red in the 90s |
| Compact (Blista, Chavos...) | A round bubble. Older ones get one chrome-ringed analog dial |
| SUV (Baller...) | A terrain screen: heading tape, pitch and roll pictures, altitude |
| Pickup (Kamacho, Bison...) | Rounded-square gauges with a PRND21 column. 60s pickups get a ribbon speedometer |
| Off-road (Mesa, Bandito...) | A bolted plate with pitch and roll inclinometers, height and heading |
| Lowrider (Chino, Primo...) | A chain-link ring round a candy-paint face with gold figures and a hop meter |

</details>

### Two wheels

![Nine bike speedometers](docs/showcase/bikes.png)

<details>
<summary>What each one shows</summary>

| Type | Design |
|---|---|
| Superbike (Carbon RS, Ragno, Alvino V1) | A dark race display: a rev bar that sweeps up from the left, the speed and gear big, a lean meter with a leaning rider |
| Sport bike (Esskey, Double-T, FCR 1000...) | A white-faced rev counter beside a grey-green LCD with speed, gear, trip and clock |
| Cruiser (Avarus, Sovereign 107...) | A chrome console on the tank: a round speedometer, warning lamps, a small screen. 70s bikes get a cream face and a mileage drum |
| Dirt bike (Sanchez, Manchez, Erode) | A grey-green LCD in an orange rubber surround, with a north arrow and altitude. The Enduro (1972) gets two round pods |
| Scooter (Aphid, Nimbe, Lombike, Boomazoom) | A cream pill with a half-round dial and an ECO leaf that lights when you ride gently |
| Electric bike (Lectro, FAN-E) | A slim ring with a power arc when you speed up and a regen arc when you slow down |
| Bicycle (BMX, Scorcher...) and wheelchair | A handlebar bike computer: speed, trip, time, altitude |

</details>

### Big and working vehicles

![Speedometers for vans, buses, trucks, emergency vehicles, the military and trains](docs/showcase/working.png)

<details>
<summary>What each one shows</summary>

| Type | Design |
|---|---|
| Van (Youga, Burrito, Speedo...) | A half-round speedometer over a strip. Beige 70s plastic, grey 90s with a green LCD, black now |
| Bus | An amber dot-matrix destination sign with the bus's name, the speed in dots, a tachograph bar with the 50 and 80 limits, and a STOP lamp while it's standing |
| Semi truck (Phantom, Hauler, Benson...) | A long panel, walnut in the 80s: rev counter, speedometer, strip compass, clock and an engine health bar |
| Industrial (Bulldozer, Dump, Forklift...) | A yellow steel housing with a hazard strip, a 0-80 dial, an amber rev bar, an hour meter and F/N/R lamps. Tractors are green |
| Police (Police Riot, Ridgway, Stockade) | A navy console under a flashing light bar: a certified speedometer and a traffic radar showing your speed (PATROL), your top speed (FAST) and a sweeping scope |
| Ambulance and fire engine | White with red chevrons (EMS) or red with yellow chevrons (FIRE), a pulsing beacon, the speed big, a response timer |
| Military (APC, Rhino Tank, Crake, Patriot) | A night-vision screen: heading, a sight with a small horizon, grid reference, 24-hour time. Amber on the older ones |

</details>

### Water and air

![Speedometers for boats, helicopters and planes](docs/showcase/air-water.png)

<details>
<summary>What each one shows</summary>

| Type | Design |
|---|---|
| Speedboat | A white gelcoat dash with chrome-ringed dials, knots, and a trim gauge. A compass replaces the rev counter if the engine can't be read |
| Yacht | A chart plotter in a teak frame: heading-up compass rose, speed over ground in knots, course, distance in nautical miles |
| Jet ski (Seashark) | A slanted neon screen with a rising rev bar |
| Small boat (dinghy, kayak, inflatables...) | A compass under a glass dome and the speed on a brass plate |
| Helicopter | Airspeed, attitude and radar altitude, with heading and climb rate |
| Prop plane | The classic six: airspeed, attitude, altimeter, turn, heading, climb. Old planes get brass rims |
| Jet | A glass flight display: horizon, speed and altitude tapes, heading, Mach, climb |
| Fighter (P-996 Lazer) | A green head-up display: pitch ladder, flight path marker, speed and altitude, Mach, bank |
| Train | A cab display with the speed in the needle's white hub, power and brake, distance |

</details>

### The eras

![The same types of vehicle in different years](docs/showcase/eras.png)

The model year in the vehicle's name decides its era: before 1970, the 70s and 80s, 1990 to 2009, or
newer (no year). Each design shows it in its own way: face and needle colours, LCD colours, fonts, wood or plastic.

### The dial's range

The range fits the vehicle: 360 km/h for super cars, 160 for trucks, 1000 for jets, and so on. It grows if
you go faster than the range.

### Every design and variation

<details>
<summary>All the previews on one sheet</summary>

![Every design](docs/previews/_overview.png)

</details>

[tools/subtypes.txt](tools/subtypes.txt) says which vehicle gets which design.

## Units

It shows km/h, kilometres and metres, with climb rates in m/s. Boats also show knots, and the yacht counts nautical
miles. `units=mph` in `Speedometer.ini` switches to mph, miles and feet, with climb rates in ft/min. `units=auto`
follows the game's **Settings → Units of Measurement** instead: when you change the setting, it switches within a
second and shows a notification.

## Hiding by itself

With `auto_hide=1` (the default) it disappears, and comes back once you're driving again, when:

- the game switches to a camera of its own: a mod shop, a Pay 'n' Spray, a cutscene, and any talk that cuts to its own
  camera. The cinematic camera you pick while driving doesn't count, so it stays there;
- the screen fades out or in, a loading screen is up, or the game moves you somewhere;
- the game is paused, or you press the pause or map button (Esc on the keyboard).

These are the same signals Kerosene's own speed panel goes by. `ViceHook.log` says each time why it hid. The game has
no signal for button prompts or dialogue choices on their own, so those only hide it when the game also switches
camera for them.

## Settings (`Speedometer.ini`)

| Key | |
|---|---|
| `enabled` | 1 shows it, 0 hides it. The toggle key changes this for you |
| `toggle_key` | `End` by default. Takes a key name (`Home`, `F11`, `Numpad0`...), a letter or a code like `0x23`. Under Vodka, F5 to F10 and `[` `]` are Vodka's own keys, so avoid them |
| `scale` | Size in percent, 50 to 200 |
| `style` | `auto` gives every vehicle its own design. A design's name (`superbike`, `yacht`, `police`... the full list is in the file) uses that design for every vehicle |
| `era` | `auto` takes the era from the model year. `classic`, `retro`, `y2k` or `modern` forces one |
| `units` | `kmh` (the default) always shows km/h, `mph` always shows mph, `auto` follows the game's setting |
| `auto_hide` | 1 hides it by itself in the game's own scenes and screens (see above). 0 leaves it on screen |
| `show_name` | 1 shows the vehicle's name |
| `startup_sweep` | 1 sweeps the needles and bars to the top and back when you get in |
| `invert_pitch`, `invert_roll` | Set to 1 if the tilt pictures, horizons or lean meter move the wrong way |
| `offset_x`, `offset_y` | Move it left and up, in pixels at 1080p |

## How it works

- **Speed** is the game's own physics speed (`GET_ENTITY_SPEED`), smoothed lightly. If the game ever reads 0 while the
  vehicle is clearly moving, it falls back to the speed measured from the vehicle's position.
- **RPM and gear** are read from the vehicle's engine and gearbox components. This only works on Xbox Series
  **1.0.2.1** (the build Kerosene supports), using the addresses Kerosene's Drivetrain & Sound found. Speedometer only
  reads them and never writes anything. It checks the game build and the code at those addresses first. Every pointer
  goes through ViceHook's `memRead`, and every call into the game is wrapped in SEH, so a vehicle without these
  components just shows no RPM. On any other build you still get speed, and `ViceHook.log` says why RPM is missing.
- **Everything else** comes from the game's natives, each checked once with `nativeExists` and called under SEH:
  heading and position (course, trip, grid reference), tilt (`GET_ENTITY_ROTATION`), height above the ground for
  aircraft, the game clock, engine health (the warning lamp and the truck's engine bar) and, with `units=auto`, the
  units setting (`SHOULD_USE_METRIC_MEASUREMENTS`). If one isn't there, the design leaves that part out.
- **Drawing** goes through ViceHook's overlay: shapes, gradients, clipping, its fonts plus a few Windows fonts, and some
  textures it makes itself (wood, carbon fibre, brushed metal, gelcoat). GTA VI has no script drawing natives.
  Everything is sized from the window's height and aspect ratio, so it keeps its shape at any resolution.
- It hides during loading screens and character switches, and fades in and out as you get in and out. Auto-hide
  (above) reads `IS_GAMEPLAY_CAM_RENDERING`, `IS_CINEMATIC_CAM_RENDERING`, the screen fades, the loading screen,
  `IS_PLAYER_TELEPORT_ACTIVE`, `GET_GAME_TIMER` and the pause and map controls. The camera and the clock only count once
  they've been seen working, so a native that reads wrongly can't hide it for good.

## Building

- **Windows:** double-click `build.bat`. It needs Visual Studio with "Desktop development with C++" and writes
  `bin\Speedometer.asi`. GitHub checks that it compiles on every push, but this build hasn't been tried in the game yet.
- **Linux:** run `bash build.sh`. It needs clang, lld and llvm-dlltool. This build needs no Windows SDK and no C runtime
  (`src/compat` stands in for `<windows.h>`). The `Speedometer.asi` in the releases is built this way.
- **Previews without the game:** run `bash tests/preview.sh`. It runs the plugin against stand-ins for ViceHook and draws
  every case in `tests/cases.inc` as a PNG in `build/preview`. It also checks what auto-hide does with each signal. It needs clang, Python 3 with Pillow, and the Inter and
  DejaVu fonts (`apt install fonts-inter fonts-dejavu`).
- **The pictures on this page:** `python3 tools/showcase.py` redraws `docs/showcase`. It needs the same things as the
  previews.
- **Vehicle table:** `python tools/gen_vehicles.py ..\Kerosene\data\vehicles.txt src\vehicles.inc` rebuilds it from
  Kerosene's vehicle list and `tools/subtypes.txt`.

The source is one translation unit: `src/speedometer.cpp` includes the parts in `src/*.inc`, and the designs are in
the `designs_*.inc` files.

## Status

Version 2 was tried in the game and worked, names included. Version 3.1.1 (the 40 designs and auto-hide) has only
been checked against simulated readings so far. Things to check the first time you play:

- With `units=auto`, the speed switches to mph when the game is set to imperial. Look for
  `Speedometer: the game is set to` in `ViceHook.log`.
- The tilt pictures (SUV, off-road), the aircraft horizons and the bike lean meter move the right way. If one is
  backwards, set `invert_pitch=1` or `invert_roll=1`.
- It disappears in a mod shop and a Pay 'n' Spray, and comes back when you drive out. Look for
  `Speedometer: hidden while` in `ViceHook.log`. If it hides when it shouldn't, set `auto_hide=0`.
- RPM and gear still appear in a car on 1.0.2.1.

## Credits

- Vehicle data, the model-key hash, and the engine and gearbox addresses come from
  [Kerosene](https://github.com/ACDevkit/Kerosene) (MIT). Its Drivetrain & Sound is by Daniel210191 (#211), using
  research from [letilav0/VISE](https://github.com/letilav0/VISE) (MIT).
- The [ViceHook](https://github.com/0x000NULL/vicehook) SDK in `sdk/vicehook` is by Ethan Aldrich (MIT).

## Licence

ViceDash is under the [MIT licence](LICENSE). The licences of the projects above are in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This is an unofficial fan project. It isn't affiliated with or endorsed by Rockstar Games or Take-Two Interactive, and
it contains no game files. GTA VI is a trademark of Take-Two Interactive.
