// Speedometer: each frame: what's read from the game, then the vehicle's design drawn. Part of speedometer.cpp.
typedef void (*DrawFn)(const Readout&, const Pen&);
struct DesignDef { float w, h; DrawFn draw; };  // its box, in units
const DesignDef kDesigns[DESIGN_COUNT] = {
    {0.36f, 0.15f, drawSuperHex},      {0.40f, 0.19f, drawSports},       {0.44f, 0.235f, drawMuscle},
    {0.44f, 0.20f, drawClassicSports}, {0.42f, 0.17f, drawSedan},        {0.24f, 0.24f, drawCompact},
    {0.42f, 0.19f, drawSuv},           {0.42f, 0.21f, drawPickup},       {0.44f, 0.20f, drawOffroad},
    {0.26f, 0.26f, drawLowrider},      {0.30f, 0.15f, drawSuperbike},    {0.27f, 0.18f, drawSportBike},
    {0.20f, 0.235f, drawCruiser},       {0.22f, 0.14f, drawDirtBike},     {0.24f, 0.15f, drawScooter},
    {0.22f, 0.22f, drawEBike},         {0.18f, 0.20f, drawBicycle},      {0.30f, 0.18f, drawVan},
    {0.40f, 0.15f, drawBus},           {0.46f, 0.20f, drawSemi},         {0.32f, 0.19f, drawIndustrial},
    {0.42f, 0.19f, drawPolice},        {0.36f, 0.18f, drawRescue},       {0.38f, 0.20f, drawMilitary},
    {0.40f, 0.21f, drawSpeedboat},     {0.38f, 0.22f, drawYacht},        {0.24f, 0.14f, drawJetski},
    {0.22f, 0.24f, drawSmallBoat},     {0.46f, 0.19f, drawHelicopter},   {0.36f, 0.24f, drawPropPlane},
    {0.38f, 0.26f, drawJet},           {0.36f, 0.26f, drawFighter},      {0.32f, 0.24f, drawTrain},
    {0.44f, 0.085f, drawSuperStrip},   {0.44f, 0.20f, drawSuperTripod},  {0.42f, 0.235f, drawSuperChiron},
    {0.26f, 0.26f, drawSuperPulse},    {0.27f, 0.27f, drawSuperCarbon},  {0.32f, 0.17f, drawSFB},
    {0.36f, 0.176f, drawAlvino},
};

constexpr float kKmPerMile = 1.609344f, kFeetPerMetre = 3.2808399f;
Entity g_veh;
Vector3 g_lastPos;
double g_lastT = 0, g_lastPosT = 0, g_enterT = 0, g_slowAt = -10, g_unitsAt = -10, g_aspectAt = -10;
float g_measured = 0;  // speed from how far the vehicle moved, m/s
float g_kmh = 0, g_rpm = 0, g_prevKmh = 0, g_accel = 0, g_climb = 0, g_course = 0;
float g_peakKmh = 0, g_tripKm = 0, g_leanL = 0, g_leanR = 0;
int g_rotUnits = 0;    // entity rotations: 0 not known yet (radians assumed), 1 degrees, 2 radians
int g_metric = -2;     // the game's units: -2 not read yet, 1 metric, 0 imperial
bool g_hasClock = false, g_hasHealth = false;
int g_hour = 12, g_minute = 0;
float g_health = 1000;
Readout g_r;

// How far up the dials are swept when you get in: up, a moment at the top, back down (0 when it's off).
float sweepAt(double t) {
    if (!g_sweepOn || t < 0 || t > 1.1) return 0;
    if (t < 0.45) return smoothstep(float(t / 0.45));
    if (t < 0.6) return 1;
    return 1.f - smoothstep(float((t - 0.6) / 0.5));
}
// The top of a speed dial (made in km/h) in mph: rounded up to a tidy mark.
float dialInUnits(float kmh, bool imperial) {
    if (!imperial) return kmh;
    const float d = kmh / kKmPerMile, step = d >= 100.f ? 20.f : 10.f;
    return step * -floorf_(-(d / step - 0.0001f));
}
// km/h, or mph, as Speedometer.ini's units= says; with units=auto, the game's own setting, read once a second
void readUnits(double now) {
    if (g_units >= 0) {
        g_metric = g_units ? 0 : 1;
        return;
    }
    if (now - g_unitsAt < 1.0) return;
    g_unitsAt = now;
    const int m1 = gameFlag(g_metricNative), m2 = gameFlag(g_metric2Native);
    const int m = m1 >= 0 ? m1 : m2 >= 0 ? m2 : 1;  // can't tell: km/h
    if (m == g_metric) return;
    Str s;
    s.add("Speedometer: the game is set to ").add(m ? "metric, showing km/h" : "imperial, showing mph");
    s.add(" (SHOULD_USE_METRIC_MEASUREMENTS ").num(m1).add(", _2 ").num(m2).add(")");
    logLine(s.c());
    if (g_metric != -2) showNotification(m ? "Speedometer: km/h" : "Speedometer: mph");
    g_metric = m;
}
// Entity rotations come in radians on 1.0.2.1; learnt the way Kerosene's spooner learns it, against the heading.
void learnRotUnits(float heading, const Vector3& rot) {
    if (g_rotUnits || !finite(heading) || !finite(rot.z) || fabsf_(heading) < 0.3f) return;
    if (fabsf_(heading) > 6.4f || fabsf_(rot.z) > 6.4f) g_rotUnits = 1;
    else {
        float dz = fabsf_(rot.z - heading);
        if (dz > kPi) dz = fabsf_(dz - kTwoPi);
        if (dz < 0.03f) g_rotUnits = 2;
        else if (fabsf_(wrap180(rot.z - heading * 57.2957795f)) < 1.5f) g_rotUnits = 1;
    }
    if (g_rotUnits) logLine(g_rotUnits == 1 ? "Speedometer: entity rotations are in degrees" : "Speedometer: entity rotations are in radians");
}

