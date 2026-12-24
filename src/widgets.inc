// Speedometer: the pieces designs are built from: dials, needles, bars, digit displays, tapes, instruments.
// Part of speedometer.cpp. Sizes are in units (see gfx.inc); R is a dial's radius.

// A point ALONG a direction at angle a from (cu, cv), and SIDE to its right.
inline void along(float cu, float cv, float a, float d, float side, float* u, float* v) {
    const float s = sinf_(a), c = cosf_(a);
    *u = cu + d * s + side * c;
    *v = cv - d * c + side * s;
}

// ---- Needles ------------------------------------------------------------------------------------------------------
enum NeedleKind { N_TAPER, N_LINE, N_SWORD, N_BAR, N_ARROW };
void needle(const Pen& p, float cu, float cv, float a, float len, float w, float tail, uint32_t c, int kind,
            bool shadow = true) {
    for (int pass = shadow ? 0 : 1; pass < 2; ++pass) {
        const float du = pass ? 0.f : len * 0.03f, dv = pass ? 0.f : len * 0.045f;
        const uint32_t col = pass ? c : 0x00000050;
        const float x = cu + du, y = cv + dv;
        float q[12];
        switch (kind) {
        case N_LINE: {
            float u0, v0, u1, v1;
            along(x, y, a, -tail, 0, &u0, &v0);
            along(x, y, a, len, 0, &u1, &v1);
            p.line(u0, v0, u1, v1, w, col);
            break;
        }
        case N_BAR: {
            float u0, v0, u1, v1;
            along(x, y, a, -tail, 0, &u0, &v0);
            along(x, y, a, len, 0, &u1, &v1);
            p.line(u0, v0, u1, v1, w, col);
            p.disc(u0, v0, w * 1.5f, col, 16);
            break;
        }
        case N_SWORD:  // slim, widest a quarter of the way out
            along(x, y, a, -tail, -w * 0.32f, q + 0, q + 1);
            along(x, y, a, len * 0.22f, -w * 0.5f, q + 2, q + 3);
            along(x, y, a, len, 0, q + 4, q + 5);
            along(x, y, a, len * 0.22f, w * 0.5f, q + 6, q + 7);
            along(x, y, a, -tail, w * 0.32f, q + 8, q + 9);
            p.poly(q, 5, col);
            break;
        case N_ARROW: {  // a short pointer on the rim, pointing out
            along(x, y, a, len, 0, q + 0, q + 1);
            along(x, y, a, len - w * 2.2f, -w, q + 2, q + 3);
            along(x, y, a, len - w * 2.2f, w, q + 4, q + 5);
            p.poly(q, 3, col);
            break;
        }
        default:  // N_TAPER
            along(x, y, a, len, 0, q + 0, q + 1);
            along(x, y, a, 0, w * 0.5f, q + 2, q + 3);
            along(x, y, a, -tail, w * 0.3f, q + 4, q + 5);
            along(x, y, a, -tail, -w * 0.3f, q + 6, q + 7);
            along(x, y, a, 0, -w * 0.5f, q + 8, q + 9);
            p.poly(q, 5, col);
            break;
        }
    }
}

// ---- Metal: a ring lit from the top left, and a glass glare -----------------------------------------------------
void metalRing(const Pen& p, float cu, float cv, float r0, float r1, uint32_t dark, uint32_t light, int slices = 28) {
    const float lightAt = -0.75f;
    for (int i = 0; i < slices; ++i) {
        const float a0 = -kPi + kTwoPi * i / slices, a1 = a0 + kTwoPi / slices + 0.012f;
        const float am = (a0 + a1) * 0.5f;
        const float h1 = 0.5f + 0.5f * cosf_(am - lightAt), h2 = 0.5f + 0.5f * cosf_(am - lightAt - kPi);
        const float t = 0.85f * h1 * h1 * h1 + 0.35f * h2 * h2 * h2 * h2;
        p.band(cu, cv, r0, r1, a0, a1, mix(dark, light, t));
    }
}
void glare(const Pen& p, float cu, float cv, float R, uint32_t c = 0xFFFFFF14) {
    float q[64];
    int n = 0;
    for (int i = 0; i <= 14; ++i) {  // the outer edge, then back along a flatter curve
        const float a = -1.95f + 2.3f * i / 14.f;
        q[2 * n] = Pen::pu(cu, R * 0.93f, a), q[2 * n + 1] = Pen::pv(cv, R * 0.93f, a), ++n;
    }
    for (int i = 14; i >= 0; --i) {
        const float a = -1.95f + 2.3f * i / 14.f;
        q[2 * n] = Pen::pu(cu - R * 0.10f, R * 0.70f, a), q[2 * n + 1] = Pen::pv(cv + R * 0.16f, R * 0.70f, a), ++n;
    }
    p.poly(q, n, c);
}

