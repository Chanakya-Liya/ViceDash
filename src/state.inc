// Speedometer: what a design is given to draw each frame, and the small helpers designs share.
// Part of speedometer.cpp. Speeds, distances and heights come in the units the game is set to (Settings: metric
// or imperial; Speedometer.ini units= overrides it): km/h, km and m, or mph, miles and feet.
struct Readout {
    const VehicleInfo* info = &kUnknown;
    int design = D_SEDAN, era = MODERN;
    uint32_t accent = 0;             // the vehicle's own colour (the super cars, fire, ambulance), 0 for none
    bool imperial = false;
    const char* unit = "km/h";       // the speed's unit, and in capitals
    const char* UNIT = "KM/H";
    const char* dist = "km";         // trip distances
    const char* height = "m";        // altitude
    float spd = 0;                   // speed, smoothed: for digits
    float spdG = 0;                  // the same for needles and bars, with the start-up sweep
    float dialMax = 260;             // the top of the speed dial
    float kmh = 0;                   // the speed in km/h whatever the units (for knots, Mach)
    bool hasRpm = false;             // RPM and gear read from the engine (cars and motorbikes, 1.0.2.1)
    float rpm = 0, rpmG = 0, rpmMax = 8000, redline = 7000, idle = 800;
    int gear = 0, gears = 0;         // -1 reverse, 0 neutral, 1..; forward gears
    bool shift = false;              // at the redline below top gear
    float heading = 0;               // compass degrees, 0 north, clockwise
    float course = 0;                // the way it's moving (course over ground), the same
    float x = 0, y = 0;              // where it is (metres east and north)
    float alt = 0;                   // height above the sea (m or ft)
    bool hasAgl = false;
    float agl = 0;                   // height above the ground (aircraft; m or ft)
    float climb = 0, climbMax = 10;  // climbing (m/s, or ft/min); a climb dial's end
    const char* climbUnit = "m/s";
    bool hasTilt = false;
    float pitch = 0, roll = 0;       // degrees: nose up, right side down
    float accelG = 0;                // speeding up (braking below 0), in g
    float peak = 0, trip = 0;        // top speed and distance covered since getting in
    float inside = 0;                // seconds since getting in
    float leanL = 0, leanR = 0;      // furthest lean each way since getting in (motorbikes)
    bool hasClock = false;
    int hour = 12, minute = 0;       // the game's clock
    bool hasHealth = false;
    float health = 1000;             // the engine's, 1000 new
    double now = 0;
};

// The eras' touches: the colour lit text and needles take, an accent, a face, and a numeral font.
struct EraLook { uint32_t lit, dim, accent, face, glow; int font; };
const EraLook kEraLooks[ERA_COUNT] = {
    {0xF2E4C2FF, 0x9C8C6CFF, 0xD8B46AFF, 0xEFE6CFFF, 0xFFD89A38, F_SERIF},  // classic: ivory, brass, serif
    {0xFFB23CFF, 0x7A5520FF, 0xFF6A1AFF, 0x141010FF, 0xFF9A2A40, F_COND},   // retro: amber, orange, condensed
    {0x9AD8FFFF, 0x4A6A88FF, 0x3D8BFFFF, 0x0A1424FF, 0x3D8BFF40, F_SEMI},   // y2k: ice blue light
    {0xF4F7FBFF, 0x8C96A8FF, 0x2EC5FFFF, 0x0A0D12FF, 0x2EC5FF30, F_UI},     // modern: white, the design's accent
};
inline const EraLook& eraOf(const Readout& r) { return kEraLooks[r.era < 0 || r.era >= ERA_COUNT ? MODERN : r.era]; }
inline uint32_t accentOr(const Readout& r, uint32_t own) { return r.accent ? r.accent : own; }

// 0..1 through a repeating PERIOD of seconds, for blinking and pulsing
float phase(const Readout& r, float period) {
    const double t = r.now / double(period);
    return float(t - double((long long)t));
}
inline bool blink(const Readout& r, float hz) { return phase(r, 1.f / hz) < 0.5f; }
inline float pulse(const Readout& r, float hz) { return 0.5f + 0.5f * sinf_(phase(r, 1.f / hz) * kTwoPi); }

inline float rpmFrac(const Readout& r) { return r.hasRpm ? r.rpmG / r.rpmMax : 0.f; }
inline float redFrac(const Readout& r) { return r.hasRpm ? r.redline / r.rpmMax : 2.f; }
inline float speedFrac(const Readout& r) { return r.spdG / r.dialMax; }
// what a rev bar shows: the revs where they can be read, else the speed
inline float revOrSpeed(const Readout& r) { return r.hasRpm ? rpmFrac(r) : speedFrac(r); }

void speedStr(Str& s, const Readout& r, int width = 0, char pad = ' ') { s.num(iround(r.spd), width, pad); }
void gearStr(Str& s, const Readout& r) {
    if (!r.hasRpm) s.add('-');
    else if (r.gear < 0) s.add('R');
    else if (r.gear == 0) s.add('N');
    else s.num(r.gear);
}
void rpmStr(Str& s, const Readout& r) { s.num(iround(r.rpm / 10.f) * 10); }
void headingStr(Str& s, float deg) { s.add(compassPoint(deg)).add(' ').num(iround(deg) % 360, 3, '0'); }
void clockStr(Str& s, const Readout& r) {
    if (r.hasClock) s.clock(r.hour, r.minute);
    else s.add("--:--");
}
void elapsedStr(Str& s, float seconds) {  // m:ss, or h:mm:ss past an hour
    const int t = int(seconds);
    if (t >= 3600) s.num(t / 3600).add(':').num(t / 60 % 60, 2, '0').add(':').num(t % 60, 2, '0');
    else s.num(t / 60).add(':').num(t % 60, 2, '0');
}
void tripStr(Str& s, const Readout& r, bool unit = true) {
    s.fix(r.trip, r.trip < 100.f ? 1 : 0);
    if (unit) s.add(' ').add(r.dist);
}
void altStr(Str& s, const Readout& r, bool unit = true) {
    s.num(iround(r.alt));
    if (unit) s.add(' ').add(r.height);
}
inline float knots(const Readout& r) { return r.kmh / 1.852f; }

// The vehicle's name, where a design puts it (Speedometer.ini show_name=0 leaves it out).
void nameTag(const Pen& p, const Readout& r, float u, float v, float size, uint32_t c, int align, int font,
             bool shadow = true) {
    if (!g_showName || !r.info->name[0]) return;
    if (shadow) p.textMidS(r.info->name, u, v, size, c, align, font);
    else p.textMid(r.info->name, u, v, size, c, align, font);
}
// The engine's warning: amber when it's hurt, red (blinking) when it's about to go.
void engineLamp(const Pen& p, const Readout& r, float cu, float cv, float size) {
    if (!r.hasHealth || r.health >= 400.f) return;
    const bool bad = r.health < 100.f;
    if (bad && !blink(r, 2.f)) return;
    p.textMid("ENGINE", cu, cv, size, bad ? 0xFF3030FF : 0xFFB000FF, 1, F_COND);
}