// ---- Auto-hide: out of the way of the game's own scenes and screens (Speedometer.ini auto_hide=1) ----------------
// What Kerosene's own speed panel hides by (src/drivetrain.cpp there, in use on 1.0.2.1), and two more:
//  - a camera of the game's scripts is showing, not the gameplay camera or the cinematic one: mod shops, Pay 'n'
//    Spray, cutscenes, and talks that cut to a camera of their own;
//  - the screen is fading out or in, a loading screen is up, or the game is moving the player somewhere;
//  - the game's clock stands still while the scripts still run: the game is paused;
//  - the pause or map button is going down: hidden in that same frame, because the pause menu stops the frames and
//    the overlay would keep showing the last one.
// A signal this build doesn't have is left out. The camera and the clock count only once they've been seen working
// (the gameplay camera rendering, the clock moving), so one that reads wrong can't hide the speedometer for good.
enum HideWhy { H_NONE, H_CAMERA, H_FADE, H_LOADING, H_TELEPORT, H_PAUSED, H_PAUSE_KEY };
const char* const kHideWhy[] = {"", "the game's own camera is showing (a mod shop, Pay 'n' Spray, a cutscene)",
                                "the screen is fading", "a loading screen is up", "the game is moving you",
                                "the game is paused", "the pause menu or the map is opening"};
constexpr uint32_t kInputPause = joaat("INPUT_FRONTEND_PAUSE"), kInputMap = joaat("INPUT_MAP");
bool g_camSeen = false, g_clockMoved = false, g_hideListed = false;
uint32_t g_gameClock = 0;
double g_clockAt = 0, g_frameAt = 0, g_holdUntil = 0, g_camSince = 0, g_whyLoggedAt = -100;
int g_whyLogged = H_NONE;

int hideReason(double now) {
    if (!g_hideListed) {  // once: which signals this build has
        g_hideListed = true;
        Str s;
        s.add("Speedometer: auto-hide reads");
        if (usable(g_gameCamNative)) s.add(" the camera,");
        if (usable(g_fadingOutNative)) s.add(" fades,");
        if (usable(g_loadingNative)) s.add(" loading screens,");
        if (usable(g_teleportNative)) s.add(" teleports,");
        if (usable(g_timerNative)) s.add(" the game clock,");
        if (usable(g_controlNative)) s.add(" the pause and map buttons,");
        s.add(" Esc");
        logLine(s.c());
    }
    // the pause or map button: at once, and a moment more
    const bool key = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0 || controlDown(kInputPause) > 0 || controlDown(kInputMap) > 0;
    if (key) g_holdUntil = now + 0.25;
    if (g_frameAt > 0 && now - g_frameAt > 0.23 && g_holdUntil < now + 0.065) g_holdUntil = now + 0.065;  // back from a stop
    g_frameAt = now;
    // the game's clock: standing still while the scripts run is paused
    uint32_t clock = 0;
    if (gameTimer(&clock) && clock != g_gameClock) {
        if (g_clockAt > 0) g_clockMoved = true;
        g_gameClock = clock;
        g_clockAt = now;
    }
    if (key || now < g_holdUntil) return H_PAUSE_KEY;
    if (gameFlag(g_fadingOutNative) > 0 || gameFlag(g_fadingInNative) > 0) return H_FADE;
    if (gameFlag(g_loadingNative) > 0) return H_LOADING;
    if (gameFlag(g_teleportNative) > 0) return H_TELEPORT;
    if (g_clockMoved && now - g_clockAt > 0.12) return H_PAUSED;
    // a camera of the game's own: held a moment first, so a cut between two cameras doesn't blink it
    const int game = gameFlag(g_gameCamNative);
    if (game > 0) g_camSeen = true;
    if (g_camSeen && game == 0 && gameFlag(g_cineCamNative) <= 0) {
        if (g_camSince <= 0) g_camSince = now;
        if (now - g_camSince >= 0.15) return H_CAMERA;
    } else {
        g_camSince = 0;
    }
    return H_NONE;
}
// Says in ViceHook.log why it hid (not for the pause button, which is plain to see), once per reason and 10 s
void noteHidden(int why, double now) {
    if (why == H_NONE || why == H_PAUSE_KEY) return;
    if (why == g_whyLogged && now - g_whyLoggedAt < 10.0) return;
    g_whyLogged = why, g_whyLoggedAt = now;
    Str s;
    s.add("Speedometer: hidden while ").add(kHideWhy[why]);
    logLine(s.c());
}