// ---- Analog dials -----------------------------------------------------------------------------------------------
struct GaugeStyle {
    float a0, a1;                    // where the scale starts and ends
    uint32_t face, faceEdge;         // the face, and its rim (a soft vignette; 0 for a flat face)
    uint32_t major, minor, numeral, needle, cap, red, caption;
    int font, needleKind;
    float numR, numSize;             // numerals: their radius and size, in R
    float tickOut, majorIn, minorIn, majorW, minorW;  // in R
    float needleLen, needleW, needleTail, capR;       // in R
};
// A dial from 0 to max: big ticks every step, labelled value/div, MINORS smaller ones between; red from redFrom
// (below 0: none), CAPTION under the hub. Returns the needle's angle.
float gauge(const Pen& p, float cu, float cv, float R, float value, float max, float step, float div, int minors,
            float redFrom, const char* caption, const GaugeStyle& g, bool withNeedle = true) {
    if (g.face) {
        if (g.faceEdge) {
            p.disc(cu, cv, R, g.faceEdge);
            p.disc(cu, cv, R * 0.95f, mix(g.faceEdge, g.face, 0.55f));
            p.disc(cu, cv, R * 0.88f, g.face);
        } else {
            p.disc(cu, cv, R, g.face);
        }
    }
    const float span = g.a1 - g.a0;
    if (redFrom >= 0 && redFrom < max)
        p.band(cu, cv, R * g.majorIn, R * g.tickOut, g.a0 + span * redFrom / max, g.a1, g.red);
    if (minors < 1) minors = 1;
    const int majors = int(max / step + 0.01f);
    const int every = majors > 12 ? 2 : 1;
    for (int i = 0; i <= majors * minors; ++i) {
        const float v = step / minors * i;
        if (v > max + 0.01f) break;
        const float a = g.a0 + span * v / max;
        const bool major = i % minors == 0;
        if (major) p.radial(cu, cv, R * g.majorIn, R * g.tickOut, a, R * g.majorW, g.major);
        else if (g.minor) p.radial(cu, cv, R * g.minorIn, R * g.tickOut, a, R * g.minorW, g.minor);
        if (major && g.numeral && (i / minors) % every == 0) {
            Str s;
            s.num((long long)(v / div + 0.5f));
            p.textMid(s.c(), Pen::pu(cu, R * g.numR, a), Pen::pv(cv, R * g.numR, a), R * g.numSize, g.numeral, 1, g.font);
        }
    }
    if (caption && caption[0] && g.caption) p.textMid(caption, cu, cv + R * 0.34f, R * 0.12f, g.caption, 1, g.font);
    const float a = g.a0 + span * clampf(value / max, 0.f, 1.03f);
    if (withNeedle) {
        needle(p, cu, cv, a, R * g.needleLen, R * g.needleW, R * g.needleTail, g.needle, g.needleKind);
        if (g.capR > 0) {
            p.disc(cu, cv, R * g.capR, g.cap, 24);
            p.disc(cu - R * g.capR * 0.25f, cv - R * g.capR * 0.25f, R * g.capR * 0.35f, 0xFFFFFF30, 12);
        }
    }
    return a;
}
// A tidy scale: labelled steps for a dial to MAX with at most MOST of them, and the top rounded up to one.
float niceStep(float max, int most) {
    static const float steps[] = {1, 2, 5, 10, 20, 25, 40, 50, 100, 200, 250, 500, 1000};
    for (float s : steps)
        if (max / s <= most) return s;
    return 1000;
}
float niceTop(float max, float step) { return step * -floorf_(-(max / step - 0.0001f)); }  // rounded up

