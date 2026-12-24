// Speedometer: cars: sports, muscle, classic sports, sedan, compact, SUV, pickup, off-road, lowrider.
// Part of speedometer.cpp. The helpers first are shared by the designs after them too.

// ---- Shared: a dial's housing, the classic dial's proportions, speed and rev dials, a clock -------------------------
void dialBody(const Pen& p, float cu, float cv, float R, uint32_t bezel, uint32_t inner, uint32_t face, bool chrome = false) {
    p.disc(cu + R * 0.03f, cv + R * 0.045f, R * 1.07f, 0x00000070);
    if (chrome) {
        metalRing(p, cu, cv, R * 0.95f, R * 1.06f, darken(bezel, 0.65f), bezel);
    } else {
        p.disc(cu, cv, R * 1.04f, bezel);
        p.disc(cu, cv, R * 0.985f, inner);
    }
    p.disc(cu, cv, R * 0.955f, face);
}
GaugeStyle classicStyle(uint32_t tick, uint32_t numeral, uint32_t needleC, uint32_t cap, uint32_t red, uint32_t caption,
                        int font, int kind = N_TAPER) {
    GaugeStyle g = {-135.f * kDeg, 135.f * kDeg, 0, 0, tick, tick, numeral, needleC, cap, red, caption, font, kind,
                    0.62f, 0.16f, 0.92f, 0.78f, 0.85f, 0.030f, 0.014f, 0.88f, 0.10f, 0.20f, 0.09f};
    return g;
}
float speedGauge(const Pen& p, float cu, float cv, float R, const Readout& r, const GaugeStyle& g, int most = 8,
                 int minors = 2, bool withNeedle = true, const char* caption = nullptr) {
    const float st = niceStep(r.dialMax, most), top = niceTop(r.dialMax, st);
    return gauge(p, cu, cv, R, r.spdG, top, st, 1.f, minors, -1.f, caption ? caption : r.UNIT, g, withNeedle);
}
float tachGauge(const Pen& p, float cu, float cv, float R, const Readout& r, const GaugeStyle& g,
                const char* caption = "RPM x1000", bool withNeedle = true) {
    const float top = r.rpmMax / 1000.f;
    return gauge(p, cu, cv, R, r.rpmG / 1000.f, top, top > 10.f ? 2.f : 1.f, 1.f, top > 10.f ? 4 : 2,
                 r.redline / 1000.f, caption, g, withNeedle);
}
void clockDial(const Pen& p, float cu, float cv, float R, const Readout& r, uint32_t tick, uint32_t numeral,
               uint32_t hand, int font, bool allNumbers = true) {
    for (int i = 0; i < 60; ++i) {
        const bool hour = i % 5 == 0;
        p.radial(cu, cv, R * (hour ? 0.79f : 0.86f), R * 0.92f, i * 6.f * kDeg, R * (hour ? 0.035f : 0.014f), tick);
    }
    for (int k = 1; k <= 12; ++k) {
        if (!allNumbers && k % 3) continue;
        Str n;
        n.num(k);
        const float a = k * 30.f * kDeg;
        p.textMid(n.c(), Pen::pu(cu, R * 0.63f, a), Pen::pv(cv, R * 0.63f, a), R * 0.17f, numeral, 1, font);
    }
    clockHands(p, cu, cv, R, r.hasClock ? r.hour : 10, r.hasClock ? r.minute : 10, hand, hand);
}
// A row of gear letters, the one in use lit: P R N D, the gear's number by the D.
void prndRow(const Pen& p, const Readout& r, float cu, float cv, float size, uint32_t on, uint32_t off, int font) {
    const char* const L[4] = {"P", "R", "N", "D"};
    const int now = !r.hasRpm ? (r.kmh < 0.5f ? 0 : 3) : r.gear < 0 ? 1 : r.gear == 0 ? (r.kmh < 0.5f ? 0 : 2) : 3;
    const float step = size * 1.05f;
    for (int i = 0; i < 4; ++i) {
        const float u = cu + (i - 1.5f) * step;
        p.textMid(L[i], u, cv, size, i == now ? on : off, 1, font);
    }
    if (now == 3 && r.hasRpm && r.gear > 0) {
        Str g;
        g.num(r.gear);
        p.textMid(g.c(), cu + 2.05f * step, cv + size * 0.18f, size * 0.62f, on, 1, font);
    }
}

// ---- Sports: a motorsport data display: rev bar across the top, a huge gear, the speed at the side --------------
void drawSports(const Readout& r, const Pen& p) {
    const float w = 0.40f, h = 0.19f;
    const bool retro = r.era == RETRO || r.era == CLASSIC, y2k = r.era == Y2K;
    const uint32_t accent = accentOr(r, retro ? 0xFF8A1AFF : y2k ? 0x34E6C8FF : 0xFF3B3BFF);
    const uint32_t lit = retro ? 0xFFB13BFF : y2k ? 0x9DF2FFFF : 0xFFFFFFFF;
    const uint32_t dim = retro ? 0x8A5A20FF : y2k ? 0x4C8A96FF : 0x8A93A3FF;
    const bool flash = r.shift && blink(r, 10.f);
    const uint32_t shiftC = retro ? 0xFF3A2AFF : 0x3A7BFFFF;
    p.rrect(0.005f, 0.007f, w, h, 0.022f, 0x00000080);
    p.grad(0, 0, w, h, 0x2A2B30FF, 0x141518FF, false, 0.022f);
    p.grad(0.010f, 0.010f, w - 0.020f, h - 0.020f, 0x08090BFF, 0x020203FF, false, 0.014f);
    // the rev bar: green, amber, red; all of it flashes at the shift point
    const float red = redFrac(r);
    Zones z = {red * 0.70f, red * 0.90f, retro ? lit : y2k ? 0x34E6C8FF : 0x2BFF6AFF, retro ? 0xFF7A1AFF : 0xFFD02AFF,
               0xFF2A3AFF, 0xFFFFFF12, 0xFF2A3A30};
    if (!r.hasRpm) z.warn = z.red = 2.f;
    if (flash) z.c0 = z.c1 = z.c2 = shiftC;
    segBar(p, 0.022f, 0.022f, w - 0.044f, 0.026f, 32, revOrSpeed(r), z, 0.24f);
    if (r.hasRpm) {
        const int top = iround(r.rpmMax / 1000.f);
        for (int k = 0; k <= top; ++k) {
            Str n;
            n.num(k);
            p.textMid(n.c(), 0.022f + (w - 0.044f) * k / top, 0.058f, 0.010f, k * 1000.f >= r.redline ? 0xFF4A4AFF : dim, 1, F_SEMI);
        }
    }
    // the gear, in the middle, huge
    Str g;
    gearStr(g, r);
    if (retro) sevenSeg(p, g.c(), w * 0.5f, 0.070f, 0.074f, flash ? shiftC : lit, alpha(lit, 0x16), 1);
    else p.textMid(g.c(), w * 0.5f, 0.110f, 0.100f, flash ? shiftC : lit, 1, y2k ? F_SEMI : F_BLACK);
    // left: revs and the best speed
    p.textMid("RPM", 0.026f, 0.078f, 0.010f, dim, 0, F_SEMI);
    Str rv;
    if (r.hasRpm) rpmStr(rv, r);
    else rv.add("-");
    p.textMid(rv.c(), 0.026f, 0.095f, 0.022f, lit, 0, F_SEMI);
    p.textMid("TOP", 0.026f, 0.118f, 0.010f, dim, 0, F_SEMI);
    Str top;
    top.num(iround(r.peak));
    p.textMid(top.c(), 0.026f, 0.135f, 0.022f, lit, 0, F_SEMI);
    // right: the speed
    Str sp;
    speedStr(sp, r);
    if (retro) sevenSeg(p, sp.c(), w - 0.026f, 0.076f, 0.044f, lit, alpha(lit, 0x16), 2);
    else p.textMid(sp.c(), w - 0.026f, 0.100f, 0.050f, lit, 2, y2k ? F_SEMI : F_BLACK_IT);
    p.textMid(r.UNIT, w - 0.026f, 0.134f, 0.011f, accent, 2, F_SEMI);
    // the bottom line: the mode, time in the car, the clock
    p.rect(0.022f, 0.150f, w - 0.044f, 0.001f, 0xFFFFFF20);
    p.textMid("SPORT", 0.026f, 0.164f, 0.011f, accent, 0, F_SEMI);
    Str t;
    t.add("TIME ");
    elapsedStr(t, r.inside);
    p.textMid(t.c(), w * 0.5f, 0.164f, 0.011f, dim, 1, F_SEMI);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), w - 0.026f, 0.164f, 0.011f, lit, 2, F_SEMI);
    engineLamp(p, r, w * 0.5f, 0.058f, 0.010f);
    nameTag(p, r, 0.004f, -0.014f, 0.017f, 0xF0F2F5FF, 0, F_SEMI);
}

