// Speedometer - a standalone vehicle speedometer for GTA VI story mode, as a ViceHook plugin (Speedometer.asi).
//
// Shows your speed whenever you're in a vehicle, in km/h (or mph: Speedometer.ini), with the engine's RPM and gear
// where the game lets them be read, on a speedometer made for the kind of vehicle you're in: 40 designs, from a
// super car's screen to a bus's destination sign, a yacht's chart plotter and a fighter jet's head-up display. Each
// of the six super cars, the SFB 1000 and the Alvino V1 has its own. The vehicle's model year changes it a little
// (before 1970, the 70s and 80s, 1990 to 2009, newer). tools/subtypes.txt says which vehicle gets which design.
//
// End shows and hides it (Speedometer.ini, beside the .asi, holds the key and the rest of the settings). It hides by
// itself in the game's own scenes and screens: mod shops, Pay 'n' Spray, cutscenes, fades, the pause menu (frame.inc).
//
// Needs only ViceHook (sdk/vicehook, 0.27.0 or newer). Kerosene doesn't need to be installed. Speed is the game's
// own (GET_ENTITY_SPEED); RPM and gear are read from the vehicle's engine and gearbox components the way Kerosene's
// Drivetrain & Sound reads them (src/drivetrain_car.cpp there), on Xbox Series 1.0.2.1 only, read only, every pointer
// read through ViceHook's memRead and every game call under SEH. On any other build, or a vehicle without them, the
// RPM and gear are simply left out.
//
// One translation unit: this file includes the parts below. Builds two ways: build.bat (Visual Studio, the normal
// C runtime) and build.sh (clang on Linux with no runtime at all, SPEEDO_NOCRT), so it uses no C or C++ library
// functions: its own maths, text and string helpers.
#include <windows.h>
#ifndef SPEEDO_NOCRT
#include <string.h>
#endif
#include "main.h"

#ifdef SPEEDO_NOCRT
// What the compiler may call by itself in a build with no C runtime.
extern "C" {
int _fltused = 0;
void* memset(void* d, int c, size_t n) {
    unsigned char* p = (unsigned char*)d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void* memcpy(void* d, const void* s, size_t n) {
    unsigned char* p = (unsigned char*)d;
    const unsigned char* q = (const unsigned char*)s;
    while (n--) *p++ = *q++;
    return d;
}
}
#endif

namespace {
#include "core.inc"              // maths, text, the natives
#include "table.inc"             // every vehicle's design, era and dial
#include "drive.inc"             // RPM and gear
#include "settings.inc"          // Speedometer.ini
#include "gfx.inc"               // drawing: colours, fonts, textures, the pen
#include "widgets.inc"           // dials, needles, bars, digits, instruments
#include "state.inc"             // what a design is given
#include "designs_super.inc"     // the super cars, the SFB 1000 and the Alvino V1
#include "designs_cars.inc"      // sports, muscle, classic, sedan, compact, SUV, pickup, off-road, lowrider
#include "designs_bikes.inc"     // superbike to bicycle
#include "designs_big.inc"       // van, bus, truck, machines, police, rescue, military
#include "designs_air_water.inc" // boats, aircraft, the train
#include "frame.inc"             // each frame
}  // namespace

extern "C" BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        loadSettings();
        scriptRegister(module, scriptMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}

#ifdef SPEEDO_NOCRT
extern "C" BOOL WINAPI _DllMainCRTStartup(HMODULE module, DWORD reason, LPVOID reserved) {
    return DllMain(module, reason, reserved);
}
#endif
