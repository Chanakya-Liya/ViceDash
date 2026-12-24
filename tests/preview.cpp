// Renders what Speedometer draws, without the game: stand-ins for ViceHook record every draw call as JSON, and
// tests/render.py paints them into PNGs. Linux: bash tests/preview.sh [out folder]
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#define SPEEDO_TEST 1
#include "../src/compat/windows.h"
#include "../sdk/vicehook/inc/types.h"
#define VH_API extern "C"
// the game, as a test case sets it
static uint64_t g_id, g_cells[4], g_model = 0;
static float g_mps = 0, g_headingRad = 0, g_x = 0, g_y = 0, g_z = 0, g_pitchRad = 0, g_rollRad = 0, g_aglM = 0, g_hp = 1000;
static int g_hh = 16, g_mm = 20, g_metricSetting = 1;
static const wchar_t* g_iniUnits = nullptr;  // Speedometer.ini's units= line (null: not there)
// what auto-hide reads (tests below): the cameras, a fade, the pause button and Esc, the game's clock
static int g_gameCam = 1, g_cineCam = 0, g_fadingOut = 0, g_pauseBtn = 0, g_esc = 0, g_clockFrozen = 0;
static uint32_t g_frozenClock = 0;
static FILE* g_out = nullptr;
static uint64_t g_ms = 1000;
static std::string g_dir;
VH_API void nativeInit(uint64_t id) { g_id = id; }
VH_API void nativePush64(uint64_t) {}
VH_API BOOL nativeExists(uint64_t) { return 1; }
VH_API uint64_t* nativeCall() {
    memset(g_cells, 0, sizeof g_cells);
    switch (g_id) {
    case 0x6471F11FF69D8A77ull: g_cells[0] = g_cells[1] = 1; break;                     // PLAYER_PED_ID
    case 0xE5D157829F6B52FEull: if (g_model) g_cells[0] = g_cells[1] = g_model; break;  // the vehicle
    case 0xD1F0E9882BD42914ull: g_cells[0] = 1; break;                                  // it exists
    case 0x6DEF2C9A2589560Cull: g_cells[0] = g_model; break;
    case 0x5ACC207E04945AEFull: memcpy(g_cells, &g_mps, 4); break;
    case 0x91D0AAF83DCF226Aull: memcpy(g_cells, &g_headingRad, 4); break;
    case 0x6C660BB25792A0F9ull: { float v[4] = {g_x, g_y, g_z, 0}; memcpy(g_cells, v, 16); break; }
    case 0x3CD34B701F635079ull: {  // rotation: pitch, roll, yaw (radians, as on 1.0.2.1)
        float yaw = g_headingRad > 3.14159265f ? g_headingRad - 6.28318531f : g_headingRad;
        float v[4] = {g_pitchRad, g_rollRad, yaw, 0};
        memcpy(g_cells, v, 16);
        break;
    }
    case 0x5F709C16F2C4A451ull: memcpy(g_cells, &g_aglM, 4); break;
    case 0x3D4E6E6637D30DF7ull: g_cells[0] = (uint64_t)g_hh; break;
    case 0x47DC2440B1E9DDCEull: g_cells[0] = (uint64_t)g_mm; break;
    case 0xBC4DDF7E6F240053ull: memcpy(g_cells, &g_hp, 4); break;
    case 0xFCB571B66B36854Dull: case 0x45ADEEF5A743238Aull: g_cells[0] = (uint64_t)g_metricSetting; break;
    case 0xB7CB1BED799F158Eull: g_cells[0] = (uint64_t)g_gameCam; break;     // IS_GAMEPLAY_CAM_RENDERING
    case 0xCE552407408387F8ull: g_cells[0] = (uint64_t)g_cineCam; break;     // IS_CINEMATIC_CAM_RENDERING
    case 0x184772FFFD0C6410ull: g_cells[0] = (uint64_t)g_fadingOut; break;   // IS_SCREEN_FADING_OUT
    case 0x6A8DA5B50C5DE432ull: g_cells[0] = (uint64_t)g_pauseBtn; break;    // IS_CONTROL_PRESSED
    case 0x582C0998B0981713ull: g_cells[0] = g_clockFrozen ? g_frozenClock : uint32_t(g_ms); break;  // GET_GAME_TIMER
    }
    return g_cells;
}
VH_API void scriptRegister(HMODULE, void (*)()) {}
VH_API void scriptUnregister(HMODULE) {}
VH_API void scriptWait(DWORD) {}
typedef void (*KeyboardHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
VH_API void keyboardHandlerRegister(KeyboardHandler) {}
VH_API void keyboardHandlerUnregister(KeyboardHandler) {}
VH_API void showNotification(const char* s) { fprintf(stderr, "note: %s\n", s); }
VH_API void logLine(const char* s) { fprintf(stderr, "log: %s\n", s); }
VH_API uint32_t getGameVersion() { return 0; }
VH_API void* getGameBase() { return nullptr; }
VH_API BOOL memRead(const void*, void*, size_t) { return 0; }
// fonts: numbered from 64, their names kept for render.py
static std::vector<std::string> g_fontNames;
VH_API int createFont(const char* family, int weight, BOOL italic) {
    char b[160];
    snprintf(b, sizeof b, "%s|%d|%d", family, weight, italic ? 1 : 0);
    for (size_t i = 0; i < g_fontNames.size(); ++i) if (g_fontNames[i] == b) return 64 + int(i);
    g_fontNames.push_back(b);
    return 64 + int(g_fontNames.size()) - 1;
}
// textures: written out for render.py (premultiplied BGRA, as ViceHook takes them)
static int g_texCount = 0;
VH_API int createTextureFromPixels(const uint32_t* bgra, int w, int h) {
    const int id = g_texCount++;
    std::string path = g_dir + "/tex" + std::to_string(id) + ".raw";
    FILE* f = fopen(path.c_str(), "wb");
    fwrite(&w, 4, 1, f);
    fwrite(&h, 4, 1, f);
    fwrite(bgra, 4, size_t(w) * h, f);
    fclose(f);
    return id;
}
static void esc(const char* s) { for (; *s; ++s) { if (*s == '"' || *s == '\\') fputc('\\', g_out); fputc(*s, g_out); } }
VH_API void drawRect(float x, float y, float w, float h, uint32_t c) { if (g_out) fprintf(g_out, "{\"k\":\"rect\",\"v\":[%f,%f,%f,%f],\"c\":%u},\n", x, y, w, h, c); }
VH_API void drawLine(float x1, float y1, float x2, float y2, float w, uint32_t c) { if (g_out) fprintf(g_out, "{\"k\":\"line\",\"v\":[%f,%f,%f,%f,%f],\"c\":%u},\n", x1, y1, x2, y2, w, c); }
VH_API void drawPoly(const float* xy, int n, uint32_t c) {
    if (!g_out) return;
    fprintf(g_out, "{\"k\":\"poly\",\"v\":[");
    for (int i = 0; i < 2 * n; ++i) fprintf(g_out, "%s%f", i ? "," : "", xy[i]);
    fprintf(g_out, "],\"c\":%u},\n", c);
}
VH_API void drawTextFont(const char* s, float x, float y, float size, uint32_t c, int align, int font) {
    if (!g_out) return;
    fprintf(g_out, "{\"k\":\"text\",\"t\":\"");
    esc(s);
    fprintf(g_out, "\",\"v\":[%f,%f,%f],\"c\":%u,\"a\":%d,\"f\":%d},\n", x, y, size, c, align, font);
}
VH_API void drawGradient(float x, float y, float w, float h, uint32_t from, uint32_t to, int across, float radius, float line) {
    if (g_out) fprintf(g_out, "{\"k\":\"grad\",\"v\":[%f,%f,%f,%f,%f,%f],\"c\":%u,\"c2\":%u,\"x\":%d},\n", x, y, w, h, radius, line, from, to, across);
}
VH_API void clipBegin(float x, float y, float w, float h) { if (g_out) fprintf(g_out, "{\"k\":\"clip\",\"v\":[%f,%f,%f,%f]},\n", x, y, w, h); }
VH_API void clipEnd() { if (g_out) fprintf(g_out, "{\"k\":\"unclip\"},\n"); }
VH_API void drawImage(int tex, float x, float y, float w, float h, float opacity) {
    if (g_out) fprintf(g_out, "{\"k\":\"img\",\"id\":%d,\"v\":[%f,%f,%f,%f],\"o\":%f},\n", tex, x, y, w, h, opacity);
}
extern "C" {
DWORD WINAPI GetModuleFileNameW(HMODULE, WCHAR* b, DWORD) { b[0] = 0; return 0; }
unsigned WINAPI GetPrivateProfileIntW(const WCHAR*, const WCHAR*, int d, const WCHAR*) { return d; }
DWORD WINAPI GetPrivateProfileStringW(const WCHAR*, const WCHAR* key, const WCHAR* d, WCHAR* b, DWORD, const WCHAR*) {
    const WCHAR* units = L"units";
    int k = 0; while (key[k] && key[k] == units[k]) ++k;
    if (g_iniUnits && !key[k] && !units[k]) d = g_iniUnits;
    int i = 0; for (; d[i]; ++i) b[i] = d[i]; b[i] = 0; return i; }
BOOL WINAPI WritePrivateProfileStringW(const WCHAR*, const WCHAR*, const WCHAR*, const WCHAR*) { return 1; }
ULONGLONG WINAPI GetTickCount64() { return g_ms; }
DWORD WINAPI GetCurrentProcessId() { return 1; }
SIZE_T WINAPI VirtualQuery(const void*, MEMORY_BASIC_INFORMATION*, SIZE_T) { return 0; }
BOOL WINAPI DisableThreadLibraryCalls(HMODULE) { return 1; }
BOOL WINAPI EnumWindows(WNDENUMPROC, LPARAM) { return 1; }
DWORD WINAPI GetWindowThreadProcessId(HWND, DWORD*) { return 0; }
BOOL WINAPI IsWindow(HWND) { return 0; }
BOOL WINAPI IsWindowVisible(HWND) { return 0; }
int WINAPI GetClassNameW(HWND, WCHAR*, int) { return 0; }
BOOL WINAPI GetClientRect(HWND, RECT*) { return 0; }
SHORT WINAPI GetAsyncKeyState(int vk) { return vk == 0x1B && g_esc ? SHORT(0x8000) : SHORT(0); }
}
#include "../src/speedometer.cpp"

static Drive g_testDrive;
namespace { Drive speedoTestDrive() { return g_testDrive; } }

// One picture: a vehicle, how fast (km/h), its engine (rpm 0: none to read), where it points and how it sits.
struct Case {
    const char* file; const char* model; float kmh; float rpm, red; int gear, top;
    float heading, alt, pitch, roll, agl, climb, accel, peak, trip, leanL, leanR;
    int era, design, units;  // -1: the vehicle's own / the game's
};
uint64_t keyOf(const char* name);
#ifdef SPEEDO_CASES
#include SPEEDO_CASES  // tools/showcase.py: the frames of its animation
#else
#include "cases.inc"
#endif

// Auto-hide: what hides the speedometer and what doesn't (frames of 16 ms; shown means drawn at least half faded in)
static bool runFrames(int n) {
    for (int i = 0; i < n; ++i) { g_ms += 16; frame(); }
    return g_alpha > 0.5f;
}
static int hideTests() {
    int fails = 0;
    auto expect = [&](const char* what, bool got, bool want) {
        fprintf(stderr, "%s auto-hide: %s\n", got == want ? "PASS" : "FAIL", what);
        if (got != want) ++fails;
    };
    g_model = keyOf("alvinov1");
    g_mps = 30.f;
    g_testDrive = Drive{};
    g_era = g_design = g_units = -1;
    g_veh = Entity{}; g_alpha = 0; g_lastT = 0;
    expect("shown while riding", runFrames(60), true);
    g_gameCam = 0;
    expect("a game camera for a moment: still shown", runFrames(5), true);
    expect("a game camera held (mod shop, Pay 'n' Spray, cutscene): hidden", runFrames(10), false);
    g_cineCam = 1;
    expect("the cinematic camera: shown", runFrames(30), true);
    g_cineCam = 0, g_gameCam = 1;
    expect("back to the gameplay camera: shown", runFrames(30), true);
    g_fadingOut = 1;
    expect("the screen fading: hidden at once", runFrames(1), false);
    g_fadingOut = 0;
    expect("after the fade: shown", runFrames(30), true);
    g_clockFrozen = 1, g_frozenClock = uint32_t(g_ms);
    expect("the game's clock still for a moment: still shown", runFrames(3), true);
    expect("the game's clock stopped (paused): hidden", runFrames(10), false);
    g_clockFrozen = 0;
    expect("the clock running again: shown", runFrames(30), true);
    g_esc = 1;
    expect("Esc going down: hidden at once", runFrames(1), false);
    g_esc = 0;
    expect("Esc let go: shown again", runFrames(40), true);
    g_pauseBtn = 1;
    expect("the pause button going down: hidden at once", runFrames(1), false);
    g_pauseBtn = 0;
    expect("the pause button let go: shown again", runFrames(40), true);
    g_autoHide = false, g_gameCam = 0;
    expect("auto_hide=0: shown under a game camera", runFrames(30), true);
    g_autoHide = true;
    g_camSeen = false;
    expect("a gameplay camera never seen rendering: not trusted, shown", runFrames(30), true);
    g_gameCam = 1;
    expect("shown at the end", runFrames(30), true);
    g_model = 0;
    runFrames(30);
    return fails;
}
// Units: km/h unless Speedometer.ini says mph, or auto (the game's own setting)
static int unitsTests() {
    int fails = 0;
    auto kmhWith = [&](const wchar_t* ini, int gameMetric) {  // true: km/h
        g_iniUnits = ini, g_metricSetting = gameMetric;
        loadSettings();
        g_era = g_design = -1;
        g_veh = Entity{}; g_alpha = 0; g_lastT = 0; g_metric = -2; g_unitsAt = -10;
        runFrames(70);
        return g_metric == 1;
    };
    auto expect = [&](const char* what, bool got, bool want) {
        fprintf(stderr, "%s units: %s\n", got == want ? "PASS" : "FAIL", what);
        if (got != want) ++fails;
    };
    g_model = keyOf("alvinov1");
    g_mps = 30.f;
    g_testDrive = Drive{};
    expect("no units line, the game on imperial: km/h", kmhWith(nullptr, 0), true);
    expect("units=kmh, the game on imperial: km/h", kmhWith(L"kmh", 0), true);
    expect("units=something else: km/h", kmhWith(L"knots", 0), true);
    expect("units=mph, the game on metric: mph", kmhWith(L"mph", 1), false);
    expect("units=auto, the game on imperial: mph", kmhWith(L"auto", 0), false);
    expect("units=auto, the game on metric: km/h", kmhWith(L"auto", 1), true);
    g_iniUnits = nullptr, g_metricSetting = 1;
    g_model = 0;
    runFrames(30);
    return fails;
}

int main(int argc, char** argv) {
    g_dir = argc > 1 ? argv[1] : "build/preview";
    const char* only = argc > 2 && argv[2][0] ? argv[2] : nullptr;
    for (const Case& c : kCases) {
        if (only && !strstr(c.file, only)) continue;
        g_model = keyOf(c.model);
        if (!g_model) { fprintf(stderr, "no model %s\n", c.model); return 1; }
        g_mps = c.kmh / 3.6f;
        g_headingRad = (360.f - c.heading) * kDeg;  // the compass heading back to the game's
        if (g_headingRad >= 6.28318531f) g_headingRad -= 6.28318531f;
        g_z = c.alt;
        g_pitchRad = c.pitch * kDeg, g_rollRad = c.roll * kDeg, g_aglM = c.agl;
        g_hh = 16, g_mm = 20, g_hp = 1000;
        g_testDrive = Drive{};
        if (c.rpm > 0) { g_testDrive.ok = true; g_testDrive.rpm = c.rpm; g_testDrive.redline = c.red; g_testDrive.idle = 800; g_testDrive.gear = c.gear; g_testDrive.top = c.top; }
        g_era = c.era; g_design = c.design; g_units = c.units;
        g_veh = Entity{}; g_alpha = 0; g_lastT = 0; g_metric = -2;
        for (int i = 0; i < 100; ++i) {
            g_ms += 16;
            // move along the heading so the trip and the course add up
            const float d = g_mps * 0.016f;
            g_x += d * sinf_(c.heading * kDeg), g_y += d * cosf_(c.heading * kDeg);
            frame();
        }
        g_peakKmh = c.peak > c.kmh ? c.peak : c.kmh;
        g_tripKm = c.trip;
        g_leanL = c.leanL, g_leanR = c.leanR;
        g_accel = c.accel;
        g_climb = c.climb;
        std::string path = g_dir + "/" + c.file + ".json";
        g_out = fopen(path.c_str(), "w");
        fprintf(g_out, "[\n");
        g_ms += 16; frame();
        fprintf(g_out, "{\"k\":\"end\"}]\n");
        fclose(g_out); g_out = nullptr;
        g_model = 0; for (int i = 0; i < 30; ++i) { g_ms += 16; frame(); }
    }
    if (!only) {
        const int fails = hideTests() + unitsTests();
        if (fails) return 1;
    }
    FILE* f = fopen((g_dir + "/fonts.txt").c_str(), "w");
    for (size_t i = 0; i < g_fontNames.size(); ++i) fprintf(f, "%d|%s\n", 64 + int(i), g_fontNames[i].c_str());
    fclose(f);
    return 0;
}
// model name -> key, read from the generated table's comments
uint64_t keyOf(const char* name) {
    static std::map<std::string, uint64_t> m;
    if (m.empty()) {
        FILE* f = fopen("src/vehicles.inc", "r");
        char line[512];
        while (fgets(line, sizeof line, f)) {
            unsigned long long k; char nm[128];
            const char* sl = strstr(line, "// ");
            if (line[0] == '{' && sscanf(line, "{0x%llxull", &k) == 1 && sl && sscanf(sl + 3, "%127s", nm) == 1) m[nm] = k;
        }
        fclose(f);
    }
    auto it = m.find(name);
    return it == m.end() ? 0 : it->second;
}
