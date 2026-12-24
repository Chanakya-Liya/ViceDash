// Speedometer: drawing. Part of speedometer.cpp.
//
// Designs are drawn in units: fractions of the window's height at 100% scale (0.1 is a tenth of the screen's
// height), the same across and down. A Pen holds a design's top-left corner and its scale and turns units into the
// overlay's coordinates (0..1 of the window each way). Angles: 0 straight up, clockwise, in radians.

float g_aspect = 16.f / 9.f;
float g_alpha = 0.f;  // fade in and out

struct FindWin { HWND best; long long area; };
BOOL WINAPI enumWin(HWND h, LPARAM lp) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(h)) return TRUE;
    wchar_t cls[64];
    cls[0] = 0;
    GetClassNameW(h, cls, 64);
    if (wsame(cls, L"ConsoleWindowClass") || wsame(cls, L"ViceHookOverlay")) return TRUE;
    RECT r = {0, 0, 0, 0};
    GetClientRect(h, &r);
    const long long area = (long long)(r.right - r.left) * (r.bottom - r.top);
    FindWin* f = (FindWin*)lp;
    if (area > f->area) f->best = h, f->area = area;
    return TRUE;
}
void updateAspect() {  // the size ViceHook's overlay draws at: the game's largest visible window
    FindWin f = {nullptr, 0};
    EnumWindows(enumWin, (LPARAM)&f);
    RECT r = {0, 0, 0, 0};
    if (f.best && GetClientRect(f.best, &r)) {
        const float w = float(r.right - r.left), h = float(r.bottom - r.top);
        if (w > 64 && h > 64) g_aspect = w / h;
    }
}

inline float X(float hf) { return hf / g_aspect; }
inline bool vis() { return g_alpha > 0.01f; }

// ---- Colours: 0xRRGGBBAA ------------------------------------------------------------------------------------------
uint32_t A(uint32_t rgba) {  // the fade applied to a colour's alpha
    const uint32_t a = uint32_t(float(rgba & 0xFF) * g_alpha + 0.5f);
    return (rgba & 0xFFFFFF00u) | (a > 255 ? 255 : a);
}
inline uint32_t alpha(uint32_t c, uint32_t a) { return (c & 0xFFFFFF00u) | (a & 0xFF); }
inline uint32_t mulA(uint32_t c, float k) {
    return (c & 0xFFFFFF00u) | uint32_t(clampf(float(c & 0xFF) * k, 0.f, 255.f) + 0.5f);
}
uint32_t mix(uint32_t a, uint32_t b, float t) {
    t = sat(t);
    uint32_t out = 0;
    for (int sh = 0; sh < 32; sh += 8) {
        const float x = float((a >> sh) & 0xFF), y = float((b >> sh) & 0xFF);
        out |= uint32_t(x + (y - x) * t + 0.5f) << sh;
    }
    return out;
}
inline uint32_t lighten(uint32_t c, float t) { return mix(c, c | 0xFFFFFF00u, t); }
inline uint32_t darken(uint32_t c, float t) { return mix(c, c & 0xFFu, t); }

// ---- Fonts: ViceHook's six, and a few more Windows has (createFont), each falling back to one of the six -----------
enum Font { F_UI, F_IMPACT, F_COND, F_SEMI, F_LIGHT, F_SERIF,  // Segoe UI Semibold, Impact, Bahnschrift x3, Georgia
            F_THIN, F_BLACK, F_BLACK_IT, F_BOLD_IT, F_SERIF_BOLD, FONT_COUNT };
struct FontWant { const char* family; int weight; int italic; int fallback; };
const FontWant kFontWants[FONT_COUNT - 6] = {
    {"Segoe UI", 300, 0, F_LIGHT}, {"Segoe UI", 900, 0, F_IMPACT}, {"Segoe UI", 900, 1, F_IMPACT},
    {"Segoe UI", 700, 1, F_UI}, {"Georgia", 700, 0, F_SERIF}};
// Where each font's capitals sit: their middle, below the top of drawTextFont's box, in em (Kerosene's measures)
const float kCapMid[6] = {0.74f, 0.61f, 0.67f, 0.67f, 0.67f, 0.58f};
int g_fontIds[FONT_COUNT];
float g_fontMid[FONT_COUNT];
bool g_fontsMade = false;
void makeFonts() {
    g_fontsMade = true;
    for (int i = 0; i < 6; ++i) g_fontIds[i] = i, g_fontMid[i] = kCapMid[i];
    for (int i = 6; i < FONT_COUNT; ++i) {
        const FontWant& w = kFontWants[i - 6];
        const int id = createFont(w.family, w.weight, w.italic);
        const bool segoe = w.family[0] == 'S';
        if (id >= 0) g_fontIds[i] = id, g_fontMid[i] = segoe ? 0.74f : 0.58f;
        else g_fontIds[i] = w.fallback, g_fontMid[i] = kCapMid[w.fallback];
    }
}

