// Speedometer: RPM and gear, read from the engine and gearbox components (Xbox Series 1.0.2.1 only, read only).
// Part of speedometer.cpp. Addresses from Kerosene's drivetrain_car.cpp and vehmods.cpp (Daniel210191's #211;
// letilav0/VISE, MIT).
constexpr uint32_t kBuild = 1794606036u;         // game_scarlett_master.exe PE timestamp, Xbox Series 1.0.2.1
constexpr uint32_t kImageSize = 0x0B06D000u;
constexpr uint64_t kVehicleResolve = 0x00D35050;  // CVehicle* (const guid16*)
constexpr uint64_t kNoDrive = 0x00575280;         // a component whose presence means no drivetrain to read
constexpr uint64_t kTransmission = 0x05056860;    // the gearbox component (uint32 ecs handle)
constexpr uint64_t kEngine = 0x050572A0;          // the engine component
constexpr float kRpmPerRad = 9.549296586f;

uintptr_t g_base = 0;
int g_driveState = 0;  // 0 not checked, 1 usable, -1 not this build

bool rd(uintptr_t p, void* out, size_t n) { return p >= 0x10000 && memRead((const void*)p, out, n); }
template <class T> bool rd(uintptr_t p, T* out) { return rd(p, out, sizeof(T)); }
bool pointer(uintptr_t a) { return a >= 0x10000 && a < 0x800000000000ull && !(a & 7); }

bool driveUsable() {
    if (g_driveState) return g_driveState > 0;
    g_driveState = -1;
    if (getGameVersion() != kBuild) {
        logLine("Speedometer: not Xbox Series 1.0.2.1, so RPM and gear are left out (speed still works)");
        return false;
    }
    g_base = (uintptr_t)getGameBase();
    uint32_t pe = 0, stamp = 0, size = 0;
    if (!g_base || !rd(g_base + 0x3C, &pe) || pe < 0x40 || pe > 0x1000 || !rd(g_base + pe + 8, &stamp) ||
        !rd(g_base + pe + 0x18 + 0x38, &size) || stamp != kBuild || size != kImageSize)
        return false;
    // The component lookups all start the same way (mov eax, ecx; and eax, 0x3E0000; cmp eax, 0x40000; jne ...).
    const unsigned char accessor[16] = {0x89, 0xc8, 0x25, 0, 0, 0x3e, 0, 0x3d, 0, 0, 4, 0, 0x75, 0x3a, 0x81, 0xe1};
    unsigned char got[16];
    const uint64_t at[3] = {kNoDrive, kTransmission, kEngine};
    const int len[3] = {13, 16, 16};
    for (int i = 0; i < 3; ++i) {
        if (!rd(g_base + at[i], got, len[i])) return false;
        for (int j = 0; j < len[i]; ++j)
            if (got[j] != accessor[j]) {
                logLine("Speedometer: the game's vehicle components aren't where expected; RPM and gear left out");
                return false;
            }
    }
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((const void*)(g_base + kVehicleResolve), &mi, sizeof mi) || mi.State != MEM_COMMIT ||
        !(mi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
        return false;
    g_driveState = 1;
    logLine("Speedometer: RPM and gear readable on this build");
    return true;
}

typedef uint64_t(__fastcall* ResolveFn)(const void*);
typedef uint64_t(__fastcall* CompFn)(uint32_t);
uint64_t guardedResolve(const Entity& v) {
    __declspec(align(16)) uint64_t guid[2] = {v.a, v.b};
    SEH_TRY {
        return ((ResolveFn)(g_base + kVehicleResolve))(guid);
    } SEH_EXCEPT {
        return 0;
    }
}
uint64_t guardedComp(uint64_t rva, uint32_t ecs) {
    SEH_TRY {
        return ((CompFn)(g_base + rva))(ecs);
    } SEH_EXCEPT {
        return 0;
    }
}

struct Drive {
    bool ok = false;
    float rpm = 0, redline = 0, idle = 0;
    int gear = 0;  // -1 reverse, 0 neutral, 1.. forward
    int top = 0;   // forward gears
};
#ifdef SPEEDO_TEST
Drive speedoTestDrive();  // tests/preview.cpp
#endif
Drive readDrive(const Entity& veh) {
    Drive d;
#ifdef SPEEDO_TEST
    if (veh.valid()) return speedoTestDrive();
#endif
    if (!driveUsable()) return d;
    const uint64_t car = guardedResolve(veh);
    uint32_t ecs = 0;
    if (!pointer(car) || !rd(car + 0x9C, &ecs) || !ecs) return d;
    if (guardedComp(kNoDrive, ecs)) return d;
    const uint64_t trans = guardedComp(kTransmission, ecs), engComp = guardedComp(kEngine, ecs);
    uint64_t engine = 0;
    if (!pointer(trans) || !pointer(engComp) || !rd(engComp + 0xF0, &engine) || !pointer(engine)) return d;
    const uint64_t box = trans + 0x10;
    int count = 0, first = 0, reverse = 0, now = 0;
    if (!rd(box + 0xD4, &count) || !rd(box + 0xE8, &first) || !rd(box + 0xE4, &reverse) || !rd(box + 0xC4, &now))
        return d;
    if (count < 1 || count > 16 || first < 0 || first >= count || reverse < -1 || reverse >= first || now < 0 ||
        now >= count)
        return d;
    float rpm = 0, red = 0, idle = 0;
    if (!rd(engine + 0x34, &rpm) || !rd(engine + 0x70, &red) || !rd(engine + 0x74, &idle)) return d;
    rpm *= kRpmPerRad, red *= kRpmPerRad, idle *= kRpmPerRad;
    if (!finite(rpm) || rpm < 0 || rpm > 40000 || !finite(red) || red < 1000 || red > 25000) return d;
    if (!finite(idle) || idle < 300 || idle >= red * .6f) idle = minf(850.f, red * .4f);
    d.ok = true;
    d.rpm = rpm, d.redline = red, d.idle = idle;
    d.gear = now == reverse ? -1 : now - first + 1;
    d.top = count - first;
    return d;
}