void frame() {
    const double now = double(GetTickCount64()) / 1000.0;
    const float dt = g_lastT > 0 ? clampf(float(now - g_lastT), 0.f, 0.25f) : 0.f;
    g_lastT = now;
    if (now - g_aspectAt > 2.0) g_aspectAt = now, updateAspect();
    if (!g_fontsMade) makeFonts();

    bool show = g_on && !flag(IS_SCREEN_FADED_OUT) && !flag(IS_PLAYER_SWITCH_IN_PROGRESS);
    Entity veh;
    if (show) {
        veh = vehicleOf(playerPed());
        show = veh.valid() && exists(veh);
    }
    if (show && g_autoHide) {  // the game's own scene or screen: gone at once, as the game's picture changes at once
        const int why = hideReason(now);
        if (why != H_NONE) {
            noteHidden(why, now);
            g_alpha = 0;
            return;
        }
    }
    g_alpha = clampf(g_alpha + (show ? dt : -dt) / 0.25f, 0.f, 1.f);
    if (!show) {
        if (g_alpha <= 0.f) g_veh = Entity{};
        if (g_alpha <= 0.f || !g_veh.valid()) return;
        veh = g_veh;  // fading out: keep the last picture
        if (!exists(veh)) return;
    }
    Readout& r = g_r;
    r.now = now;
    if (veh != g_veh) {  // a new vehicle
        g_veh = veh;
        r.info = &lookup(modelOf(veh));
        g_kmh = g_rpm = g_prevKmh = g_accel = g_climb = 0;
        g_measured = 0;
        g_lastPosT = 0;
        g_enterT = now;
        g_peakKmh = g_tripKm = g_leanL = g_leanR = 0;
        g_slowAt = -10;
    }
    const int t = r.info->type;
    r.design = g_design >= 0 ? g_design : r.info->design;
    r.era = g_era >= 0 ? g_era : r.info->era;
    r.accent = r.info->accent;
    readUnits(now);
    r.imperial = g_metric == 0;

    // speed: the game's, or measured from position when the game's reads nothing while plainly moving
    const Vector3 pos = coordsOf(veh);
    if (g_lastPosT > 0 && now - g_lastPosT >= 0.2) {
        const float dx = pos.x - g_lastPos.x, dy = pos.y - g_lastPos.y, dz = pos.z - g_lastPos.z;
        const float d = sqrtf_(dx * dx + dy * dy + dz * dz), span = float(now - g_lastPosT);
        if (d / span < 250.f) {  // faster than that is a teleport
            g_measured = d / span;
            g_tripKm += d / 1000.f;
            g_climb += (dz / span - g_climb) * 0.5f;
            if (dx * dx + dy * dy > 0.25f) g_course = wrap360(atan2f_(dx, dy) / kDeg);
        }
        g_lastPos = pos, g_lastPosT = now;
    } else if (g_lastPosT == 0) {
        g_lastPos = pos, g_lastPosT = now;
    }
    float mps = floatOf(GET_ENTITY_SPEED, veh);
    if (!finite(mps) || mps < 0 || mps > 500) mps = g_measured;
    else if (mps < 0.5f && g_measured > 3.f) mps = g_measured;
    g_kmh += (mps * 3.6f - g_kmh) * follow(dt, 0.12f);
    if (g_kmh < 0.3f) g_kmh = 0;
    if (dt > 0) g_accel += (clampf((g_kmh - g_prevKmh) / 3.6f / dt / 9.81f, -3.f, 3.f) - g_accel) * follow(dt, 0.35f);
    g_prevKmh = g_kmh;
    if (g_kmh > g_peakKmh) g_peakKmh = g_kmh;

    // revs and gear (not on a bicycle)
    const Drive d = t == BICYCLE ? Drive{} : readDrive(veh);
    r.hasRpm = d.ok;
    if (d.ok) {
        g_rpm += (d.rpm - g_rpm) * follow(dt, 0.06f);
        r.rpm = g_rpm, r.redline = d.redline, r.idle = d.idle, r.gear = d.gear, r.gears = d.top;
        r.rpmMax = float(int(d.redline / 1000.f + 1.f)) * 1000.f;  // the redline, rounded up a thousand
        r.shift = d.gear > 0 && d.gear < d.top && d.rpm > d.redline * 0.93f;
    } else {
        r.rpm = 0, r.gear = 0, r.gears = 0, r.shift = false;
    }

    // which way, how it's tilted, how high
    float rawHeading = floatOf(GET_ENTITY_HEADING, veh);
    if (!finite(rawHeading)) rawHeading = 0;
    float h = fabsf_(rawHeading) <= 6.3f ? rawHeading / kDeg : rawHeading;  // radians (GTA VI) to degrees
    r.heading = wrap360(360.f - h);  // the game's heading turns anticlockwise from north; a compass clockwise
    Vector3 rot;
    r.hasTilt = rotationOf(veh, &rot) && finite(rot.x) && finite(rot.y);
    if (r.hasTilt) {
        learnRotUnits(rawHeading, rot);
        const float k = g_rotUnits == 1 ? 1.f : 57.2957795f;
        r.pitch = wrap180(rot.x * k) * (g_invPitch ? -1.f : 1.f);
        r.roll = wrap180(rot.y * k) * (g_invRoll ? -1.f : 1.f);
        if (t == BIKE || t == BICYCLE) {
            if (r.roll > g_leanR) g_leanR = r.roll;
            if (-r.roll > g_leanL) g_leanL = -r.roll;
        }
    } else {
        r.pitch = r.roll = 0;
    }
    float agl = 0;
    r.hasAgl = (t == HELI || t == PLANE) && heightOf(veh, &agl) && finite(agl) && agl > -50.f;
    if (now - g_slowAt >= 0.5) {  // the clock and the engine's health, twice a second
        g_slowAt = now;
        g_hasClock = gameClock(&g_hour, &g_minute);
        float hp = 1000;
        g_hasHealth = engineHealthOf(veh, &hp) && finite(hp);
        if (g_hasHealth) g_health = hp;
    }

    // in the units the game is set to
    const float perKmh = r.imperial ? 1.f / kKmPerMile : 1.f, perM = r.imperial ? kFeetPerMetre : 1.f;
    r.unit = r.imperial ? "mph" : "km/h";
    r.UNIT = r.imperial ? "MPH" : "KM/H";
    r.dist = r.imperial ? "mi" : "km";
    r.height = r.imperial ? "ft" : "m";
    r.kmh = g_kmh;
    r.spd = g_kmh * perKmh;
    float dial = dialInUnits(float(g_design >= 0 ? kDesignDial[r.design] : r.info->dial), r.imperial);
    while (r.spd > dial * 1.02f && dial < 2000) dial += dial < 400 ? 20.f : 100.f;  // tuned, or diving
    r.dialMax = dial;
    r.peak = g_peakKmh * perKmh;
    r.trip = g_tripKm * perKmh;
    r.x = pos.x, r.y = pos.y;
    r.alt = pos.z * perM;
    r.agl = agl * perM;
    r.climb = r.imperial ? g_climb * kFeetPerMetre * 60.f : g_climb;  // ft/min, or m/s
    r.climbMax = r.imperial ? 2000.f : 10.f;
    r.climbUnit = r.imperial ? "ft/min" : "m/s";
    r.course = g_course;
    r.accelG = g_accel;
    r.inside = float(now - g_enterT);
    r.leanL = g_leanL, r.leanR = g_leanR;
    r.hasClock = g_hasClock, r.hour = g_hour, r.minute = g_minute;
    r.hasHealth = g_hasHealth && t != BICYCLE, r.health = g_health;
    const float sw = t == BICYCLE ? 0.f : sweepAt(now - g_enterT);
    r.spdG = maxf(r.spd, sw * r.dialMax);
    r.rpmG = r.hasRpm ? maxf(r.rpm, sw * r.rpmMax) : 0.f;

    const DesignDef& dd = kDesigns[r.design];
    const float s = g_scale;
    const float right = 1.f - X(0.030f) - X(g_offX / 1080.f), bottom = 1.f - 0.035f - g_offY / 1080.f;
    dd.draw(r, Pen(right - X(dd.w * s), bottom - dd.h * s, s));
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if ((int)key != g_key || wasDownBefore || isUpNow) return;
    g_on = !g_on;
    saveEnabled();
    showNotification(g_on ? "Speedometer on" : "Speedometer off");
}

void scriptMain() {
    logLine("Speedometer 3.1.1 loaded");
    for (;;) {
        frame();
        scriptWait(0);
    }
}