// ---- Muscle: twin big dials on a striped gunmetal plate, a shift knob for the gear -------------------------------
void drawMuscle(const Readout& r, const Pen& p) {
    // the era's dials: cream (before 1970), black with orange (70s, 80s), black with yellow (90s, 00s), modern red
    struct Look { uint32_t bezel, inner, face, tick, needle, red, stripe; int font; };
    static const Look looks[4] = {
        {0xD8DCE0FF, 0x8A8F96FF, 0xF4F1EAFF, 0x151515FF, 0xFF6A00FF, 0xD02A22FF, 0x9A2A1AFF, F_IMPACT},
        {0xB4B8BEFF, 0x3A3D42FF, 0x0B0B0CFF, 0xF2F2F2FF, 0xFF7A00FF, 0xE0302AFF, 0xFF7A00FF, F_IMPACT},
        {0xB4B8BEFF, 0x3A3D42FF, 0x0B0B0CFF, 0xF2F2F2FF, 0xFFD000FF, 0xE0302AFF, 0xFFD000FF, F_IMPACT},
        {0x9EA3AAFF, 0x26282CFF, 0x0E0F11FF, 0xF4F4F4FF, 0xFF2A1AFF, 0xE0302AFF, 0xD81E1EFF, F_BLACK_IT}};
    const Look& L = looks[r.era < 0 || r.era > 3 ? 3 : r.era];
    const uint32_t stripe = accentOr(r, L.stripe);
    const float R = 0.088f, cuS = 0.3314f, cv = 0.1269f, cuT = 0.129f;
    const float left = 0.027f, top = 0.0213f, ph = 0.2077f, right = 0.436f, mid = (cuS + cuT) * 0.5f;
    p.rect(left + 0.004f, top + 0.005f, right - left, ph, 0x00000070);
    p.grad(left, top, right - left, ph, 0x2A2B2FEE, 0x141517EE);
    p.rect(mid - 0.016f, top, 0.011f, ph, alpha(stripe, 0xD0));
    p.rect(mid + 0.005f, top, 0.011f, ph, alpha(stripe, 0xD0));
    p.rect(left, top, right - left, 0.003f, 0x6A6E75FF);
    p.rect(left, top + ph - 0.003f, right - left, 0.003f, 0x0A0A0BFF);
    GaugeStyle g = classicStyle(L.tick, L.tick, L.needle, 0x1A1A1CFF, L.red, stripe, L.font);
    g.capR = 0.09f;
    // the speedometer, on the right
    p.disc(cuS, cv, R * 1.10f, 0x2A2C30FF);
    dialBody(p, cuS, cv, R, L.bezel, L.inner, L.face);
    speedGauge(p, cuS, cv, R, r, g);
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cuS, cv + R * 0.52f, R * 0.20f, L.tick, 1, F_IMPACT);
    // the tachometer on the left, or a clock where the revs can't be read
    p.disc(cuT, cv, R * 1.10f, 0x2A2C30FF);
    dialBody(p, cuT, cv, R, L.bezel, L.inner, L.face);
    if (r.hasRpm) tachGauge(p, cuT, cv, R, r, g);
    else clockDial(p, cuT, cv, R, r, L.tick, L.tick, L.needle, L.font);
    // the gear on a shift knob between them
    if (r.hasRpm) {
        const float kx = mid, ky = cv + R * 0.86f, kr = 0.022f;
        const bool flash = r.shift && blink(r, 8.f);
        p.disc(kx + kr * 0.08f, ky + kr * 0.12f, kr * 1.1f, 0x00000090, 24);
        metalRing(p, kx, ky, kr * 0.80f, kr, 0x6A6E75FF, 0xF2F4F7FF, 16);
        p.disc(kx, ky, kr * 0.80f, flash ? 0xD02A22FF : 0x111214FF, 24);
        Str gr;
        gearStr(gr, r);
        p.textMid(gr.c(), kx, ky, kr * 1.2f, 0xF7F7F7FF, 1, F_IMPACT);
    }
    engineLamp(p, r, mid, top + 0.018f, 0.011f);
    nameTag(p, r, right - 0.004f, top - 0.016f, 0.022f, L.font == F_BLACK_IT ? 0xFFFFFFFF : stripe, 2, F_IMPACT);
    p.textMid("MUSCLE", left + 0.004f, top - 0.010f, 0.012f, 0xC9CDD2FF, 0, F_SEMI);
}