// ---- Bars: along an arc, or straight ------------------------------------------------------------------------------
// A filled arc from a0 to a1, to FRAC of the way, over a track; past REDFRAC it's RED.
void arcBar(const Pen& p, float cu, float cv, float r0, float r1, float a0, float a1, float frac, uint32_t track,
            uint32_t fill, float redFrac = 2.f, uint32_t red = 0, uint32_t redTrack = 0) {
    const float span = a1 - a0, f = sat(frac);
    if (track) p.band(cu, cv, r0, r1, a0, a1, track);
    if (redTrack && redFrac < 1.f) p.band(cu, cv, r0, r1, a0 + span * redFrac, a1, redTrack);
    if (f <= 0) return;
    if (f > redFrac && red) {
        p.band(cu, cv, r0, r1, a0, a0 + span * redFrac, fill);
        p.band(cu, cv, r0, r1, a0 + span * redFrac, a0 + span * f, red);
    } else {
        p.band(cu, cv, r0, r1, a0, a0 + span * f, fill);
    }
}
// The same in N segments with gaps; colours by zone (WARN and RED as fractions of the way).
struct Zones { float warn, red; uint32_t c0, c1, c2, off, offRed; };
uint32_t zoneColour(const Zones& z, float f, bool lit) {
    if (!lit) return f >= z.red ? z.offRed : z.off;
    return f >= z.red ? z.c2 : f >= z.warn ? z.c1 : z.c0;
}
void arcSegs(const Pen& p, float cu, float cv, float r0, float r1, float a0, float a1, int n, float frac, float gap,
             const Zones& z) {
    const float da = (a1 - a0) / n;
    const int lit = int(sat(frac) * n + 0.5f);
    for (int i = 0; i < n; ++i) {
        const float f = (i + 0.5f) / n;
        const uint32_t c = zoneColour(z, f, i < lit);
        if (c & 0xFF) p.band(cu, cv, r0, r1, a0 + da * i + da * gap * 0.5f, a0 + da * (i + 1) - da * gap * 0.5f, c);
    }
}
// Straight, left to right, in N segments; SLANT leans each one (units), RISING makes them taller toward the end.
void segBar(const Pen& p, float u, float v, float w, float h, int n, float frac, const Zones& z, float gap = 0.25f,
            float slant = 0, bool rising = false) {
    const float sw = w / n;
    const int lit = int(sat(frac) * n + 0.5f);
    for (int i = 0; i < n; ++i) {
        const float f = (i + 0.5f) / n;
        const uint32_t c = zoneColour(z, f, i < lit);
        if (!(c & 0xFF)) continue;
        const float hh = rising ? h * (0.4f + 0.6f * f) : h;
        const float x0 = u + sw * i, x1 = x0 + sw * (1.f - gap);
        if (slant != 0) p.quad(x0 + slant, v + h - hh, x1 + slant, v + h - hh, x1, v + h, x0, v + h, c);
        else p.rect(x0, v + h - hh, x1 - x0, hh, c);
    }
}

