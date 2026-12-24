// Speedometer: settings (Speedometer.ini beside the .asi). Part of speedometer.cpp.
HMODULE g_module = nullptr;
wchar_t g_ini[MAX_PATH + 32];
bool g_on = true;
int g_key = 0x23;      // End
float g_scale = 1.f;   // 50..200 %
int g_design = DESIGN_AUTO;
int g_era = ERA_AUTO;
bool g_showName = true;
int g_units = 0;                 // 0 km/h, 1 mph, -1 the game's setting (units=auto)
bool g_sweepOn = true;           // the needles sweep to the top and back when you get in
bool g_invPitch = false, g_invRoll = false;
float g_offX = 0, g_offY = 0;    // pixels at 1080p, moving it left and up
bool g_autoHide = true;          // out of the way of the game's own scenes: shops, cutscenes, the pause menu

struct KeyName { const wchar_t* name; int vk; };
const KeyName kKeys[] = {
    {L"End", 0x23}, {L"Home", 0x24}, {L"Insert", 0x2D}, {L"Delete", 0x2E}, {L"PageUp", 0x21}, {L"PageDown", 0x22},
    {L"Pause", 0x13}, {L"ScrollLock", 0x91}, {L"F1", 0x70}, {L"F2", 0x71}, {L"F3", 0x72}, {L"F4", 0x73},
    {L"F5", 0x74}, {L"F6", 0x75}, {L"F7", 0x76}, {L"F8", 0x77}, {L"F9", 0x78}, {L"F10", 0x79}, {L"F11", 0x7A},
    {L"F12", 0x7B}, {L"Numpad0", 0x60}, {L"Numpad1", 0x61}, {L"Numpad2", 0x62}, {L"Numpad3", 0x63},
    {L"Numpad4", 0x64}, {L"Numpad5", 0x65}, {L"Numpad6", 0x66}, {L"Numpad7", 0x67}, {L"Numpad8", 0x68},
    {L"Numpad9", 0x69}, {L"NumpadMultiply", 0x6A}, {L"NumpadAdd", 0x6B}, {L"NumpadSubtract", 0x6D},
    {L"NumpadDivide", 0x6F},
};

int parseKey(const wchar_t* s) {
    for (const KeyName& k : kKeys)
        if (wsame(s, k.name)) return k.vk;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {  // a virtual-key code, 0x23
        int v = 0;
        for (const wchar_t* p = s + 2; *p; ++p) {
            const wchar_t c = *p;
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return 0;
            v = v * 16 + d;
        }
        return v > 0 && v < 256 ? v : 0;
    }
    if (s[0] && !s[1] && ((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= '0' && s[0] <= '9'))) return s[0];
    if (s[0] && !s[1] && s[0] >= 'a' && s[0] <= 'z') return s[0] - 32;
    return 0;
}

void loadSettings() {
    const DWORD n = GetModuleFileNameW(g_module, g_ini, MAX_PATH);
    int cut = int(n);
    while (cut > 0 && g_ini[cut - 1] != '\\' && g_ini[cut - 1] != '/') --cut;
    const wchar_t* file = L"Speedometer.ini";
    for (int i = 0; file[i]; ++i) g_ini[cut + i] = file[i];
    g_ini[cut + wlen(file)] = 0;

    const wchar_t* sec = L"Speedometer";
    g_on = GetPrivateProfileIntW(sec, L"enabled", 1, g_ini) != 0;
    wchar_t buf[64];
    GetPrivateProfileStringW(sec, L"toggle_key", L"End", buf, 64, g_ini);
    const int k = parseKey(buf);
    if (k) g_key = k;
    else logLine("Speedometer: toggle_key in Speedometer.ini isn't a key it knows; using End");
    g_scale = clampf(float((int)GetPrivateProfileIntW(sec, L"scale", 100, g_ini)), 50.f, 200.f) / 100.f;
    // style: auto, or one design for every vehicle; era: auto, or one era's touches for every vehicle.
    // (Version 2's style=classic/retro/y2k/modern read as the era.)
    g_design = DESIGN_AUTO;
    g_era = ERA_AUTO;
    GetPrivateProfileStringW(sec, L"style", L"auto", buf, 64, g_ini);
    for (int i = 0; i < DESIGN_COUNT; ++i)
        if (wsameA(buf, kDesignNames[i])) g_design = i;
    for (int i = 0; i < ERA_COUNT; ++i)
        if (wsameA(buf, kEraNames[i])) g_era = i;
    if (g_design == DESIGN_AUTO && g_era == ERA_AUTO && !wsameA(buf, "auto"))
        logLine("Speedometer: style in Speedometer.ini isn't a design it knows; using auto");
    GetPrivateProfileStringW(sec, L"era", L"auto", buf, 64, g_ini);
    for (int i = 0; i < ERA_COUNT; ++i)
        if (wsameA(buf, kEraNames[i])) g_era = i;
    GetPrivateProfileStringW(sec, L"units", L"kmh", buf, 64, g_ini);
    g_units = wsameA(buf, "mph") || wsameA(buf, "imperial") ? 1 : wsameA(buf, "auto") ? -1 : 0;  // anything else: km/h
    g_showName = GetPrivateProfileIntW(sec, L"show_name", 1, g_ini) != 0;
    g_sweepOn = GetPrivateProfileIntW(sec, L"startup_sweep", 1, g_ini) != 0;
    g_invPitch = GetPrivateProfileIntW(sec, L"invert_pitch", 0, g_ini) != 0;
    g_invRoll = GetPrivateProfileIntW(sec, L"invert_roll", 0, g_ini) != 0;
    g_offX = float((int)GetPrivateProfileIntW(sec, L"offset_x", 0, g_ini));
    g_offY = float((int)GetPrivateProfileIntW(sec, L"offset_y", 0, g_ini));
    g_autoHide = GetPrivateProfileIntW(sec, L"auto_hide", 1, g_ini) != 0;
}
void saveEnabled() { WritePrivateProfileStringW(L"Speedometer", L"enabled", g_on ? L"1" : L"0", g_ini); }