// ---- Classic sports: a walnut fascia, chrome-ringed speedometer and tachometer, a clock between ------------------
void drawClassicSports(const Readout& r, const Pen& p) {
    const float w = 0.44f, h = 0.20f;
    struct Look { uint32_t face, edge, ink, needle; int font, kind; };
    static const Look looks[4] = {
        {0xEFE6CFFF, 0xD3C6A6FF, 0x1A1A1AFF, 0x1A1A1AFF, F_SERIF, N_SWORD},   // before 1970: cream, serif
        {0x121212FF, 0x1E1E1EFF, 0xF2F2F2FF, 0xFF6A10FF, F_COND, N_TAPER},    // 70s, 80s: black, orange needles
        {0xD9DDE2FF, 0xAEB4BCFF, 0x15171BFF, 0xE0201AFF, F_SEMI, N_SWORD},    // 90s, 00s: silver faces
        {0x0E0F12FF, 0x1C1E22FF, 0xF4F4F4FF, 0xFF2A1AFF, F_UI, N_SWORD}};
    const Look& L = looks[r.era < 0 || r.era > 3 ? 0 : r.era];
    p.rrect(0.005f, 0.007f, w, h, 0.012f, 0x00000080);
    const int wood = texture(T_WALNUT);
    if (wood >= 0) {
        p.clip(0, 0, w, h);
        p.image(wood, 0, 0, w, h);
        p.unclip();
    } else {
        p.rrect(0, 0, w, h, 0.012f, 0x5A3418FF);
    }
    p.grad(0, h * 0.4f, w, h * 0.6f, 0x00000000, 0x00000070);
    p.grad(0, 0.006f, w, 0.020f, 0xFFFFFF26, 0xFFFFFF00);
    p.grad(0, 0, w, 0.006f, 0xF4F6F8FF, 0x7A7F86FF);
    p.grad(0, h - 0.006f, w, 0.006f, 0xC9CDD3FF, 0x5A5F66FF);
    GaugeStyle g = classicStyle(L.ink, L.ink, L.needle, 0x1A1A1AFF, 0xC8261EFF, L.ink, L.font, L.kind);
    g.face = L.face, g.faceEdge = L.edge;
    const float R = 0.080f, cv = 0.099f, cuT = 0.106f, cuS = 0.334f;
    // tachometer
    p.disc(cuT + 0.003f, cv + 0.005f, R * 1.12f, 0x00000080);
    metalRing(p, cuT, cv, R * 0.98f, R * 1.10f, 0x5C6168FF, 0xF6F8FAFF);
    if (r.hasRpm) tachGauge(p, cuT, cv, R, r, g, "x1000");
    else {
        p.disc(cuT, cv, R, L.face);
        clockDial(p, cuT, cv, R, r, L.ink, L.ink, L.needle, L.font);
    }
    if (r.hasRpm) {
        Str gr;
        gearStr(gr, r);
        p.rrect(cuT - 0.009f, cv + R * 0.52f, 0.018f, 0.017f, 0.002f, 0x0A0A0AFF);
        p.textMid(gr.c(), cuT, cv + R * 0.52f + 0.0085f, 0.013f, 0xF2F2F2FF, 1, F_SEMI);
    }
    glare(p, cuT, cv, R);
    // speedometer, with an odometer for the trip
    p.disc(cuS + 0.003f, cv + 0.005f, R * 1.12f, 0x00000080);
    metalRing(p, cuS, cv, R * 0.98f, R * 1.10f, 0x5C6168FF, 0xF6F8FAFF);
    g.capR = 0.09f;
    const float st = niceStep(r.dialMax, 8);
    gauge(p, cuS, cv, R, r.spdG, niceTop(r.dialMax, st), st, 1.f, 2, -1.f, nullptr, g, false);
    p.textMid(r.unit, cuS, cv - R * 0.30f, R * 0.12f, L.ink, 1, L.font);
    Str od;
    od.num((long long)(r.trip * 10.f) % 100000, 5, '0');
    const float ow = 0.042f, ou = cuS - ow * 0.5f, ov = cv + R * 0.24f, oh = 0.013f;
    p.rect(ou, ov, ow, oh, 0x0A0A0AFF);
    for (int i = 0; i < 5; ++i) {
        const char c[2] = {od.s[i], 0};
        if (i == 4) p.rect(ou + ow * 0.8f, ov, ow * 0.2f, oh, 0xEDEDEDFF);
        p.textMid(c, ou + ow * (i + 0.5f) / 5.f, ov + oh * 0.5f, 0.0095f, i == 4 ? 0x0A0A0AFF : 0xEDEDEDFF, 1, F_SEMI);
    }
    const float a = -135.f * kDeg + 270.f * kDeg * clampf(r.spdG / niceTop(r.dialMax, st), 0.f, 1.03f);
    needle(p, cuS, cv, a, R * 0.88f, R * 0.10f, R * 0.20f, L.needle, L.kind);
    p.disc(cuS, cv, R * 0.09f, 0x1A1A1AFF, 20);
    p.disc(cuS - R * 0.02f, cv - R * 0.02f, R * 0.035f, 0xC9CDD2FF, 12);
    glare(p, cuS, cv, R);
    // the clock between them
    const float cR = 0.036f, ccu = w * 0.5f, ccv = 0.072f;
    p.disc(ccu + 0.002f, ccv + 0.003f, cR * 1.14f, 0x00000080);
    metalRing(p, ccu, ccv, cR * 0.96f, cR * 1.12f, 0x5C6168FF, 0xF6F8FAFF, 20);
    p.disc(ccu, ccv, cR, L.face);
    clockDial(p, ccu, ccv, cR, r, L.ink, L.ink, L.ink, L.font, false);
    glare(p, ccu, ccv, cR);
    engineLamp(p, r, ccu, 0.128f, 0.011f);
    // the name on a brass plate
    if (g_showName && r.info->name[0]) {
        p.grad(ccu - 0.055f, 0.150f, 0.110f, 0.022f, 0xEBD08FFF, 0xA8843FFF, false, 0.003f);
        p.outline(ccu - 0.055f, 0.150f, 0.110f, 0.022f, 0.003f, 0.0012f, 0x6E5523FF);
        p.textMid(r.info->name, ccu, 0.161f, 0.0115f, 0x3A2A10FF, 1, F_SERIF);
    }
}

