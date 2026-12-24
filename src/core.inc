// Speedometer: maths, text and the game's natives. Part of speedometer.cpp (one translation unit).

// ============================================================================================================
//  Maths (no C library: build.sh builds with no runtime at all)
// ============================================================================================================
constexpr float kPi = 3.14159265f, kTwoPi = 6.28318531f, kHalfPi = 1.57079633f, kDeg = 0.0174532925f;

inline float fabsf_(float x) { return x < 0 ? -x : x; }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clampf(x, 0.f, 1.f); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline bool finite(float x) { return x == x && x < 3.0e38f && x > -3.0e38f; }
inline int iround(float x) { return int(x < 0 ? x - 0.5f : x + 0.5f); }
float floorf_(float x) {
    float i = float((long long)x);
    return x < i ? i - 1.f : i;
}
inline float fracf(float x) { return x - floorf_(x); }
inline float wrap360(float d) { return d - 360.f * floorf_(d / 360.f); }
inline float wrap180(float d) { return wrap360(d + 180.f) - 180.f; }
float sinf_(float x) {
    x -= kTwoPi * floorf_((x + kPi) / kTwoPi);  // -pi..pi
    if (x > kHalfPi) x = kPi - x;
    else if (x < -kHalfPi) x = -kPi - x;
    const float x2 = x * x;
    return x * (1.f - x2 / 6.f * (1.f - x2 / 20.f * (1.f - x2 / 42.f * (1.f - x2 / 72.f))));
}
inline float cosf_(float x) { return sinf_(x + kHalfPi); }
float sqrtf_(float x) {
    if (!(x > 0)) return 0;
    uint32_t i;
    memcpy(&i, &x, 4);
    i = 0x1FBD1DF5u + (i >> 1);  // a first guess, then Newton
    float y;
    memcpy(&y, &i, 4);
    for (int k = 0; k < 3; ++k) y = 0.5f * (y + x / y);
    return y;
}
float atanf_(float x) {
    const bool inv = fabsf_(x) > 1.f;
    if (inv) x = 1.f / x;
    const float x2 = x * x;
    float r = x * (0.99997726f + x2 * (-0.33262347f + x2 * (0.19354346f + x2 * (-0.11643287f + x2 * (0.05265332f + x2 * -0.01172120f)))));
    if (inv) r = (x > 0 ? kHalfPi : -kHalfPi) - r;
    return r;
}
float atan2f_(float y, float x) {
    if (x > 0) return atanf_(y / x);
    if (x < 0) return atanf_(y / x) + (y >= 0 ? kPi : -kPi);
    return y > 0 ? kHalfPi : y < 0 ? -kHalfPi : 0.f;
}
inline float acosf_(float c) { return atan2f_(sqrtf_(1.f - c * c), c); }  // c in -1..1
float expneg(float x) {  // e^-x for x >= 0, good enough for smoothing
    if (x > 20.f) return 0.f;
    float r = 1.f + x / 64.f;
    for (int i = 0; i < 6; ++i) r *= r;  // (1 + x/64)^64
    return 1.f / r;
}
inline float smoothstep(float t) {
    t = sat(t);
    return t * t * (3.f - 2.f * t);
}
// How far a value moves toward its target in dt seconds with time constant tau.
inline float follow(float dt, float tau) { return dt > 0 ? 1.f - expneg(dt / tau) : 1.f; }

// ============================================================================================================
//  Text with no heap: a fixed buffer to append numbers and strings to
// ============================================================================================================
struct Str {
    char s[128];
    int n = 0;
    Str() { s[0] = 0; }
    Str& add(const char* t) {
        while (*t && n < 127) s[n++] = *t++;
        s[n] = 0;
        return *this;
    }
    Str& add(char c) {
        if (n < 127) s[n++] = c;
        s[n] = 0;
        return *this;
    }
    Str& num(long long v, int width = 0, char pad = ' ') {
        char tmp[24];
        int k = 0;
        const bool neg = v < 0;
        unsigned long long u = neg ? (unsigned long long)(-v) : (unsigned long long)v;
        do { tmp[k++] = char('0' + u % 10); u /= 10; } while (u);
        if (neg) tmp[k++] = '-';
        while (k < width) tmp[k++] = pad;
        while (k) add(tmp[--k]);
        return *this;
    }
    Str& fix(float v, int decimals) {  // v with that many decimals (0 to 3)
        if (!finite(v)) return add('-');
        if (v < 0) add('-'), v = -v;
        const long long scale = decimals >= 3 ? 1000 : decimals == 2 ? 100 : decimals == 1 ? 10 : 1;
        const long long all = (long long)(v * float(scale) + 0.5f);
        num(all / scale);
        if (scale > 1) add('.').num(all % scale, decimals, '0');
        return *this;
    }
    Str& clock(int h, int m) { return num(h, 2, '0').add(':').num(m, 2, '0'); }
    const char* c() const { return s; }
};