// ---- Textures made here, once, the first time a design wants one: wood, carbon fibre, brushed metal ---------------
enum Tex { T_CARBON, T_CARBON_DISC, T_WALNUT, T_TEAK, T_BRUSHED_DISC, T_GELCOAT, TEX_COUNT };
int g_tex[TEX_COUNT] = {-2, -2, -2, -2, -2, -2};  // -2 not made yet, -1 couldn't be made
uint32_t g_pix[512 * 256];

inline uint32_t hash3(int x, int y, int s) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(s) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float rnd(int x, int y, int s) { return float(hash3(x, y, s) & 0xFFFF) / 65535.f; }
float vnoise(float x, float y, int s) {
    const float fx = floorf_(x), fy = floorf_(y);
    const int ix = int(fx), iy = int(fy);
    const float tx = smoothstep(x - fx), ty = smoothstep(y - fy);
    const float a = rnd(ix, iy, s), b = rnd(ix + 1, iy, s), c = rnd(ix, iy + 1, s), d = rnd(ix + 1, iy + 1, s);
    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), ty);
}
float fbm(float x, float y, int s, int octaves) {
    float sum = 0, amp = 0.5f, norm = 0;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * vnoise(x, y, s + i * 17);
        norm += amp;
        x *= 2.03f, y *= 2.03f, amp *= 0.5f;
    }
    return sum / norm;
}
// premultiplied 0xAARRGGBB, as createTextureFromPixels takes it
inline uint32_t texel(float r, float g, float b, float a) {
    a = sat(a);
    const uint32_t A8 = uint32_t(a * 255.f + 0.5f), R8 = uint32_t(sat(r) * a * 255.f + 0.5f),
                   G8 = uint32_t(sat(g) * a * 255.f + 0.5f), B8 = uint32_t(sat(b) * a * 255.f + 0.5f);
    return (A8 << 24) | (R8 << 16) | (G8 << 8) | B8;
}
// 2x2 twill carbon weave, 16-pixel tows, each lit across its width
float carbonAt(int x, int y) {
    const int cx = x >> 4, cy = y >> 4;
    const bool across = ((cx - cy) & 3) < 2;
    const float fx = float(x & 15) / 16.f, fy = float(y & 15) / 16.f;
    const float w = across ? fy : fx, along = across ? fx : fy;
    const float sheen = sinf_(kPi * w);
    float v = 0.07f + (across ? 0.20f : 0.11f) * sheen * sheen;
    v *= 0.88f + 0.24f * rnd(across ? 0 : x, across ? y : 0, across ? 3 : 4);  // the fibres
    const float edge = minf(along, 1.f - along);
    if (edge < 0.10f) v *= 0.55f + 4.5f * edge;  // where the tows cross under each other
    return v;
}
int makeTexture(int which) {
    int w = 256, h = 256;
    uint32_t* p = g_pix;
    switch (which) {
    case T_CARBON:
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float v = carbonAt(x, y);
                p[y * w + x] = texel(v, v * 1.02f, v * 1.06f, 1.f);
            }
        break;
    case T_CARBON_DISC:  // the same weave, cut round
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float dx = x - 127.5f, dy = y - 127.5f, d = sqrtf_(dx * dx + dy * dy);
                const float v = carbonAt(x, y) * (1.f - 0.35f * sat((d - 70.f) / 58.f));
                p[y * w + x] = texel(v, v * 1.02f, v * 1.06f, sat(127.f - d));
            }
        break;
    case T_WALNUT:  // walnut burl, lacquered
        w = 512, h = 160;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float u = float(x) / 512.f, v = float(y) / 160.f;
                const float warp = fbm(u * 5.f, v * 2.2f, 7, 4);
                const float grain = v * 5.5f + warp * 3.2f + 0.6f * fbm(u * 18.f, v * 3.f, 11, 3);
                const float ring = fracf(grain * 2.4f);
                const float band = ring < 0.5f ? ring * 2.f : (1.f - ring) * 2.f;
                const float t = 0.35f + 0.65f * band * band;
                const float burl = fbm(u * 9.f, v * 4.f, 23, 3);
                const float pore = 0.9f + 0.2f * rnd(x >> 1, y, 5);
                const float k = t * pore * (0.75f + 0.5f * burl);
                const float coat = 0.06f * (1.f - v);
                p[y * w + x] = texel(0.16f + 0.36f * k + coat, 0.08f + 0.19f * k + coat, 0.04f + 0.09f * k + coat, 1.f);
            }
        break;
    case T_TEAK:  // teak planks with black caulking
        w = 512, h = 256;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const int plank = y / 32, fy = y % 32;
                const int joint = int(rnd(plank, 0, 31) * 400.f) + 60;
                const bool caulk = fy < 3 || (x >= joint && x < joint + 3);
                if (caulk) {
                    p[y * w + x] = texel(0.07f, 0.06f, 0.05f, 1.f);
                    continue;
                }
                const float g = fbm(float(x) / 90.f, float(y) / 3.5f + float(plank) * 7.3f, 41 + (x > joint ? 9 : 0), 4);
                const float tone = 0.85f + 0.3f * rnd(plank, x > joint ? 2 : 1, 37);
                const float k = (0.62f + 0.55f * g) * tone;
                p[y * w + x] = texel(0.62f * k, 0.41f * k, 0.22f * k, 1.f);
            }
        break;
    case T_BRUSHED_DISC:  // aluminium spun in circles, cut round
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float dx = x - 127.5f, dy = y - 127.5f, d = sqrtf_(dx * dx + dy * dy);
                const float ang = atan2f_(dy, dx);
                const float rings = 0.5f * rnd(int(d * 2.5f), 0, 13) + 0.5f * rnd(int(d * 7.f), 1, 13);
                const float sheen = 0.11f * cosf_(2.f * (ang + 0.75f)) + 0.05f * cosf_(4.f * (ang + 0.2f));
                const float v = 0.62f + 0.07f * (rings - 0.5f) + sheen;
                p[y * w + x] = texel(v, v * 1.01f, v * 1.04f, sat(127.f - d));
            }
        break;
    case T_GELCOAT:  // a boat's white gelcoat dash: glossy, a soft highlight across the top
        w = 256, h = 128;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float v = float(y) / 128.f, u = float(x) / 256.f;
                const float k = 0.90f - 0.14f * v + 0.06f * (1.f - fabsf_(u - 0.5f) * 2.f) + 0.012f * rnd(x, y, 3);
                p[y * w + x] = texel(k * 0.97f, k * 0.98f, k, 1.f);
            }
        break;
    default:
        return -1;
    }
    return createTextureFromPixels(p, w, h);
}
int texture(int which) {
    if (g_tex[which] == -2) g_tex[which] = makeTexture(which);
    return g_tex[which];
}