// ---- Sedan: a wide virtual cockpit: speed and revs as rings, the road and the gear between ----------------------
void ringGauge(const Pen& p, float cu, float cv, float R, float frac, float redF, uint32_t accent, uint32_t lit,
               uint32_t dim, float top, float step, bool flash) {
    const float a0 = -135.f * kDeg, a1 = 135.f * kDeg, span = a1 - a0;
    p.band(cu, cv, R * 0.86f, R * 0.96f, a0, a1, 0xFFFFFF12);
    if (redF < 1.f) p.band(cu, cv, R * 0.86f, R * 0.96f, a0 + span * redF, a1, 0xFF303040);
    const float f = sat(frac);
    const int pieces = 12;
    for (int i = 0; i < pieces && f > 0; ++i) {
        const float b0 = a0 + span * f * i / pieces, b1 = a0 + span * f * (i + 1) / pieces + 0.004f;
        const float at = f * (i + 1) / pieces;
        uint32_t c = at > redF ? 0xFF3B4AFF : mix(alpha(accent, 0x70), accent, at * 1.6f);
        if (flash) c = 0xFF3B4AFF;
        p.band(cu, cv, R * 0.86f, R * 0.96f, b0, b1, c);
    }
    p.radial(cu, cv, R * 0.82f, R * 1.0f, a0 + span * f, R * 0.035f, 0xFFFFFFFF);
    for (float v = 0; v <= top + 0.01f; v += step) {
        const float a = a0 + span * v / top;
        p.radial(cu, cv, R * 0.78f, R * 0.83f, a, R * 0.02f, alpha(lit, 0x90));
        Str n;
        n.num(iround(v));
        p.textMid(n.c(), Pen::pu(cu, R * 0.66f, a), Pen::pv(cv, R * 0.66f, a), R * 0.11f, dim, 1, F_SEMI);
    }
}
void drawSedan(const Readout& r, const Pen& p) {
    const float w = 0.42f, h = 0.17f;
    const bool vfd = r.era == RETRO, y2k = r.era == Y2K, old = r.era == CLASSIC;
    const uint32_t lit = vfd ? 0x5CFFB0FF : y2k ? 0x9AD8FFFF : old ? 0xF2E4C2FF : 0xF4F7FBFF;
    const uint32_t dim = vfd ? 0x2E8A62FF : y2k ? 0x56789AFF : old ? 0x9C8C6CFF : 0x8C96A8FF;
    const uint32_t accent = accentOr(r, vfd ? 0x5CFFB0FF : y2k ? 0xFF3A2AFF : old ? 0xD8B46AFF : 0x2EC5FFFF);
    const bool flash = r.shift && blink(r, 8.f);
    p.rrect(0.005f, 0.007f, w, h, 0.030f, 0x00000080);
    p.grad(0, 0, w, h, 0x0D121AF2, 0x05070BF2, false, 0.030f);
    p.outline(0, 0, w, h, 0.030f, 0.0012f, 0xFFFFFF1C);
    const float R = 0.074f, cv = 0.086f, cuS = 0.090f, cuR = 0.330f;
    // speed ring
    const float st = niceStep(r.dialMax, 7);
    ringGauge(p, cuS, cv, R, speedFrac(r), 2.f, accent, lit, dim, niceTop(r.dialMax, st), st, false);
    Str sp;
    speedStr(sp, r);
    if (vfd) sevenSeg(p, sp.c(), cuS, cv - R * 0.24f, R * 0.40f, lit, alpha(lit, 0x14), 1);
    else p.textMid(sp.c(), cuS, cv, R * 0.42f, lit, 1, F_SEMI);
    p.textMid(r.unit, cuS, cv + R * 0.34f, R * 0.13f, dim, 1, F_SEMI);
    Str tr;
    tripStr(tr, r);
    p.textMid(tr.c(), cuS, cv + R * 0.80f, R * 0.12f, dim, 1, F_SEMI);
    // rev ring, the gear in it (a compass where the revs can't be read)
    if (r.hasRpm) {
        const float top = r.rpmMax / 1000.f;
        ringGauge(p, cuR, cv, R, rpmFrac(r), redFrac(r), accent, lit, dim, top, top > 10.f ? 2.f : 1.f, flash);
        Str gr;
        gearStr(gr, r);
        if (vfd) sevenSeg(p, gr.c(), cuR, cv - R * 0.24f, R * 0.44f, lit, alpha(lit, 0x14), 1);
        else p.textMid(gr.c(), cuR, cv, R * 0.46f, flash ? 0xFF3B4AFF : lit, 1, F_SEMI);
        p.textMid("x1000 rpm", cuR, cv + R * 0.36f, R * 0.11f, dim, 1, F_SEMI);
    } else {
        p.ring(cuR, cv, R * 0.95f, R * 0.96f, 0xFFFFFF30);
        compassCard(p, cuR, cv, R * 0.92f, r.heading, alpha(lit, 0x90), dim, accent, F_SEMI, false);
        p.tri(cuR, cv - R * 0.98f, cuR - R * 0.07f, cv - R * 1.10f, cuR + R * 0.07f, cv - R * 1.10f, accent);
    }
    // between: the time, the road ahead, the heading, the gear letters
    const float cu = w * 0.5f;
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), cu, 0.030f, 0.016f, lit, 1, F_SEMI);
    const float vt = 0.052f, vb = 0.118f;
    p.quad(cu - 0.003f, vt, cu + 0.003f, vt, cu + 0.034f, vb, cu - 0.034f, vb, 0xFFFFFF08);
    p.line(cu - 0.004f, vt, cu - 0.034f, vb, 0.0016f, alpha(lit, 0x70));
    p.line(cu + 0.004f, vt, cu + 0.034f, vb, 0.0016f, alpha(lit, 0x70));
    const float flow = phase(r, maxf(0.15f, 6.f / maxf(r.kmh, 1.f)));
    for (int i = 0; i < 3; ++i) {
        const float t0 = fracf((i + flow) / 3.f), t1 = minf(1.f, t0 + 0.12f);
        p.line(cu, vt + (vb - vt) * t0 * t0, cu, vt + (vb - vt) * t1 * t1, 0.0012f + 0.0018f * t0, alpha(lit, 0x80));
    }
    p.rrect(cu - 0.007f, vb - 0.020f, 0.014f, 0.016f, 0.003f, accent);
    Str hd;
    headingStr(hd, r.heading);
    p.textMid(hd.c(), cu, 0.131f, 0.011f, dim, 1, F_SEMI);
    prndRow(p, r, cu - 0.004f, 0.152f, 0.012f, accent, alpha(dim, 0x90), F_SEMI);
    engineLamp(p, r, cuR, cv + R * 0.80f, 0.010f);
    nameTag(p, r, 0.012f, -0.014f, 0.017f, 0xEEF2F8FF, 0, F_SEMI);
}