// ---- Seven-segment digits (LCDs, LEDs, VFDs) -----------------------------------------------------------------------
uint8_t segMask(char c) {
    static const uint8_t digits[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    if (c >= '0' && c <= '9') return digits[c - '0'];
    switch (c) {
    case '-': return 0x40;
    case 'A': return 0x77;
    case 'b': case 'B': return 0x7C;
    case 'C': return 0x39;
    case 'c': return 0x58;
    case 'd': case 'D': return 0x5E;
    case 'E': return 0x79;
    case 'F': return 0x71;
    case 'G': return 0x3D;
    case 'H': return 0x76;
    case 'h': return 0x74;
    case 'I': return 0x06;
    case 'J': return 0x1E;
    case 'L': return 0x38;
    case 'n': case 'N': return 0x54;
    case 'o': case 'O': return 0x5C;
    case 'P': return 0x73;
    case 'r': case 'R': return 0x50;
    case 'S': return 0x6D;
    case 't': case 'T': return 0x78;
    case 'u': return 0x1C;
    case 'U': return 0x3E;
    case 'y': case 'Y': return 0x6E;
    case '_': return 0x08;
    default: return 0;
    }
}
inline float segAdvance(char c, float h) { return c == '.' || c == ':' ? h * 0.24f : h * 0.68f; }
float segWidth(const char* t, float h) {
    float w = 0;
    for (const char* q = t; *q; ++q) w += segAdvance(*q, h);
    return w;
}
// One segment: a long hexagon from (u1, v1) to (u2, v2), THICK wide, leaning SKEW (units across per unit up from BASE).
void segment(const Pen& p, float u1, float v1, float u2, float v2, float thick, float skew, float base, uint32_t c) {
    const float t = thick * 0.5f;
    float q[12];
    if (v1 == v2) {  // across
        const float pts[12] = {u1, v1, u1 + t, v1 - t, u2 - t, v1 - t, u2, v1, u2 - t, v1 + t, u1 + t, v1 + t};
        memcpy(q, pts, sizeof q);
    } else {  // down
        const float pts[12] = {u1, v1, u1 + t, v1 + t, u1 + t, v2 - t, u1, v2, u1 - t, v2 - t, u1 - t, v1 + t};
        memcpy(q, pts, sizeof q);
    }
    for (int i = 0; i < 6; ++i) q[2 * i] += (base - q[2 * i + 1]) * skew;
    p.poly(q, 6, c);
}
// Draws T in seven-segment digits H tall at (u, v) (top left; align 1 centre, 2 right), lit ON over unlit GHOST
// segments (0: none). Returns the width.
float sevenSeg(const Pen& p, const char* t, float u, float v, float h, uint32_t on, uint32_t ghost, int align = 0,
               float skew = 0.10f, float thick = 0.13f) {
    const float total = segWidth(t, h);
    if (align == 1) u -= total * 0.5f;
    else if (align == 2) u -= total;
    const float th = h * thick, w = h * 0.52f, g = th * 0.28f, base = v + h;
    float x = u;
    for (const char* q = t; *q; ++q) {
        const char c = *q;
        if (c == '.' || c == ':') {
            const float d = th * 1.05f;
            const float cx = x + h * 0.06f + (base - (v + h - d)) * skew;
            if (c == '.') p.rect(cx, v + h - d, d, d, on);
            else {
                p.rect(cx - (h * 0.30f) * skew, v + h * 0.28f - d * 0.5f, d, d, on);
                p.rect(cx - (h * 0.02f) * skew, v + h * 0.70f - d * 0.5f, d, d, on);
            }
            x += segAdvance(c, h);
            continue;
        }
        const uint8_t m = segMask(c);
        const float L = x + th * 0.5f, R = x + w - th * 0.5f, T = v + th * 0.5f, M = v + h * 0.5f, B = v + h - th * 0.5f;
        const float s[7][4] = {{L + g, T, R - g, T}, {R, T + g, R, M - g}, {R, M + g, R, B - g}, {L + g, B, R - g, B},
                               {L, M + g, L, B - g}, {L, T + g, L, M - g}, {L + g, M, R - g, M}};
        for (int i = 0; i < 7; ++i) {
            const bool lit = (m >> i) & 1;
            if (!lit && !(ghost & 0xFF)) continue;
            segment(p, s[i][0], s[i][1], s[i][2], s[i][3], th, skew, base, lit ? on : ghost);
        }
        x += segAdvance(c, h);
    }
    return total;
}

// ---- 5x7 dot-matrix text (signs, old displays) ---------------------------------------------------------------------
const uint8_t* glyph5x7(char c) {
    static const uint8_t digits[10][5] = {
        {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46},
        {0x21, 0x41, 0x45, 0x4B, 0x31}, {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
        {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03}, {0x36, 0x49, 0x49, 0x49, 0x36},
        {0x06, 0x49, 0x49, 0x29, 0x1E}};
    static const uint8_t letters[26][5] = {
        {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22},
        {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
        {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00},
        {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
        {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E},
        {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
        {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F},
        {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
        {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}};
    static const uint8_t blank[5] = {0, 0, 0, 0, 0}, colon[5] = {0x00, 0x36, 0x36, 0x00, 0x00},
                         dot[5] = {0x00, 0x60, 0x60, 0x00, 0x00}, slash[5] = {0x20, 0x10, 0x08, 0x04, 0x02},
                         dash[5] = {0x08, 0x08, 0x08, 0x08, 0x08}, gt[5] = {0x00, 0x41, 0x22, 0x14, 0x08},
                         lt[5] = {0x08, 0x14, 0x22, 0x41, 0x00}, pct[5] = {0x23, 0x13, 0x08, 0x64, 0x62};
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c >= 'a' && c <= 'z') c = char(c - 32);
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    switch (c) {
    case ':': return colon;
    case '.': return dot;
    case '/': return slash;
    case '-': return dash;
    case '>': return gt;
    case '<': return lt;
    case '%': return pct;
    default: return blank;
    }
}
float dotWidth(const char* t, float pitch) {
    int n = 0;
    while (t[n]) ++n;
    return n ? (n * 6 - 1) * pitch : 0.f;
}
// T in 5x7 dots, PITCH apart, top left at (u, v) (align 1 centre, 2 right); ROUND draws each dot as a disc.
float dotText(const Pen& p, const char* t, float u, float v, float pitch, uint32_t on, int align = 0, bool round = false) {
    const float total = dotWidth(t, pitch);
    if (align == 1) u -= total * 0.5f;
    else if (align == 2) u -= total;
    float x = u;
    for (const char* q = t; *q; ++q, x += 6 * pitch) {
        const uint8_t* g = glyph5x7(*q);
        for (int col = 0; col < 5; ++col)
            for (int row = 0; row < 7; ++row)
                if ((g[col] >> row) & 1) {
                    if (round) p.disc(x + (col + 0.5f) * pitch, v + (row + 0.5f) * pitch, pitch * 0.42f, on, 8);
                    else p.rect(x + col * pitch + pitch * 0.1f, v + row * pitch + pitch * 0.1f, pitch * 0.8f, pitch * 0.8f, on);
                }
    }
    return total;
}

// ---- Flight and terrain instruments ----------------------------------------------------------------------------------
// An attitude ball in a circle: the horizon tilts with ROLL (degrees, right wing down positive) and drops with PITCH
// (nose up positive); SCALE is units per degree of pitch.
void horizonDisc(const Pen& p, float cu, float cv, float R, float pitch, float roll, uint32_t sky, uint32_t ground,
                 uint32_t lines, float scale) {
    const float phi = roll * kDeg;
    const float nu = sinf_(phi), nv = cosf_(phi);  // toward the ground
    const float du = cosf_(phi), dv = -sinf_(phi);  // along the horizon
    const float d = clampf(pitch * scale, -R * 0.98f, R * 0.98f);
    p.disc(cu, cv, R, sky);
    float q[128];
    int n = 0;
    const int N = 48;
    float prevDot = 0;
    for (int i = 0; i <= N; ++i) {
        const float a = kTwoPi * i / N;
        const float u = R * sinf_(a), v = -R * cosf_(a);
        const float dot = u * nu + v * nv - d;
        if (i > 0 && (dot > 0) != (prevDot > 0) && n < 63) {  // where the circle crosses the horizon
            const float a0 = kTwoPi * (i - 1) / N;
            const float u0 = R * sinf_(a0), v0 = -R * cosf_(a0);
            const float t = prevDot / (prevDot - dot);
            q[2 * n] = cu + u0 + (u - u0) * t, q[2 * n + 1] = cv + v0 + (v - v0) * t, ++n;
        }
        if (dot > 0 && i < N && n < 63) q[2 * n] = cu + u, q[2 * n + 1] = cv + v, ++n;
        prevDot = dot;
    }
    if (n >= 3) p.poly(q, n, ground);
    // the horizon and the pitch ladder every 10 degrees
    for (int k = -3; k <= 3; ++k) {
        const float off = d - k * 10.f * scale;
        if (fabsf_(off) > R * 0.82f) continue;
        const float half = k == 0 ? sqrtf_(maxf(0.f, R * R - off * off)) : R * (k % 2 ? 0.18f : 0.30f);
        const float mu = cu + nu * off, mv = cv + nv * off;
        p.line(mu - du * half, mv - dv * half, mu + du * half, mv + dv * half, k == 0 ? R * 0.025f : R * 0.014f, lines);
    }
}
// The same in a rectangle (clipped), for a glass cockpit.
void horizonRect(const Pen& p, float u, float v, float w, float h, float pitch, float roll, uint32_t skyTop,
                 uint32_t skyLow, uint32_t groundTop, uint32_t groundLow, uint32_t lines, float scale, int font) {
    const float cu = u + w * 0.5f, cv = v + h * 0.5f;
    const float phi = roll * kDeg;
    const float nu = sinf_(phi), nv = cosf_(phi), du = cosf_(phi), dv = -sinf_(phi);
    const float d = pitch * scale;
    p.clip(u, v, w, h);
    p.grad(u, v, w, h, skyTop, skyLow);
    const float big = (w + h) * 2.f;
    const float mu = cu + nu * d, mv = cv + nv * d;
    p.quad(mu - du * big, mv - dv * big, mu + du * big, mv + dv * big, mu + du * big + nu * big, mv + dv * big + nv * big,
           mu - du * big + nu * big, mv - dv * big + nv * big, mix(groundTop, groundLow, 0.5f));
    p.line(mu - du * big, mv - dv * big, mu + du * big, mv + dv * big, h * 0.012f, lines);
    for (int k = -6; k <= 6; ++k) {
        if (!k) continue;
        const float off = d - k * 5.f * scale;
        if (fabsf_(off) > h * 0.42f) continue;
        const float half = w * (k % 2 ? 0.07f : 0.14f);
        const float lu = cu + nu * off, lv = cv + nv * off;
        p.line(lu - du * half, lv - dv * half, lu + du * half, lv + dv * half, h * 0.008f, lines);
        if (!(k % 2)) {
            Str s;
            s.num(k * 5 < 0 ? -k * 5 : k * 5);
            p.textMid(s.c(), lu + du * (half + w * 0.05f), lv + dv * (half + w * 0.05f), h * 0.05f, lines, 1, font);
        }
    }
    p.unclip();
}
// A compass card turning under a fixed lubber line: what's ahead at the top.
void compassCard(const Pen& p, float cu, float cv, float R, float heading, uint32_t tick, uint32_t text, uint32_t north,
                 int font, bool numbers = true) {
    for (int i = 0; i < 72; ++i) {
        const float b = i * 5.f, a = (b - heading) * kDeg;
        const bool ten = i % 2 == 0, thirty = i % 6 == 0;
        p.radial(cu, cv, R * (thirty ? 0.80f : ten ? 0.86f : 0.91f), R, a, R * (thirty ? 0.028f : 0.016f), tick);
        if (thirty) {
            static const char* const pts[12] = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
            const int k = i / 6;
            if (!numbers && k % 3) continue;
            const bool card = k % 3 == 0;
            p.textMid(pts[k], Pen::pu(cu, R * 0.62f, a), Pen::pv(cv, R * 0.62f, a), R * (card ? 0.21f : 0.15f),
                      k == 0 ? north : text, 1, font);
        }
    }
}
// A strip of the compass: HEADING in the middle, UPD units per degree.
void headingTape(const Pen& p, float u, float v, float w, float h, float heading, float upd, uint32_t tick, uint32_t text,
                 int font, bool numbers = true) {
    p.clip(u, v, w, h);
    const float cu = u + w * 0.5f, span = w * 0.5f / upd + 10.f;
    const int first = int(floorf_((heading - span) / 5.f)), last = int(floorf_((heading + span) / 5.f)) + 1;
    for (int i = first; i <= last; ++i) {
        const float b = i * 5.f, x = cu + (b - heading) * upd;
        const int deg = int(wrap360(b) + 0.5f) % 360;
        const bool ten = deg % 10 == 0, thirty = deg % 30 == 0;
        p.line(x, v + h, x, v + h - h * (thirty ? 0.42f : ten ? 0.30f : 0.18f), h * 0.05f, tick);
        if (thirty) {
            static const char* const pts[12] = {"N", "03", "06", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
            const int k = deg / 30;
            if (numbers || k % 3 == 0) p.textMid(pts[k], x, v + h * 0.30f, h * 0.36f, text, 1, font);
        }
    }
    p.unclip();
}
// A vertical tape: VALUE in the middle, UPV units per unit of value, ticks every STEP, labels every LABEL.
void valueTape(const Pen& p, float u, float v, float w, float h, float value, float upv, float step, float label,
               bool ticksLeft, uint32_t tick, uint32_t text, int font) {
    p.clip(u, v, w, h);
    const float cv = v + h * 0.5f, span = h * 0.5f / upv + step;
    const int first = int(floorf_((value - span) / step)), last = int(floorf_((value + span) / step)) + 1;
    for (int i = first; i <= last; ++i) {
        const float val = i * step;
        if (val < 0) continue;
        const float y = cv - (val - value) * upv;
        const bool big = fabsf_(val / label - floorf_(val / label + 0.5f)) < 0.001f;
        const float len = w * (big ? 0.22f : 0.12f);
        if (ticksLeft) p.line(u, y, u + len, y, h * 0.006f, tick);
        else p.line(u + w - len, y, u + w, y, h * 0.006f, tick);
        if (big) {
            Str s;
            s.num((long long)(val + 0.5f));
            p.textMid(s.c(), ticksLeft ? u + w * 0.30f : u + w * 0.70f, y, h * 0.075f, text, ticksLeft ? 0 : 2, font);
        }
    }
    p.unclip();
}
// A vehicle's outline, from the side (nose right) or from behind, turned by DEG (pitch nose up / roll right down).
void silhouette(const Pen& p, float cu, float cv, float size, float deg, bool side, uint32_t body, uint32_t wheel) {
    static const float sideBody[] = {-0.95f, 0.10f, -0.95f, -0.08f, -0.82f, -0.14f, -0.58f, -0.17f, -0.42f, -0.46f,
                                     0.26f, -0.46f, 0.48f, -0.18f, 0.88f, -0.12f, 0.97f, -0.02f, 0.97f, 0.10f};
    static const float rearBody[] = {-0.86f, 0.16f, -0.86f, -0.10f, -0.70f, -0.16f, -0.52f, -0.50f, 0.52f, -0.50f,
                                     0.70f, -0.16f, 0.86f, -0.10f, 0.86f, 0.16f};
    const float th = (side ? -deg : deg) * kDeg, c = cosf_(th), s = sinf_(th);
    auto put = [&](float x, float y, float* u, float* v) {
        *u = cu + (x * c - y * s) * size;
        *v = cv + (x * s + y * c) * size;
    };
    float q[24];
    const float* b = side ? sideBody : rearBody;
    const int n = side ? 10 : 8;
    for (int i = 0; i < n; ++i) put(b[2 * i], b[2 * i + 1], q + 2 * i, q + 2 * i + 1);
    p.poly(q, n, body);
    if (side) {
        float u, v;
        put(-0.58f, 0.12f, &u, &v);
        p.disc(u, v, size * 0.22f, wheel, 16);
        put(0.60f, 0.12f, &u, &v);
        p.disc(u, v, size * 0.22f, wheel, 16);
    } else {
        for (int k = -1; k <= 1; k += 2) {
            float w4[8];
            put(k * 0.84f, 0.05f, w4 + 0, w4 + 1);
            put(k * 0.56f, 0.05f, w4 + 2, w4 + 3);
            put(k * 0.56f, 0.42f, w4 + 4, w4 + 5);
            put(k * 0.84f, 0.42f, w4 + 6, w4 + 7);
            p.poly(w4, 4, wheel);
        }
    }
}
// An analog clock face's hands for H:M.
void clockHands(const Pen& p, float cu, float cv, float R, int h, int m, uint32_t hand, uint32_t centre) {
    const float am = m * 6.f * kDeg, ah = (float(h % 12) + m / 60.f) * 30.f * kDeg;
    needle(p, cu, cv, ah, R * 0.52f, R * 0.11f, R * 0.12f, hand, N_TAPER);
    needle(p, cu, cv, am, R * 0.80f, R * 0.08f, R * 0.14f, hand, N_TAPER);
    p.disc(cu, cv, R * 0.07f, centre, 12);
}

// ---- Small parts ----------------------------------------------------------------------------------------------------
void lamp(const Pen& p, float cu, float cv, float r, uint32_t c, bool on) {
    if (on) {
        p.disc(cu, cv, r * 2.2f, alpha(c, 0x22), 20);
        p.disc(cu, cv, r * 1.5f, alpha(c, 0x40), 20);
        p.disc(cu, cv, r, c, 20);
        p.disc(cu - r * 0.3f, cv - r * 0.3f, r * 0.35f, 0xFFFFFF90, 10);
    } else {
        p.disc(cu, cv, r, mix(c & 0xFFFFFF00u, 0x101010FF, 0.78f), 20);
    }
}
void screw(const Pen& p, float cu, float cv, float r, float turn = 0.6f) {
    p.disc(cu + r * 0.12f, cv + r * 0.16f, r, 0x00000070, 14);
    p.disc(cu, cv, r, 0xA4A8AFFF, 14);
    p.disc(cu - r * 0.08f, cv - r * 0.10f, r * 0.72f, 0xC9CDD3FF, 14);
    float u0, v0, u1, v1;
    along(cu, cv, turn, -r * 0.7f, 0, &u0, &v0);
    along(cu, cv, turn, r * 0.7f, 0, &u1, &v1);
    p.line(u0, v0, u1, v1, r * 0.22f, 0x3A3D42FF);
}
// A hex bolt head.
void bolt(const Pen& p, float cu, float cv, float r) {
    float q[12], s[12];
    for (int i = 0; i < 6; ++i) {
        const float a = i * kPi / 3.f + 0.3f;
        q[2 * i] = Pen::pu(cu, r, a), q[2 * i + 1] = Pen::pv(cv, r, a);
        s[2 * i] = q[2 * i] + r * 0.12f, s[2 * i + 1] = q[2 * i + 1] + r * 0.16f;
    }
    p.poly(s, 6, 0x00000080);
    p.poly(q, 6, 0x8E939BFF);
    p.disc(cu, cv, r * 0.62f, 0xB7BCC3FF, 12);
    p.disc(cu - r * 0.15f, cv - r * 0.15f, r * 0.25f, 0xE2E5EAFF, 8);
}
// Diagonal stripes across a rectangle, as on a hazard bar or an ambulance's chevrons.
void stripes(const Pen& p, float u, float v, float w, float h, uint32_t c1, uint32_t c2, float width, float lean = 1.f) {
    p.clip(u, v, w, h);
    p.rect(u, v, w, h, c1);
    for (float x = u - h * lean - width * 2; x < u + w + width; x += width * 2)
        p.quad(x, v + h, x + width, v + h, x + width + h * lean, v, x + h * lean, v, c2);
    p.unclip();
}
const char* compassPoint(float deg) {
    static const char* const pts[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    return pts[int(floorf_((deg + 22.5f) / 45.f)) & 7];
}
// A texture laid in squares of SIZE from (ou, ov), showing only inside the rectangle u, v, w, h.
void tile(const Pen& p, int tex, float u, float v, float w, float h, float ou, float ov, float size, float opacity = 1.f) {
    if (tex < 0 || w <= 0 || h <= 0) return;
    p.clip(u, v, w, h);
    const int i0 = int(floorf_((u - ou) / size)), i1 = int(floorf_((u + w - ou) / size));
    const int j0 = int(floorf_((v - ov) / size)), j1 = int(floorf_((v + h - ov) / size));
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) p.image(tex, ou + i * size, ov + j * size, size, size, opacity);
    p.unclip();
}
// A degree sign after a number
inline Str& deg(Str& s) { return s.add("\xC2\xB0"); }