int wlen(const wchar_t* s) {
    int n = 0;
    while (s[n]) ++n;
    return n;
}
bool wsame(const wchar_t* a, const wchar_t* b) {  // case-insensitive (ASCII)
    for (;; ++a, ++b) {
        wchar_t x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return false;
        if (!x) return true;
    }
}
bool wsameA(const wchar_t* a, const char* b) {  // the same, against a plain ASCII string
    for (;; ++a, ++b) {
        wchar_t x = *a, y = (unsigned char)*b;
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return false;
        if (!x) return true;
    }
}

// ============================================================================================================
//  Natives (ids from Kerosene's sdk/vicehook/inc/natives.h). Entities and vectors are two cells.
// ============================================================================================================
#ifdef SPEEDO_TEST  // tests/preview.cpp runs on Linux, with no SEH (and never calls into a game)
#define SEH_TRY if (true)
#define SEH_EXCEPT else
#else
#define SEH_TRY __try
#define SEH_EXCEPT __except (EXCEPTION_EXECUTE_HANDLER)
#endif

template <class T> void push(const T& v) {
    uint64_t c[2] = {0, 0};
    memcpy(c, &v, sizeof(T));
    nativePush64(c[0]);
    if (sizeof(T) > 8) nativePush64(c[1]);
}
template <class R> R result() {
    R r;
    memcpy(&r, nativeCall(), sizeof(R));
    return r;
}
constexpr uint64_t PLAYER_PED_ID = 0x6471F11FF69D8A77ull, GET_VEHICLE_PED_IS_USING = 0xE5D157829F6B52FEull,
                   DOES_ENTITY_EXIST = 0xD1F0E9882BD42914ull, GET_ENTITY_MODEL = 0x6DEF2C9A2589560Cull,
                   GET_ENTITY_SPEED = 0x5ACC207E04945AEFull, GET_ENTITY_HEADING = 0x91D0AAF83DCF226Aull,
                   GET_ENTITY_COORDS = 0x6C660BB25792A0F9ull, IS_SCREEN_FADED_OUT = 0x20D007B80AB8D37Full,
                   IS_PLAYER_SWITCH_IN_PROGRESS = 0xAD6886E212DF34E0ull,
                   // the extras some designs show; each checked with nativeExists first and called under SEH,
                   // as Kerosene calls them (the clock, Flip Upright, the spooner, the vehicle health readout)
                   GET_ENTITY_ROTATION = 0x3CD34B701F635079ull, GET_ENTITY_HEIGHT_ABOVE_GROUND = 0x5F709C16F2C4A451ull,
                   GET_CLOCK_HOURS = 0x3D4E6E6637D30DF7ull, GET_CLOCK_MINUTES = 0x47DC2440B1E9DDCEull,
                   GET_VEHICLE_ENGINE_HEALTH = 0xBC4DDF7E6F240053ull,
                   // the game's metric or imperial setting, read only with units=auto in Speedometer.ini (names
                   // from the native database, not yet checked in game: ViceHook.log says what they read)
                   SHOULD_USE_METRIC_MEASUREMENTS = 0xFCB571B66B36854Dull,
                   SHOULD_USE_METRIC_MEASUREMENTS_2 = 0x45ADEEF5A743238Aull,
                   // auto-hide (Speedometer.ini auto_hide): what Kerosene's own speed panel hides by (its
                   // src/drivetrain.cpp), and the loading screen and the game moving the player
                   IS_GAMEPLAY_CAM_RENDERING = 0xB7CB1BED799F158Eull, IS_CINEMATIC_CAM_RENDERING = 0xCE552407408387F8ull,
                   IS_SCREEN_FADING_OUT = 0x184772FFFD0C6410ull, IS_SCREEN_FADING_IN = 0x005D10DBF313339Cull,
                   GET_IS_LOADING_SCREEN_ACTIVE = 0x6F9A64F38E2B40A7ull, IS_PLAYER_TELEPORT_ACTIVE = 0x787C014AF7A11514ull,
                   GET_GAME_TIMER = 0x582C0998B0981713ull, IS_CONTROL_PRESSED = 0x6A8DA5B50C5DE432ull;
// The game's 32-bit name hash (control names, as Kerosene's util::joaat)
constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
        h += uint8_t(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}
Entity playerPed() {
    nativeInit(PLAYER_PED_ID);
    return result<Entity>();
}
Entity vehicleOf(const Entity& ped) {
    nativeInit(GET_VEHICLE_PED_IS_USING);
    push(ped);
    push(0);
    return result<Entity>();
}
bool exists(const Entity& e) {
    nativeInit(DOES_ENTITY_EXIST);
    push(e);
    return (result<uint64_t>() & 0xFF) != 0;
}
uint64_t modelOf(const Entity& e) {  // the full 64-bit model key
    nativeInit(GET_ENTITY_MODEL);
    push(e);
    return result<uint64_t>();
}
float floatOf(uint64_t id, const Entity& e) {
    nativeInit(id);
    push(e);
    return result<float>();
}
Vector3 coordsOf(const Entity& e) {
    nativeInit(GET_ENTITY_COORDS);
    push(e);
    push(0);
    return result<Vector3>();
}
bool flag(uint64_t id) {
    nativeInit(id);
    return (result<uint64_t>() & 0xFF) != 0;
}