// ---- Compact: one round bubble: a ring for the speed, the number inside -------------------------------------------
void drawCompact(const Readout& r, const Pen& p) {
    const float cu = 0.12f, cv = 0.12f, R = 0.112f;
    const uint32_t accent = accentOr(r, 0x6FE3C8FF);
    if (r.era == CLASSIC || r.era == RETRO) {
        // an older small car's one round dial: chrome, a needle, a little odometer
        const bool old = r.era == CLASSIC;
        dialBody(p, cu, cv, R * 0.92f, 0xE6E9EDFF, 0, old ? 0xEFE6CFFF : 0x111111FF, true);
        GaugeStyle g = classicStyle(old ? 0x1A1A1AFF : 0xF2F2F2FF, old ? 0x1A1A1AFF : 0xF2F2F2FF, old ? 0x1A1A1AFF : 0xFF6A10FF,
                                    0x1A1A1AFF, 0xC8261EFF, old ? 0x5A4632FF : 0xFF6A10FF, old ? F_SERIF : F_COND,
                                    old ? N_SWORD : N_TAPER);
        speedGauge(p, cu, cv, R * 0.92f, r, g);
        Str sp;
        speedStr(sp, r, 3, ' ');
        p.rect(cu - 0.024f, cv + R * 0.44f, 0.048f, 0.020f, old ? 0x1A1A1AFF : 0x2A1A08FF);
        if (old) p.textMid(sp.c(), cu, cv + R * 0.44f + 0.010f, 0.015f, 0xEDEDEDFF, 1, F_SEMI);
        else sevenSeg(p, sp.c(), cu, cv + R * 0.44f + 0.003f, 0.014f, 0xFFB13BFF, 0xFFB13B18, 1);
        glare(p, cu, cv, R * 0.92f);
        nameTag(p, r, cu, -0.010f, 0.016f, 0xF2F2F2FF, 1, F_SEMI);
        return;
    }
    // a glossy body-coloured ring round a dark face
    p.disc(cu + 0.004f, cv + 0.006f, R, 0x00000080);
    p.disc(cu, cv, R, darken(accent, 0.35f));
    p.band(cu, cv, R * 0.93f, R, -2.4f, 0.3f, lighten(accent, 0.25f));
    p.band(cu, cv, R * 0.955f, R * 0.985f, -2.0f, -0.4f, 0xFFFFFF60);
    p.disc(cu, cv, R * 0.90f, 0x0F141CFF);
    const float a0 = -120.f * kDeg, a1 = 120.f * kDeg;
    arcBar(p, cu, cv, R * 0.74f, R * 0.84f, a0, a1, speedFrac(r), 0xFFFFFF14, accent);
    const float st = niceStep(r.dialMax, 6), top = niceTop(r.dialMax, st);
    for (float v = 0; v <= top + 0.01f; v += st) {
        const float a = a0 + (a1 - a0) * v / top;
        Str n;
        n.num(iround(v));
        p.textMid(n.c(), Pen::pu(cu, R * 0.63f, a), Pen::pv(cv, R * 0.63f, a), R * 0.085f, 0x9AA6B5FF, 1, F_UI);
    }
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv - 0.004f, R * 0.36f, 0xFFFFFFFF, 1, F_UI);
    p.textMid(r.unit, cu, cv + 0.028f, R * 0.11f, accent, 1, F_UI);
    if (r.hasRpm) {
        p.rrect(cu - 0.034f, cv + 0.046f, 0.068f, 0.007f, 0.0035f, 0xFFFFFF18);
        p.rrect(cu - 0.034f, cv + 0.046f, maxf(0.007f, 0.068f * sat(rpmFrac(r))), 0.007f, 0.0035f,
                r.shift ? 0xFF4A4AFF : lighten(accent, 0.3f));
        p.textMid("rpm", cu, cv + 0.064f, R * 0.08f, 0x7C8898FF, 1, F_UI);
        Str gr;
        gearStr(gr, r);
        p.ring(cu, cv - 0.054f, 0.012f, 0.0135f, accent);
        p.textMid(gr.c(), cu, cv - 0.054f, 0.014f, 0xFFFFFFFF, 1, F_UI);
    }
    engineLamp(p, r, cu, cv + 0.080f, 0.009f);
    nameTag(p, r, cu, -0.010f, 0.016f, 0xF2F2F2FF, 1, F_UI);
}

// ---- SUV: a speedometer and a terrain screen: heading tape, how it sits, height -----------------------------------
void drawSuv(const Readout& r, const Pen& p) {
    const float w = 0.42f, h = 0.19f;
    const EraLook& e = eraOf(r);
    const bool warm = r.era != MODERN;
    const uint32_t accent = accentOr(r, warm ? 0xFF8C1AFF : 0xFFB020FF);
    const uint32_t lit = warm ? e.lit : 0xF2F5F9FF, dim = warm ? e.dim : 0x8C96A8FF;
    p.rrect(0.005f, 0.007f, w, h, 0.020f, 0x00000080);
    p.grad(0, 0, w, h, 0x1E2126F0, 0x0D0F12F0, false, 0.020f);
    p.outline(0, 0, w, h, 0.020f, 0.0012f, 0xFFFFFF18);
    // the speedometer
    const float cu = 0.098f, cv = 0.098f, R = 0.082f;
    GaugeStyle g = {-135.f * kDeg, 135.f * kDeg, 0x0A0C10FF, 0x181B21FF, lit, alpha(lit, 0x70), lit, accent,
                    0x22262CFF, 0, dim, F_SEMI, N_SWORD, 0.70f, 0.12f, 0.96f, 0.86f, 0.91f, 0.022f, 0.010f, 0.90f,
                    0.07f, 0.16f, 0.10f};
    p.disc(cu, cv, R * 1.03f, 0x2A2E35FF);
    speedGauge(p, cu, cv, R, r, g, 8, 2, true, "");
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv + R * 0.46f, R * 0.22f, lit, 1, F_SEMI);
    p.textMid(r.unit, cu, cv + R * 0.66f, R * 0.11f, dim, 1, F_SEMI);
    // the terrain screen
    const float su = 0.195f, sv = 0.016f, sw = 0.210f, sh = 0.158f;
    p.rrect(su, sv, sw, sh, 0.012f, 0x06080BFF);
    p.outline(su, sv, sw, sh, 0.012f, 0.0012f, alpha(accent, 0x50));
    headingTape(p, su + 0.010f, sv + 0.008f, sw - 0.020f, 0.030f, r.heading, 0.0016f, alpha(lit, 0xA0), lit, F_SEMI);
    p.tri(su + sw * 0.5f, sv + 0.040f, su + sw * 0.5f - 0.004f, sv + 0.047f, su + sw * 0.5f + 0.004f, sv + 0.047f, accent);
    const float pu = su + sw * 0.27f, ru = su + sw * 0.73f, iv = sv + 0.084f;
    p.line(pu - 0.040f, iv + 0.012f, pu + 0.040f, iv + 0.012f, 0.001f, 0xFFFFFF30);
    p.line(ru - 0.034f, iv + 0.012f, ru + 0.034f, iv + 0.012f, 0.001f, 0xFFFFFF30);
    silhouette(p, pu, iv, 0.030f, r.hasTilt ? clampf(r.pitch, -45.f, 45.f) : 0.f, true, lit, 0x30343AFF);
    silhouette(p, ru, iv, 0.026f, r.hasTilt ? clampf(r.roll, -45.f, 45.f) : 0.f, false, lit, 0x30343AFF);
    Str pt, rl;
    pt.add("PITCH ");
    rl.add("ROLL ");
    if (r.hasTilt) deg(pt.num(iround(fabsf_(r.pitch)))), deg(rl.num(iround(fabsf_(r.roll))));
    else pt.add("-"), rl.add("-");
    p.textMid(pt.c(), pu, sv + 0.122f, 0.011f, dim, 1, F_SEMI);
    p.textMid(rl.c(), ru, sv + 0.122f, 0.011f, dim, 1, F_SEMI);
    Str al;
    al.add("ALT ");
    altStr(al, r);
    p.textMid(al.c(), su + 0.010f, sv + sh - 0.013f, 0.011f, lit, 0, F_SEMI);
    Str gr;
    if (r.hasRpm) {
        gr.add(r.gear < 0 ? "R" : r.gear == 0 ? "N" : "D");
        if (r.gear > 0) gr.num(r.gear);
    }
    p.textMid(gr.c(), su + sw * 0.5f, sv + sh - 0.013f, 0.012f, accent, 1, F_SEMI);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), su + sw - 0.010f, sv + sh - 0.013f, 0.011f, lit, 2, F_SEMI);
    engineLamp(p, r, cu, cv - R * 0.40f, 0.010f);
    nameTag(p, r, 0.006f, -0.014f, 0.017f, 0xF0F2F5FF, 0, F_SEMI);
}