// ---- The pen ----------------------------------------------------------------------------------------------------
struct Pen {
    float ox = 0, oy = 0, s = 1;
    Pen() {}
    Pen(float x0, float y0, float scale) : ox(x0), oy(y0), s(scale) {}
    float x(float u) const { return ox + X(u * s); }
    float y(float v) const { return oy + v * s; }
    float W(float d) const { return X(d * s); }
    float H(float d) const { return d * s; }
    static float pu(float cu, float r, float a) { return cu + r * sinf_(a); }
    static float pv(float cv, float r, float a) { return cv - r * cosf_(a); }

    void rect(float u, float v, float w, float h, uint32_t c) const {
        if (vis() && w > 0 && h > 0) drawRect(x(u), y(v), W(w), H(h), A(c));
    }
    // a fade from one colour to another (down, or across), corners rounded, or only an outline LINE wide
    void grad(float u, float v, float w, float h, uint32_t from, uint32_t to, bool across = false, float radius = 0,
              float line = 0) const {
        if (vis() && w > 0 && h > 0) drawGradient(x(u), y(v), W(w), H(h), A(from), A(to), across ? 1 : 0, radius * s, line * s);
    }
    void rrect(float u, float v, float w, float h, float radius, uint32_t c) const { grad(u, v, w, h, c, c, false, radius); }
    void outline(float u, float v, float w, float h, float radius, float line, uint32_t c) const {
        grad(u, v, w, h, c, c, false, radius, line);
    }
    void line(float u1, float v1, float u2, float v2, float width, uint32_t c) const {
        if (vis()) drawLine(x(u1), y(v1), x(u2), y(v2), width * s, A(c));
    }
    void text(const char* t, float u, float v, float size, uint32_t c, int align, int font) const {
        if (vis() && t[0]) drawTextFont(t, x(u), y(v), size * s, A(c), align, g_fontIds[font]);
    }
    // text whose capitals are centred on v
    void textMid(const char* t, float u, float v, float size, uint32_t c, int align, int font) const {
        text(t, u, v - size * g_fontMid[font], size, c, align, font);
    }
    void textMidS(const char* t, float u, float v, float size, uint32_t c, int align, int font,
                  uint32_t shadow = 0x000000A0) const {
        textMid(t, u + size * 0.045f, v + size * 0.045f, size, shadow, align, font);
        textMid(t, u, v, size, c, align, font);
    }
    // a soft glow behind lit text: the text again, a little larger and faint
    void textGlow(const char* t, float u, float v, float size, uint32_t c, int align, int font, uint32_t glow) const {
        const float d = size * 0.035f;
        textMid(t, u - d, v, size, glow, align, font);
        textMid(t, u + d, v, size, glow, align, font);
        textMid(t, u, v - d, size, glow, align, font);
        textMid(t, u, v + d, size, glow, align, font);
        textMid(t, u, v, size, c, align, font);
    }
    void poly(const float* uv, int n, uint32_t c) const {  // up to 64 points
        if (!vis() || n < 3) return;
        float xy[128];
        if (n > 64) n = 64;
        for (int i = 0; i < n; ++i) xy[2 * i] = x(uv[2 * i]), xy[2 * i + 1] = y(uv[2 * i + 1]);
        drawPoly(xy, n, A(c));
    }
    void tri(float u0, float v0, float u1, float v1, float u2, float v2, uint32_t c) const {
        const float p[6] = {u0, v0, u1, v1, u2, v2};
        poly(p, 3, c);
    }
    void quad(float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3, uint32_t c) const {
        const float p[8] = {u0, v0, u1, v1, u2, v2, u3, v3};
        poly(p, 4, c);
    }
    int steps(float r) const {  // points for a circle of radius r: about one every 6 pixels
        const int n = int(r * s * 1080.f * 1.05f);
        return n < 16 ? 16 : n > 64 ? 64 : n;
    }
    void disc(float cu, float cv, float r, uint32_t c, int n = 0) const {
        if (!vis() || r <= 0) return;
        if (n <= 0) n = steps(r);
        float uv[128];
        for (int i = 0; i < n; ++i) {
            const float a = kTwoPi * i / n;
            uv[2 * i] = pu(cu, r, a), uv[2 * i + 1] = pv(cv, r, a);
        }
        poly(uv, n, c);
    }
    // a band from radius r0 to r1 between angles a0 and a1, in pieces of up to 30 steps
    void band(float cu, float cv, float r0, float r1, float a0, float a1, uint32_t c) const {
        if (!vis() || a1 <= a0 || r1 <= r0) return;
        const int stepsAll = 1 + int((a1 - a0) / (3.f * kDeg));
        const float da = (a1 - a0) / stepsAll;
        for (int s0 = 0; s0 < stepsAll; s0 += 30) {
            const int s1 = s0 + 30 < stepsAll ? s0 + 30 : stepsAll;
            float uv[128];
            int n = 0;
            for (int i = s0; i <= s1; ++i) uv[2 * n] = pu(cu, r1, a0 + da * i), uv[2 * n + 1] = pv(cv, r1, a0 + da * i), ++n;
            for (int i = s1; i >= s0; --i) uv[2 * n] = pu(cu, r0, a0 + da * i), uv[2 * n + 1] = pv(cv, r0, a0 + da * i), ++n;
            poly(uv, n, c);
        }
    }
    void ring(float cu, float cv, float r0, float r1, uint32_t c) const { band(cu, cv, r0, r1, -kPi, kPi, c); }
    void radial(float cu, float cv, float r0, float r1, float a, float width, uint32_t c) const {
        line(pu(cu, r0, a), pv(cv, r0, a), pu(cu, r1, a), pv(cv, r1, a), width, c);
    }
    void clip(float u, float v, float w, float h) const { clipBegin(x(u), y(v), W(w), H(h)); }
    void unclip() const { clipEnd(); }
    void image(int tex, float u, float v, float w, float h, float opacity = 1.f) const {
        if (vis() && tex >= 0 && w > 0 && h > 0) drawImage(tex, x(u), y(v), W(w), H(h), opacity * g_alpha);
    }
};