// The extras: asked once whether this build has them, and never again after one faults.
struct Extra { uint64_t id; int state; };  // state 0 not asked, 1 usable, -1 not
Extra g_rotationNative = {GET_ENTITY_ROTATION, 0}, g_heightNative = {GET_ENTITY_HEIGHT_ABOVE_GROUND, 0},
      g_hoursNative = {GET_CLOCK_HOURS, 0}, g_minutesNative = {GET_CLOCK_MINUTES, 0},
      g_engineNative = {GET_VEHICLE_ENGINE_HEALTH, 0}, g_metricNative = {SHOULD_USE_METRIC_MEASUREMENTS, 0},
      g_metric2Native = {SHOULD_USE_METRIC_MEASUREMENTS_2, 0}, g_gameCamNative = {IS_GAMEPLAY_CAM_RENDERING, 0},
      g_cineCamNative = {IS_CINEMATIC_CAM_RENDERING, 0}, g_fadingOutNative = {IS_SCREEN_FADING_OUT, 0},
      g_fadingInNative = {IS_SCREEN_FADING_IN, 0}, g_loadingNative = {GET_IS_LOADING_SCREEN_ACTIVE, 0},
      g_teleportNative = {IS_PLAYER_TELEPORT_ACTIVE, 0}, g_timerNative = {GET_GAME_TIMER, 0},
      g_controlNative = {IS_CONTROL_PRESSED, 0};
bool usable(Extra& e) {
    if (!e.state) e.state = nativeExists(e.id) ? 1 : -1;
    return e.state > 0;
}
bool rotationOf(const Entity& e, Vector3* out) {
    if (!usable(g_rotationNative)) return false;
    SEH_TRY {
        nativeInit(GET_ENTITY_ROTATION);
        push(e);
        push(2);
        *out = result<Vector3>();
        return true;
    } SEH_EXCEPT {
        g_rotationNative.state = -1;
        return false;
    }
}
bool heightOf(const Entity& e, float* out) {
    if (!usable(g_heightNative)) return false;
    SEH_TRY {
        nativeInit(GET_ENTITY_HEIGHT_ABOVE_GROUND);
        push(e);
        push(0);
        *out = result<float>();
        return true;
    } SEH_EXCEPT {
        g_heightNative.state = -1;
        return false;
    }
}
bool engineHealthOf(const Entity& e, float* out) {
    if (!usable(g_engineNative)) return false;
    SEH_TRY {
        nativeInit(GET_VEHICLE_ENGINE_HEALTH);
        push(e);
        *out = result<float>();
        return true;
    } SEH_EXCEPT {
        g_engineNative.state = -1;
        return false;
    }
}
bool gameClock(int* h, int* m) {
    if (!usable(g_hoursNative) || !usable(g_minutesNative)) return false;
    SEH_TRY {
        nativeInit(GET_CLOCK_HOURS);
        *h = result<int>();
        nativeInit(GET_CLOCK_MINUTES);
        *m = result<int>();
        return *h >= 0 && *h < 24 && *m >= 0 && *m < 60;
    } SEH_EXCEPT {
        g_hoursNative.state = -1;
        return false;
    }
}
// A yes or no of the game's that takes nothing (the units setting: 1 metric; a camera rendering; the screen fading):
// 1 yes, 0 no, -1 can't tell (this build doesn't have it, or it faulted once).
int gameFlag(Extra& e) {
    if (!usable(e)) return -1;
    SEH_TRY {
        nativeInit(e.id);
        return (result<uint64_t>() & 0xFF) ? 1 : 0;
    } SEH_EXCEPT {
        e.state = -1;
        return -1;
    }
}
// The game's clock in milliseconds (it stands still while the game is paused)
bool gameTimer(uint32_t* out) {
    if (!usable(g_timerNative)) return false;
    SEH_TRY {
        nativeInit(GET_GAME_TIMER);
        *out = uint32_t(result<uint64_t>() & 0xFFFFFFFFull);
        return true;
    } SEH_EXCEPT {
        g_timerNative.state = -1;
        return false;
    }
}
// Whether the player holds one of the game's controls down (pad 0), by the joaat of its name: 1, 0, or -1.
int controlDown(uint32_t control) {
    if (!usable(g_controlNative)) return -1;
    SEH_TRY {
        nativeInit(IS_CONTROL_PRESSED);
        push(0);
        push(control);
        return (result<uint64_t>() & 0xFF) ? 1 : 0;
    } SEH_EXCEPT {
        g_controlNative.state = -1;
        return -1;
    }
}