// ---- Pickup: big square-bezel gauges, a column of gear letters, a compass; a 50s truck gets a ribbon speedo --------
void drawPickup(const Readout& r, const Pen& p) {
    const float w = 0.42f, h = 0.21f;
    const uint32_t chrome = 0xC9CED5FF;
    p.rrect(0.005f, 0.007f, w, h, 0.022f, 0x00000080);
    p.grad(0, 0, w, h, 0x1C1D21F2, 0x0B0C0EF2, false, 0.022f);
    p.outline(0, 0, w, h, 0.022f, 0.003f, chrome);
    if (r.era == CLASSIC) {
        // a ribbon speedometer across a chrome housing, a clock and the trip below
        const float hu = 0.020f, hv = 0.026f, hw = w - 0.040f, hh = 0.090f;
        p.grad(hu, hv, hw, hh, 0xF2F4F6FF, 0x6E737AFF, false, 0.012f);
        p.grad(hu + 0.006f, hv + 0.006f, hw - 0.012f, hh - 0.012f, 0xF3EAD3FF, 0xDCCFAEFF, false, 0.008f);
        const float su = hu + 0.020f, sw = hw - 0.040f, sv = hv + 0.020f;
        const float st = niceStep(r.dialMax, 10), top = niceTop(r.dialMax, st);
        for (float v = 0; v <= top + 0.01f; v += st * 0.5f) {
            const float x = su + sw * v / top;
            const bool big = fabsf_(v / st - floorf_(v / st + 0.5f)) < 0.01f;
            p.rect(x - 0.0006f, sv + 0.010f, 0.0012f, big ? 0.012f : 0.007f, 0x2A2218FF);
            if (big) {
                Str n;
                n.num(iround(v));
                p.textMid(n.c(), x, sv + 0.002f, 0.010f, 0x2A2218FF, 1, F_SERIF);
            }
        }
        p.rect(su, sv + 0.030f, sw, 0.016f, 0x2A2218FF);
        p.grad(su, sv + 0.032f, sw * sat(speedFrac(r)), 0.012f, 0xE0281EFF, 0xA0140EFF);
        p.textMid(r.UNIT, su + sw * 0.5f, sv + 0.058f, 0.010f, 0x5A4632FF, 1, F_SERIF);
        const float cR = 0.038f, ccu = 0.080f, ccv = 0.160f;
        dialBody(p, ccu, ccv, cR, 0xE6E9EDFF, 0, 0xF3EAD3FF, true);
        clockDial(p, ccu, ccv, cR, r, 0x2A2218FF, 0x2A2218FF, 0x2A2218FF, F_SERIF, false);
        Str od;
        od.add("TRIP ");
        tripStr(od, r);
        p.textMid(od.c(), 0.140f, 0.150f, 0.012f, 0xF3EAD3FF, 0, F_SERIF);
        Str hd;
        headingStr(hd, r.heading);
        p.textMid(hd.c(), 0.140f, 0.172f, 0.012f, 0xD8B46AFF, 0, F_SERIF);
        Str sp;
        speedStr(sp, r);
        p.textMid(sp.c(), w - 0.030f, 0.160f, 0.036f, 0xF3EAD3FF, 2, F_SERIF_BOLD);
        engineLamp(p, r, 0.300f, 0.190f, 0.010f);
        nameTag(p, r, 0.010f, -0.014f, 0.018f, 0xF3EAD3FF, 0, F_SERIF);
        return;
    }
    struct Look { uint32_t face, edge, ink, needle; int font, kind; };
    static const Look looks[3] = {
        {0x101010FF, 0x1C1C1CFF, 0xF2F2F2FF, 0xFF8C1AFF, F_COND, N_TAPER},   // 70s, 80s: black, orange needles
        {0xF2F2EEFF, 0xD6D6D0FF, 0x15171BFF, 0xD81E1EFF, F_SEMI, N_SWORD},  // 90s, 00s: white faces
        {0x0E0F12FF, 0x1B1D21FF, 0xF4F4F4FF, 0xFF3020FF, F_UI, N_SWORD}};   // newer: black, red needles
    const Look& L = looks[r.era == RETRO ? 0 : r.era == Y2K ? 1 : 2];
    const uint32_t accent = accentOr(r, 0xFF8C1AFF);
    GaugeStyle g = classicStyle(L.ink, L.ink, L.needle, 0x202226FF, 0xD8261EFF, L.ink, L.font, L.kind);
    g.face = L.face, g.faceEdge = L.edge, g.numR = 0.64f, g.numSize = 0.15f;
    const float R = 0.072f, cv = 0.107f, cuL = 0.101f, cuR = 0.319f, box = 0.170f;
    for (int i = 0; i < 2; ++i) {
        const float cu = i ? cuR : cuL;
        p.rrect(cu - box * 0.5f + 0.003f, cv - box * 0.5f + 0.005f, box, box, 0.032f, 0x00000080);
        p.grad(cu - box * 0.5f, cv - box * 0.5f, box, box, 0x2A2C31FF, 0x0D0E10FF, false, 0.032f);
        p.outline(cu - box * 0.5f, cv - box * 0.5f, box, box, 0.032f, 0.0035f, chrome);
        p.disc(cu, cv, R * 1.03f, 0x050505FF);
    }
    if (r.hasRpm) tachGauge(p, cuL, cv, R, r, g);
    else {
        p.disc(cuL, cv, R, L.face);
        clockDial(p, cuL, cv, R, r, L.ink, L.ink, L.needle, L.font);
    }
    speedGauge(p, cuR, cv, R, r, g);
    glare(p, cuL, cv, R);
    glare(p, cuR, cv, R);
    // the middle: a compass, then the gear letters down a column
    const float cu = w * 0.5f;
    p.rrect(cu - 0.020f, 0.022f, 0.040f, 0.024f, 0.004f, 0x0C1A10FF);
    p.textMid(compassPoint(r.heading), cu, 0.034f, 0.015f, 0x7CFF9CFF, 1, F_SEMI);
    static const char* const L6[6] = {"P", "R", "N", "D", "2", "1"};
    const int now = !r.hasRpm ? -1 : r.gear < 0 ? 1 : r.gear == 0 ? (r.kmh < 0.5f ? 0 : 2) : r.gear == 1 ? 5 : r.gear == 2 ? 4 : 3;
    for (int i = 0; i < 6; ++i) {
        const float v = 0.064f + i * 0.021f;
        if (i == now) p.rrect(cu - 0.010f, v - 0.0095f, 0.020f, 0.019f, 0.003f, accent);
        p.textMid(L6[i], cu, v, 0.014f, i == now ? 0x111111FF : 0x8A8F98FF, 1, F_SEMI);
    }
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cuR, cv + R * 0.60f, R * 0.20f, L.ink, 1, F_SEMI);
    engineLamp(p, r, cu, 0.196f, 0.010f);
    nameTag(p, r, 0.010f, -0.014f, 0.018f, 0xF2F2F2FF, 0, F_SEMI);
}

