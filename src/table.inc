// Speedometer: every vehicle's design, era and dial (src/vehicles.inc, made by tools/gen_vehicles.py from
// Kerosene's data/vehicles.txt and tools/subtypes.txt). Part of speedometer.cpp.

// What the vehicle is, for what can be read from it
enum Type { CAR, BIKE, BICYCLE, HEAVY, BOAT, HELI, PLANE, TRAIN };
// From the model year in its English name: before 1970, 1970-89, 1990-2009, newer (or no year)
enum Era { CLASSIC, RETRO, Y2K, MODERN, ERA_COUNT, ERA_AUTO = -1 };
// One speedometer design each (the order of tools/gen_vehicles.py DESIGNS)
enum Design {
    D_SUPER, D_SPORTS, D_MUSCLE, D_CLASSIC_SPORTS, D_SEDAN, D_COMPACT, D_SUV, D_PICKUP, D_OFFROAD, D_LOWRIDER,
    D_SUPERBIKE, D_SPORT_BIKE, D_CRUISER, D_DIRT_BIKE, D_SCOOTER, D_ELECTRIC_BIKE, D_BICYCLE,
    D_VAN, D_BUS, D_SEMI, D_INDUSTRIAL, D_POLICE, D_AMBULANCE_FIRE, D_MILITARY,
    D_SPEEDBOAT, D_YACHT, D_JETSKI, D_SMALL_BOAT, D_HELICOPTER, D_PROP_PLANE, D_JET, D_FIGHTER, D_TRAIN,
    D_SUPER_STRIP, D_SUPER_TRIPOD, D_SUPER_CHIRON, D_SUPER_PULSE, D_SUPER_CARBON, D_SFB, D_ALVINO,
    DESIGN_COUNT, DESIGN_AUTO = -1
};
// Speedometer.ini's names for them (style=)
const char* const kDesignNames[DESIGN_COUNT] = {
    "super", "sports", "muscle", "classic_sports", "sedan", "compact", "suv", "pickup", "offroad", "lowrider",
    "superbike", "sport_bike", "cruiser", "dirt_bike", "scooter", "electric_bike", "bicycle",
    "van", "bus", "semi", "industrial", "police", "ambulance_fire", "military",
    "speedboat", "yacht", "jetski", "small_boat", "helicopter", "prop_plane", "jet", "fighter", "train",
    "super_strip", "super_tripod", "super_chiron", "super_pulse", "super_carbon", "sfb", "alvino"};
const char* const kEraNames[ERA_COUNT] = {"classic", "retro", "y2k", "modern"};
// Each design's dial, for a design forced on another vehicle (Speedometer.ini style=)
const uint16_t kDesignDial[DESIGN_COUNT] = {
    360, 320, 280, 260, 260, 200, 220, 200, 180, 200, 320, 280, 220, 180, 120, 160, 60,
    180, 140, 160, 80, 280, 200, 160, 140, 80, 120, 40, 400, 400, 1000, 1600, 200,
    360, 360, 500, 360, 360, 320, 320};

struct VehicleInfo {
    uint64_t key;
    uint8_t type, design, era;
    uint16_t dial;
    uint16_t year;
    uint32_t accent;  // 0xRRGGBBAA, 0 for the design's own
    const char* name;
};
const VehicleInfo kVehicles[] = {
#include "vehicles.inc"
};
const VehicleInfo kUnknown = {0, CAR, D_SEDAN, MODERN, 260, 0, 0, ""};
const VehicleInfo& lookup(uint64_t key) {
    int lo = 0, hi = int(sizeof kVehicles / sizeof kVehicles[0]) - 1;  // sorted by key
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (kVehicles[mid].key == key) return kVehicles[mid];
        if (kVehicles[mid].key < key) lo = mid + 1;
        else hi = mid - 1;
    }
    return kUnknown;
}