// ---- Off-road: a bolted plate: speedometer, pitch and roll inclinometers, height and heading ------------------------
void inclinometer(const Pen& p, float cu, float cv, float R, float degrees, bool side, bool known, uint32_t accent) {
    p.disc(cu + R * 0.04f, cv + R * 0.06f, R * 1.08f, 0x00000070);
    metalRing(p, cu, cv, R * 0.96f, R * 1.08f, 0x2A2D33FF, 0xC9CED5FF, 20);
    p.disc(cu, cv, R * 0.96f, 0x0C0D0FFF);
    // the scale over the top: every 10 degrees to 40, red past 30
    for (int k = -4; k <= 4; ++k) {
        const float a = k * 10.f * kDeg;
        p.radial(cu, cv, R * (k % 2 ? 0.80f : 0.74f), R * 0.90f, a, R * 0.035f, (k >= 3 || k <= -3) ? 0xFF3A2AFF : 0xE8E8E8FF);
    }
    p.band(cu, cv, R * 0.86f, R * 0.90f, 30.f * kDeg, 45.f * kDeg, 0xFF3A2AFF);
    p.band(cu, cv, R * 0.86f, R * 0.90f, -45.f * kDeg, -30.f * kDeg, 0xFF3A2AFF);
    const float d = known ? clampf(degrees, -45.f, 45.f) : 0.f;
    p.line(cu - R * 0.85f, cv + R * 0.36f, cu + R * 0.85f, cv + R * 0.36f, R * 0.02f, 0xFFFFFF30);
    silhouette(p, cu, cv + R * 0.12f, R * (side ? 0.55f : 0.50f), d, side, 0xE8E8E8FF, 0x3A3D42FF);
    const float a = (side ? -d : d) * kDeg;
    needle(p, cu, cv, a, R * 0.88f, R * 0.06f, 0, accent, N_ARROW, false);
}
void drawOffroad(const Readout& r, const Pen& p) {
    const float w = 0.44f, h = 0.20f;
    struct Look { uint32_t top, bottom, frame; };
    static const Look looks[4] = {{0x5E623CFF, 0x3A3D24FF, 0xD2B48CFF}, {0x5E623CFF, 0x3A3D24FF, 0xD2B48CFF},
                                  {0x9AA0A8FF, 0x5E636BFF, 0xFFD21AFF}, {0x6C7178FF, 0x3A3E44FF, 0xFF7A1AFF}};
    const Look& L = looks[r.era < 0 || r.era > 3 ? 3 : r.era];
    const uint32_t accent = accentOr(r, L.frame);
    p.rrect(0.005f, 0.007f, w, h, 0.014f, 0x00000080);
    p.grad(0, 0, w, h, L.top, L.bottom, false, 0.014f);
    for (int i = 0; i < 14; ++i) p.rect(0, 0.008f + i * 0.0135f, w, 0.0006f, 0xFFFFFF0C);  // brushing
    p.outline(0, 0, w, h, 0.014f, 0.0045f, accent);
    bolt(p, 0.014f, 0.014f, 0.006f);
    bolt(p, w - 0.014f, 0.014f, 0.006f);
    bolt(p, 0.014f, h - 0.014f, 0.006f);
    bolt(p, w - 0.014f, h - 0.014f, 0.006f);
    // the speedometer
    const float cu = 0.108f, cv = 0.100f, R = 0.078f;
    dialBody(p, cu, cv, R, 0x2A2D33FF, 0x111214FF, 0x0C0D0FFF);
    GaugeStyle g = classicStyle(0xF2F2F2FF, 0xF2F2F2FF, accent, 0x1E2024FF, 0xE0302AFF, accent, F_COND);
    speedGauge(p, cu, cv, R, r, g);
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv + R * 0.52f, R * 0.20f, 0xF2F2F2FF, 1, F_COND);
    if (r.hasRpm) {
        Str gr;
        gearStr(gr, r);
        p.textMid(gr.c(), cu, cv - R * 0.40f, R * 0.18f, accent, 1, F_COND);
    }
    // pitch and roll
    const float iR = 0.048f, iv = 0.086f;
    inclinometer(p, 0.240f, iv, iR, r.pitch, true, r.hasTilt, accent);
    inclinometer(p, 0.356f, iv, iR, r.roll, false, r.hasTilt, accent);
    Str pt, rl;
    pt.add("PITCH ");
    rl.add("ROLL ");
    if (r.hasTilt) deg(pt.num(iround(fabsf_(r.pitch)))), deg(rl.num(iround(fabsf_(r.roll))));
    else pt.add("-"), rl.add("-");
    p.textMidS(pt.c(), 0.240f, 0.150f, 0.012f, 0xF2F2F2FF, 1, F_COND);
    p.textMidS(rl.c(), 0.356f, 0.150f, 0.012f, 0xF2F2F2FF, 1, F_COND);
    // height and heading
    p.rrect(0.192f, 0.165f, 0.212f, 0.022f, 0.004f, 0x0C0D0FE0);
    Str al;
    al.add("ALT ");
    altStr(al, r);
    p.textMid(al.c(), 0.200f, 0.176f, 0.012f, 0xF2F2F2FF, 0, F_COND);
    Str hd;
    headingStr(hd, r.heading);
    p.textMid(hd.c(), 0.396f, 0.176f, 0.012f, accent, 2, F_COND);
    engineLamp(p, r, cu, cv + R * 0.78f, 0.010f);
    nameTag(p, r, 0.006f, -0.014f, 0.018f, 0xF2F2F2FF, 0, F_COND);
}

// ---- Lowrider: a chain ring round a candy-paint face, gold needle and numbers, a hop meter -----------------------
void ovalLink(const Pen& p, float u, float v, float tu, float tv, float a, float b, float t, uint32_t c) {
    float q[2 * 34];
    int n = 0;
    for (int i = 0; i <= 16; ++i) {  // outside, then back round the inside: the hole stays empty
        const float th = kTwoPi * i / 16;
        const float x = a * cosf_(th), y = b * sinf_(th);
        q[2 * n] = u + x * tu - y * tv, q[2 * n + 1] = v + x * tv + y * tu, ++n;
    }
    for (int i = 16; i >= 0; --i) {
        const float th = kTwoPi * i / 16;
        const float x = (a - t) * cosf_(th), y = (b - t) * sinf_(th);
        q[2 * n] = u + x * tu - y * tv, q[2 * n + 1] = v + x * tv + y * tu, ++n;
    }
    p.poly(q, n, c);
}
void drawLowrider(const Readout& r, const Pen& p) {
    const float cu = 0.13f, cv = 0.13f, R = 0.100f;
    struct Candy { uint32_t dark, light; };
    static const Candy candy[4] = {{0x7A0A18FF, 0xFF4A64FF}, {0x3C0A5AFF, 0xC060FFFF}, {0x0A4A2AFF, 0x40E08AFF},
                                   {0x082A5AFF, 0x30B8FFFF}};
    const Candy& C = candy[r.era < 0 || r.era > 3 ? 3 : r.era];
    const uint32_t gold = 0xE8C25AFF, chromeD = 0x5C6168FF, chromeL = 0xF6F8FAFF;
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.24f, 0x00000080);
    // the chain
    p.ring(cu, cv, R * 1.02f, R * 1.08f, 0x2A2C30FF);
    const int links = 18;
    for (int i = 0; i < links * 2; ++i) {
        const float a = kTwoPi * i / (links * 2);
        const float u = Pen::pu(cu, R * 1.13f, a), v = Pen::pv(cv, R * 1.13f, a);
        const float tu = cosf_(a), tv = sinf_(a);
        const float light = 0.5f + 0.5f * cosf_(a + 0.75f);
        const uint32_t metal = mix(chromeD, chromeL, light);
        if (i % 2 == 0) {
            ovalLink(p, u + 0.001f, v + 0.0015f, tu, tv, R * 0.125f, R * 0.072f, R * 0.032f, 0x00000060);
            ovalLink(p, u, v, tu, tv, R * 0.125f, R * 0.072f, R * 0.032f, metal);
        } else {
            p.line(u - tu * R * 0.10f, v - tv * R * 0.10f, u + tu * R * 0.10f, v + tv * R * 0.10f, R * 0.040f, darken(metal, 0.2f));
            p.line(u - tu * R * 0.08f, v - tv * R * 0.08f, u + tu * R * 0.08f, v + tv * R * 0.08f, R * 0.014f, lighten(metal, 0.4f));
        }
    }
    metalRing(p, cu, cv, R * 0.96f, R * 1.02f, chromeD, chromeL);
    // candy paint, deepest at the edge, and its metal flake
    for (int k = 0; k < 6; ++k) p.disc(cu, cv, R * (0.96f - k * 0.13f), mix(C.dark, C.light, k / 5.f));
    for (int i = 0; i < 40; ++i) {
        const float a = rnd(i, 1, 7) * kTwoPi, d = sqrtf_(rnd(i, 2, 7)) * R * 0.90f;
        p.rect(Pen::pu(cu, d, a), Pen::pv(cv, d, a), R * 0.012f, R * 0.012f, alpha(0xFFFFFF00, 0x30 + (hash3(i, 3, 7) & 0x30)));
    }
    // the scale in gold
    GaugeStyle g = {-130.f * kDeg, 130.f * kDeg, 0, 0, gold, alpha(gold, 0xA0), gold, gold, 0, 0, gold, F_SERIF_BOLD,
                    N_SWORD, 0.70f, 0.13f, 0.93f, 0.80f, 0.86f, 0.030f, 0.012f, 0.90f, 0.08f, 0.22f, 0.f};
    const float st = niceStep(r.dialMax, 8);
    gauge(p, cu, cv, R, r.spdG, niceTop(r.dialMax, st), st, 1.f, 2, -1.f, nullptr, g);
    // the hop meter: how fast it's going up or down
    const float hop = clampf(r.climb / (r.climbMax * 0.3f), -1.f, 1.f);
    p.band(cu, cv, R * 0.34f, R * 0.38f, -50.f * kDeg, 50.f * kDeg, 0x00000050);
    if (hop > 0.02f) p.band(cu, cv, R * 0.34f, R * 0.38f, 0, 50.f * kDeg * hop, gold);
    else if (hop < -0.02f) p.band(cu, cv, R * 0.34f, R * 0.38f, 50.f * kDeg * hop, 0, gold);
    p.textMid("HOP", cu, cv - R * 0.24f, R * 0.08f, gold, 1, F_SERIF_BOLD);
    metalRing(p, cu, cv, 0, R * 0.12f, chromeD, chromeL, 16);
    // the speed in a small gold-framed window, the gear letter at the side
    Str sp;
    speedStr(sp, r);
    const float wv = cv + R * 0.40f, wm = wv + 0.011f;
    p.rrect(cu - 0.036f, wv, 0.072f, 0.022f, 0.004f, 0x0A0A0AE0);
    p.outline(cu - 0.036f, wv, 0.072f, 0.022f, 0.004f, 0.0012f, gold);
    p.textMid(sp.c(), cu + 0.007f, wm, 0.016f, 0xFFFFFFFF, 1, F_SEMI);
    p.textMid(r.unit, cu, cv + R * 0.73f, R * 0.09f, gold, 1, F_SERIF_BOLD);
    // the gear letter at the window's left end, behind a gold divider
    const char* gl = !r.hasRpm ? (r.kmh < 0.5f ? "P" : "D") : r.gear < 0 ? "R" : r.gear == 0 ? "N" : "D";
    p.rect(cu - 0.019f, wv + 0.004f, 0.0012f, 0.014f, alpha(gold, 0xA0));
    p.textMid(gl, cu - 0.027f, wm, 0.014f, gold, 1, F_SERIF_BOLD);
    glare(p, cu, cv, R * 0.96f, 0xFFFFFF1A);
    engineLamp(p, r, cu + R * 0.46f, cv + R * 0.06f, 0.009f);
    nameTag(p, r, cu, -0.010f, 0.018f, gold, 1, F_SERIF_BOLD);
}
