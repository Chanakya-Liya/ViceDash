// Speedometer: big and working vehicles: van, bus, semi truck, industrial, police, ambulance and fire, military.
// Part of speedometer.cpp.

// ---- Shared: a rev counter for big diesels (in hundreds when the top is low), a mechanical counter -------------
float bigTach(const Pen& p, float cu, float cv, float R, const Readout& r, const GaugeStyle& g) {
    const float top = r.rpmMax / 100.f;
    if (top > 50.f) return tachGauge(p, cu, cv, R, r, g, "x1000 RPM");
    return gauge(p, cu, cv, R, r.rpmG / 100.f, niceTop(top, 5.f), 5.f, 1.f, 5, r.redline / 100.f, "x100 RPM", g);
}
// DIGITS wheels of a counter in a dark window at (u, v), W wide and H tall; the last wheel white (tenths).
void counter(const Pen& p, const char* digits, float u, float v, float w, float h, int font, uint32_t ink = 0xEDEDEDFF,
             uint32_t last = 0xEDEDEDFF) {
    int n = 0;
    while (digits[n]) ++n;
    p.rect(u, v, w, h, 0x0A0A0AFF);
    for (int i = 0; i < n; ++i) {
        const char c[2] = {digits[i], 0};
        const float x = u + w * (i + 0.5f) / n, cw = w / n;
        if (i == n - 1) p.rect(x - cw * 0.45f, v + h * 0.06f, cw * 0.9f, h * 0.88f, last);
        p.grad(x - cw * 0.45f, v, cw * 0.9f, h * 0.30f, 0x00000060, 0x00000000);
        p.textMid(c, x, v + h * 0.5f, h * 0.72f, i == n - 1 ? 0x0A0A0AFF : ink, 1, font);
    }
}

// ---- Van: a half-round speedometer over a strip; beige 70s plastic, grey 90s with a green LCD, black now ------
void drawVan(const Readout& r, const Pen& p) {
    const float w = 0.30f, h = 0.18f, cu = w * 0.5f, cv = 0.124f, R = 0.100f;
    struct Look { uint32_t house0, house1, face, ink, needle, lcd0, lcd1, lcdInk; int font, kind; };
    static const Look looks[3] = {
        {0xDDD0B5FF, 0xB3A383FF, 0x15130FFF, 0xF2EBDDFF, 0xFF7A1AFF, 0, 0, 0, F_COND, N_TAPER},
        {0x9EA2A8FF, 0x6C7076FF, 0xECEDEEFF, 0x15171BFF, 0xD81E1EFF, 0xA9D39AFF, 0x86B576FF, 0x152410FF, F_SEMI, N_SWORD},
        {0x26282DFF, 0x101113FF, 0x0B0C0EFF, 0xF2F4F7FF, 0xFF3A2AFF, 0x0F1D2BFF, 0x08111AFF, 0xBFE4FFFF, F_UI, N_SWORD}};
    const int era = r.era <= RETRO ? 0 : r.era == Y2K ? 1 : 2;
    const Look& L = looks[era];
    p.rrect(0.004f, 0.006f, w, h, 0.022f, 0x00000080);
    p.grad(0, 0, w, h, L.house0, L.house1, false, 0.022f);
    p.grad(0, 0, w, 0.014f, 0xFFFFFF30, 0xFFFFFF00, false, 0.022f);
    // the dial: a half-round face sunk in the housing
    const uint32_t rim = darken(L.house1, 0.55f);
    p.band(cu, cv, R, R * 1.07f, -kHalfPi, kHalfPi, rim);
    p.band(cu, cv, 0.f, R, -kHalfPi, kHalfPi, L.face);
    p.rect(cu - R * 1.07f, cv - 0.0005f, R * 2.14f, 0.005f, rim);
    GaugeStyle g = {-90.f * kDeg, 90.f * kDeg, 0, 0, L.ink, L.ink, L.ink, L.needle, 0x1A1A1AFF, 0, L.ink, L.font,
                    L.kind, 0.70f, 0.15f, 0.95f, 0.82f, 0.89f, 0.025f, 0.012f, 0.90f, 0.06f, 0.10f, 0.08f};
    speedGauge(p, cu, cv, R, r, g, 6, 2, true, "");
    p.textMid(r.UNIT, cu, cv - R * 0.36f, R * 0.11f, alpha(L.ink, 0xC0), 1, L.font);
    // the strip under the hub
    if (era == 0) {
        Str od;
        od.num((long long)(r.trip * 10.f) % 100000, 5, '0');
        counter(p, od.c(), cu - 0.036f, cv + 0.016f, 0.072f, 0.020f, F_SEMI);
        const uint32_t cols[4] = {0xFF3A2AFF, 0x2BE36AFF, 0x3D7BFFFF, 0xFFB000FF};
        const bool hurt = r.hasHealth && r.health < 400.f;
        const bool on[4] = {hurt && r.health < 100.f, false, false, hurt};
        for (int i = 0; i < 4; ++i)
            lamp(p, i < 2 ? cu - 0.068f + i * 0.016f : cu + 0.052f + (i - 2) * 0.016f, cv + 0.026f, 0.005f, cols[i], on[i]);
    } else {
        const float su = cu - 0.090f, sv = cv + 0.014f, sw = 0.180f, sh = 0.030f;
        lcdPanel(p, su, sv, sw, sh, 0.006f, L.lcd0, L.lcd1);
        prndRow(p, r, su + 0.030f, sv + sh * 0.5f, 0.012f, L.lcdInk, alpha(L.lcdInk, 0x48), F_SEMI);
        Str trip, ck;
        tripStr(trip, r);
        clockStr(ck, r);
        p.textMid(trip.c(), su + 0.100f, sv + sh * 0.5f, 0.0105f, L.lcdInk, 1, F_SEMI);
        p.textMid(ck.c(), su + sw - 0.008f, sv + sh * 0.5f, 0.0115f, L.lcdInk, 2, F_SEMI);
    }
    engineLamp(p, r, cu, cv - R * 0.18f, 0.009f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Bus: the route sign in amber dots, the speed the same, a tachograph bar with its limits, a STOP lamp -------
void drawBus(const Readout& r, const Pen& p) {
    const float w = 0.40f, h = 0.15f;
    const uint32_t amber = accentOr(r, 0xFFB020FF), text = 0xD8DCE2FF, dim = 0x7C8490FF;
    p.rrect(0.004f, 0.006f, w, h, 0.012f, 0x00000080);
    p.grad(0, 0, w, h, 0x2C2E33FF, 0x111214FF, false, 0.012f);
    p.outline(0, 0, w, h, 0.012f, 0.0016f, 0x5A5E66FF);
    // the destination sign: the bus's name in capitals
    const float su = 0.012f, sv = 0.010f, sw = w - 0.024f, sh = 0.044f;
    p.rrect(su, sv, sw, sh, 0.005f, 0x070707FF);
    char sign[40];
    const char* src = g_showName && r.info->name[0] ? r.info->name : "IN SERVICE";
    int n = 0;
    for (; src[n] && n < 39; ++n) sign[n] = src[n] >= 'a' && src[n] <= 'z' ? char(src[n] - 32) : src[n];
    sign[n] = 0;
    const float pitch = minf(0.0042f, sw * 0.94f / maxf(1.f, float(n * 6 - 1)));
    p.clip(su, sv, sw, sh);
    dotText(p, sign, su + sw * 0.5f, sv + (sh - 7.f * pitch) * 0.5f, pitch, amber, 1, true);
    p.unclip();
    // the speed in the same dots
    Str sp;
    speedStr(sp, r);
    p.rrect(su, 0.062f, 0.136f, 0.076f, 0.005f, 0x070707FF);
    dotText(p, sp.c(), su + 0.104f, 0.077f, 0.0056f, amber, 2, true);
    p.textMid(r.unit, su + 0.108f, 0.110f, 0.0095f, alpha(amber, 0xC0), 0, F_SEMI);
    // the tachograph: speed against the town and road limits
    const float tu = 0.164f, tw = 0.138f, tv = 0.080f, th = 0.014f;
    const float lims[2] = {r.imperial ? 30.f : 50.f, r.imperial ? 50.f : 80.f};
    const float top = maxf(r.dialMax, lims[1] * 1.25f);
    p.textMid("TACHO", tu, 0.069f, 0.0085f, dim, 0, F_SEMI);
    p.rrect(tu, tv, tw, th, 0.003f, 0x0A0A0BFF);
    const uint32_t fill = r.spd >= lims[1] ? 0xFF3A2AFF : r.spd >= lims[0] ? 0xFFB020FF : 0x3CD26AFF;
    const float f = sat(r.spdG / top);
    if (f > 0.01f) p.rrect(tu, tv, tw * f, th, 0.003f, fill);
    for (int i = 0; i < 2; ++i) {
        const float x = tu + tw * lims[i] / top;
        p.rect(x - 0.0006f, tv - 0.003f, 0.0012f, th + 0.006f, i ? 0xFF6A5AFF : 0xFFD070FF);
        p.textMid(Str().num(iround(lims[i])).c(), x, tv + th + 0.009f, 0.0085f, dim, 1, F_SEMI);
    }
    // revs, gear and trip under it
    Str rv, gr, trip;
    if (r.hasRpm) rpmStr(rv.add("RPM "), r);
    gr.add("GEAR ");
    gearStr(gr, r);
    tripStr(trip, r);
    p.textMid(rv.c(), tu, 0.128f, 0.0095f, text, 0, F_SEMI);
    p.textMid(gr.c(), tu + tw * 0.62f, 0.128f, 0.0095f, text, 1, F_SEMI);
    p.textMid(trip.c(), tu + tw, 0.128f, 0.0095f, dim, 2, F_SEMI);
    // a STOP lamp while it's standing, and the clock in dots
    const bool stop = r.kmh < 3.f;
    if (stop) p.rrect(0.312f, 0.063f, 0.078f, 0.032f, 0.008f, 0xFF2A1A40);
    p.rrect(0.315f, 0.066f, 0.072f, 0.026f, 0.005f, stop ? 0xE0201AFF : 0x3A0E0CFF);
    p.textMid("STOP", 0.351f, 0.079f, 0.014f, stop ? 0xFFFFFFFF : 0x7A3A36FF, 1, F_COND);
    Str ck;
    clockStr(ck, r);
    dotText(p, ck.c(), 0.351f, 0.104f, 0.0025f, amber, 1, true);
    engineLamp(p, r, 0.351f, 0.135f, 0.009f);
}

// ---- Semi truck: a long panel (walnut in the 80s): rev counter, speedometer, a compass, clock and engine gauge ----
void drawSemi(const Readout& r, const Pen& p) {
    const float w = 0.46f, h = 0.20f;
    const int era = r.era <= RETRO ? 0 : r.era == Y2K ? 1 : 2;
    struct Look { uint32_t face, edge, ink, needle, panel0, panel1; int font, kind; };
    static const Look looks[3] = {
        {0xF3F0E8FF, 0xD8D2C4FF, 0x15130FFF, 0xD8261EFF, 0x5A3418FF, 0x3A2010FF, F_COND, N_TAPER},  // 80s: walnut
        {0x0D0D0EFF, 0x1B1C1EFF, 0xF2F2F2FF, 0xFF8A1AFF, 0x62666DFF, 0x3A3D42FF, F_SEMI, N_SWORD},  // 90s: grey
        {0x0B0C0EFF, 0x18191CFF, 0xF4F6F8FF, 0xFF2E22FF, 0x202226FF, 0x0C0D0FFF, F_UI, N_SWORD}};    // now: black
    const Look& L = looks[era];
    p.rrect(0.005f, 0.007f, w, h, 0.012f, 0x00000080);
    const int wood = era == 0 ? texture(T_WALNUT) : -1;
    if (wood >= 0) {
        p.clip(0, 0, w, h);
        p.image(wood, 0, 0, w, h);
        p.unclip();
        p.grad(0, h * 0.45f, w, h * 0.55f, 0x00000000, 0x00000068);
    } else {
        p.grad(0, 0, w, h, L.panel0, L.panel1, false, 0.012f);
    }
    p.grad(0, 0, w, 0.006f, 0xF4F6F8FF, 0x7A7F86FF);
    p.grad(0, h - 0.006f, w, 0.006f, 0xC9CDD3FF, 0x5A5F66FF);
    if (era == 1)
        for (int i = 0; i < 4; ++i) screw(p, i % 2 ? w - 0.012f : 0.012f, i < 2 ? 0.016f : h - 0.016f, 0.0045f);
    GaugeStyle g = classicStyle(L.ink, L.ink, L.needle, 0x1A1A1AFF, 0xC8261EFF, L.ink, L.font, L.kind);
    g.face = L.face, g.faceEdge = L.edge;
    const float R = 0.078f, cv = 0.100f, cuT = 0.104f, cuS = 0.356f, cu = w * 0.5f;
    for (int k = 0; k < 2; ++k) {
        const float c = k ? cuS : cuT;
        p.disc(c + 0.003f, cv + 0.005f, R * 1.13f, 0x00000080);
        metalRing(p, c, cv, R * 0.98f, R * 1.11f, 0x5C6168FF, 0xF6F8FAFF);
    }
    // rev counter, the gear in a window under the hub
    if (r.hasRpm) {
        bigTach(p, cuT, cv, R, r, g);
        Str gr;
        gearStr(gr, r);
        p.rrect(cuT - 0.012f, cv + R * 0.52f, 0.024f, 0.018f, 0.002f, 0x0A0A0AFF);
        p.textMid(gr.c(), cuT, cv + R * 0.52f + 0.009f, 0.013f, 0xF2F2F2FF, 1, F_SEMI);
    } else {
        p.disc(cuT, cv, R, L.face);
        clockDial(p, cuT, cv, R, r, L.ink, L.ink, L.needle, L.font);
    }
    glare(p, cuT, cv, R);
    // speedometer with its mileage counter
    const float st = niceStep(r.dialMax, 8);
    gauge(p, cuS, cv, R, r.spdG, niceTop(r.dialMax, st), st, 1.f, 2, -1.f, nullptr, g, false);
    p.textMid(r.UNIT, cuS, cv - R * 0.32f, R * 0.11f, L.ink, 1, L.font);
    Str od;
    od.num((long long)(r.trip * 10.f) % 100000, 5, '0');
    counter(p, od.c(), cuS - 0.022f, cv + R * 0.26f, 0.044f, 0.013f, F_SEMI);
    const float a = -135.f * kDeg + 270.f * kDeg * clampf(r.spdG / niceTop(r.dialMax, st), 0.f, 1.03f);
    needle(p, cuS, cv, a, R * 0.88f, R * 0.10f, R * 0.20f, L.needle, L.kind);
    p.disc(cuS, cv, R * 0.09f, 0x1A1A1AFF, 20);
    glare(p, cuS, cv, R);
    // the middle: a strip compass, a clock, the engine's health
    p.rrect(cu - 0.034f, 0.024f, 0.068f, 0.026f, 0.006f, 0x0A0A0AFF);
    headingTape(p, cu - 0.032f, 0.026f, 0.064f, 0.022f, r.heading, 0.032f / 35.f, 0xE8E8E8FF, 0xF2F2F2FF, F_SEMI);
    p.rect(cu - 0.0007f, 0.022f, 0.0014f, 0.030f, 0xFF3A2AFF);
    const float cR = 0.028f, ccv = 0.092f;
    p.disc(cu + 0.002f, ccv + 0.003f, cR * 1.14f, 0x00000080);
    metalRing(p, cu, ccv, cR * 0.96f, cR * 1.12f, 0x5C6168FF, 0xF6F8FAFF, 20);
    p.disc(cu, ccv, cR, L.face);
    clockDial(p, cu, ccv, cR, r, L.ink, L.ink, L.ink, L.font, false);
    glare(p, cu, ccv, cR);
    if (r.hasHealth) {
        const float f = sat(r.health / 1000.f);
        p.textMid("ENGINE", cu, 0.138f, 0.0085f, era == 0 ? 0xF0E2C0FF : 0xC8CCD4FF, 1, F_SEMI);
        p.rrect(cu - 0.030f, 0.146f, 0.060f, 0.008f, 0.002f, 0x0A0A0AFF);
        p.rrect(cu - 0.030f, 0.146f, 0.060f * f, 0.008f, 0.002f, f > 0.4f ? 0x3CD26AFF : f > 0.1f ? 0xFFB020FF : 0xFF3A2AFF);
    }
    nameTag(p, r, 0.006f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Industrial: a painted steel housing with a hazard strip, a 0-80 speedometer, rev bar, hour meter, F N R ----
void drawIndustrial(const Readout& r, const Pen& p) {
    const float w = 0.32f, h = 0.19f;
    const bool farm = r.era != MODERN;  // the older machines here are farm tractors: green paint
    const uint32_t paint = accentOr(r, farm ? 0x3E8A2EFF : 0xF2B705FF), label = 0xB8BCC4FF;
    p.rrect(0.005f, 0.007f, w, h, 0.016f, 0x00000080);
    p.grad(0, 0, w, h, lighten(paint, 0.10f), darken(paint, 0.22f), false, 0.016f);
    p.rrect(0.010f, 0.008f, w - 0.020f, 0.016f, 0.003f, 0x111111FF);
    stripes(p, 0.012f, 0.010f, w - 0.024f, 0.012f, 0x151515FF, farm ? 0xF2C200FF : 0xF2B705FF, 0.008f);
    p.rrect(0.010f, 0.030f, w - 0.020f, h - 0.040f, 0.010f, 0x16171AFF);
    for (int i = 0; i < 4; ++i) bolt(p, i % 2 ? w - 0.020f : 0.020f, i < 2 ? 0.040f : h - 0.020f, 0.0045f);
    // the speedometer
    const float cu = 0.082f, cv = 0.106f, R = 0.054f;
    p.disc(cu, cv, R * 1.12f, 0x0A0A0AFF);
    metalRing(p, cu, cv, R * 0.98f, R * 1.08f, 0x3A3D42FF, 0xC9CED5FF, 20);
    GaugeStyle g = classicStyle(0xF2F2F2FF, 0xF2F2F2FF, 0xFF8A1AFF, 0x202020FF, 0xE0302AFF, 0xC8CCD4FF, F_COND, N_TAPER);
    g.face = 0x0E0E0FFF, g.numSize = 0.18f;
    speedGauge(p, cu, cv, R, r, g, 8, 2, true, r.UNIT);
    glare(p, cu, cv, R);
    // revs as an amber bar
    const float ru = 0.152f, rw = 0.136f;
    p.textMid("RPM", ru, 0.045f, 0.0085f, label, 0, F_SEMI);
    Str rv;
    if (r.hasRpm) rpmStr(rv, r);
    else rv.add("-");
    p.textMid(rv.c(), ru + rw, 0.045f, 0.0105f, 0xFFB020FF, 2, F_SEMI);
    Zones z = {redFrac(r) * 0.9f, redFrac(r), 0xFFB020FF, 0xFFB020FF, 0xFF3A2AFF, 0xFFB02018, 0xFF3A2A28};
    segBar(p, ru, 0.054f, rw, 0.016f, 20, rpmFrac(r), z, 0.25f);
    // the hour meter: hours in the seat, to a tenth
    p.textMid("HOURS", ru, 0.087f, 0.0085f, label, 0, F_SEMI);
    Str hrs;
    hrs.num((long long)(r.inside / 360.f) % 1000000, 6, '0');
    counter(p, hrs.c(), ru, 0.094f, 0.078f, 0.020f, F_SEMI, 0xEDEDEDFF, 0xE8D8A0FF);
    // forward, neutral, reverse
    const int dir = !r.hasRpm ? (r.kmh > 0.5f ? 1 : 0) : r.gear < 0 ? -1 : r.gear == 0 ? 0 : 1;
    const char* const L[3] = {"F", "N", "R"};
    const uint32_t cols[3] = {0x2BE36AFF, 0xFFB020FF, 0xFF3A2AFF};
    for (int i = 0; i < 3; ++i) {
        const bool on = (i == 0 && dir > 0) || (i == 1 && dir == 0) || (i == 2 && dir < 0);
        const float x = ru + 0.084f + i * 0.018f;
        if (on) p.rrect(x - 0.002f, 0.092f, 0.020f, 0.024f, 0.004f, alpha(cols[i], 0x40));
        p.rrect(x, 0.094f, 0.016f, 0.020f, 0.003f, on ? cols[i] : 0x2A2C30FF);
        p.textMid(L[i], x + 0.008f, 0.104f, 0.012f, on ? 0x111111FF : 0x5A5E66FF, 1, F_SEMI);
    }
    // the clock and which way it faces
    Str ck, hd;
    clockStr(ck, r);
    headingStr(hd, r.heading);
    p.textMid(hd.c(), ru, 0.140f, 0.0105f, label, 0, F_SEMI);
    p.textMid(ck.c(), ru + rw, 0.140f, 0.0125f, 0xF2F2F2FF, 2, F_SEMI);
    engineLamp(p, r, cu, 0.164f, 0.009f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Police: a navy console under a flashing light bar: a certified speedometer and a traffic radar ------------
void drawPolice(const Readout& r, const Pen& p) {
    const float w = 0.42f, h = 0.19f, top = 0.018f;
    // the light bar: red on the left, blue on the right, flashing in turn
    const float ph = phase(r, 0.9f);
    const bool leftOn = ph < 0.10f || (ph > 0.18f && ph < 0.28f);
    const bool rightOn = (ph > 0.50f && ph < 0.60f) || (ph > 0.68f && ph < 0.78f);
    const float bu = 0.070f, bw = w - 0.140f;
    p.rrect(bu - 0.004f + 0.003f, 0.004f, bw + 0.008f, top, 0.008f, 0x00000080);
    p.rrect(bu - 0.004f, 0, bw + 0.008f, top, 0.008f, 0x1A1C22FF);
    for (int i = 0; i < 8; ++i) {
        const bool left = i < 4, on = left ? leftOn : rightOn;
        const uint32_t c = left ? 0xFF2A2AFF : 0x2A6BFFFF;
        const float x = bu + bw * i / 8.f + 0.002f, sw = bw / 8.f - 0.004f;
        if (on) p.rrect(x - 0.004f, -0.003f, sw + 0.008f, top + 0.006f, 0.008f, alpha(c, 0x45));
        p.rrect(x, 0.003f, sw, top - 0.006f, 0.004f, on ? c : mix(c, 0x101010FF, 0.72f));
        if (on) p.rrect(x + sw * 0.15f, 0.005f, sw * 0.7f, 0.003f, 0.0015f, 0xFFFFFFA0);
    }
    // the console
    p.rrect(0.004f, top + 0.006f, w, h - top, 0.014f, 0x00000080);
    p.grad(0, top, w, h - top, 0x17284DFF, 0x0A1430FF, false, 0.014f);
    p.outline(0, top, w, h - top, 0.014f, 0.0015f, 0x3A5590FF);
    // a certified speedometer: white face, black figures, fine marks, a red needle
    const float cu = 0.090f, cv = 0.106f, R = 0.070f;
    p.disc(cu + 0.003f, cv + 0.005f, R * 1.12f, 0x00000080);
    metalRing(p, cu, cv, R * 0.98f, R * 1.10f, 0x3A3D42FF, 0xDDE1E6FF);
    GaugeStyle g = classicStyle(0x111111FF, 0x111111FF, 0xE0201AFF, 0x111111FF, 0xE0201AFF, 0x333333FF, F_SEMI, N_SWORD);
    g.face = 0xF8F8F6FF, g.faceEdge = 0xDDDFE2FF, g.numSize = 0.15f, g.minorIn = 0.88f;
    speedGauge(p, cu, cv, R, r, g, 7, 4, true, r.UNIT);
    p.textMid("CERTIFIED", cu, cv - R * 0.34f, R * 0.10f, 0x555A62FF, 1, F_SEMI);
    glare(p, cu, cv, R);
    // the radar: the patrol car's own speed, the fastest so far, a sweeping scope
    const float ru = 0.180f, rv = 0.036f, rw = 0.228f, rh = 0.098f;
    p.rrect(ru, rv, rw, rh, 0.008f, 0x0B0C0EFF);
    p.outline(ru, rv, rw, rh, 0.008f, 0.0015f, 0x4A4F58FF);
    p.textMid("TRAFFIC RADAR", ru + 0.008f, rv + 0.010f, 0.0085f, 0x8A919CFF, 0, F_SEMI);
    const uint32_t red = 0xFF2A1AFF, ghost = 0xFF2A1A14;
    Str sp, best;
    speedStr(sp, r);
    best.num(iround(r.peak));
    p.rrect(ru + 0.008f, rv + 0.020f, 0.092f, 0.048f, 0.004f, 0x1A0605FF);
    sevenSeg(p, sp.c(), ru + 0.095f, rv + 0.027f, 0.034f, red, ghost, 2);
    p.textMid("PATROL", ru + 0.054f, rv + 0.080f, 0.0085f, 0xC8CCD4FF, 1, F_SEMI);
    p.rrect(ru + 0.108f, rv + 0.028f, 0.060f, 0.034f, 0.004f, 0x1A0605FF);
    sevenSeg(p, best.c(), ru + 0.164f, rv + 0.034f, 0.022f, 0xFFB020FF, 0xFFB02014, 2);
    p.textMid("FAST", ru + 0.138f, rv + 0.080f, 0.0085f, 0xC8CCD4FF, 1, F_SEMI);
    const float scu = ru + 0.198f, scv = rv + 0.052f, sR = 0.023f;
    p.disc(scu, scv, sR, 0x03170CFF);
    p.ring(scu, scv, sR * 0.48f, sR * 0.52f, 0x2BE36A40);
    p.ring(scu, scv, sR * 0.94f, sR, 0x2BE36A80);
    const float sweep = phase(r, 2.2f) * kTwoPi;
    p.band(scu, scv, 0, sR * 0.94f, sweep - 0.9f, sweep, 0x2BE36A28);
    p.radial(scu, scv, 0, sR * 0.94f, sweep, 0.0012f, 0x7CFFA8FF);
    const float na = -r.heading * kDeg;
    p.textMid("N", Pen::pu(scu, sR * 0.72f, na), Pen::pv(scv, sR * 0.72f, na), 0.0075f, 0x7CFFA8FF, 1, F_SEMI);
    // under it: revs, gear, the clock
    Zones z = {redFrac(r) * 0.9f, redFrac(r), 0x3D8BFFFF, 0x3D8BFFFF, 0xFF3A2AFF, 0xFFFFFF14, 0xFF3A2A30};
    segBar(p, ru, 0.150f, 0.120f, 0.010f, 24, revOrSpeed(r), z, 0.3f);
    p.textMid(r.hasRpm ? "RPM" : r.UNIT, ru, 0.168f, 0.0080f, 0x8A9CC4FF, 0, F_SEMI);
    Str gr, ck;
    gearStr(gr, r);
    clockStr(ck, r);
    p.textMid(gr.c(), ru + 0.142f, 0.157f, 0.022f, 0xFFFFFFFF, 1, F_SEMI);
    p.textMid(ck.c(), ru + rw, 0.157f, 0.013f, 0xD8DCE6FF, 2, F_SEMI);
    engineLamp(p, r, cu, 0.180f, 0.008f);
    nameTag(p, r, 0.006f, -0.010f, 0.016f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Ambulance and fire engine: white (or red) with chevrons, a beacon, the speed big, a response timer ---------
void drawRescue(const Readout& r, const Pen& p) {
    const float w = 0.36f, h = 0.18f;
    const bool fire = (r.accent & 0xFFFFFF00u) == 0xFFD20000u;  // fire engines carry yellow, ambulances white
    const uint32_t panel0 = fire ? 0xC8161EFF : 0xF6F7F9FF, panel1 = fire ? 0x8A0C12FF : 0xD9DEE5FF;
    const uint32_t ink = fire ? 0xFFFFFFFF : 0x14213DFF, dim = fire ? 0xFFD0D0FF : 0x5A6680FF;
    const uint32_t mark = fire ? 0xFFD200FF : 0x1F5FD6FF;
    p.rrect(0.005f, 0.007f, w, h, 0.016f, 0x00000080);
    p.grad(0, 0, w, h, panel0, panel1, false, 0.016f);
    p.outline(0, 0, w, h, 0.016f, 0.0016f, fire ? 0x5A0609FF : 0xA8B0BCFF);
    // chevrons along the foot
    stripes(p, 0.012f, h - 0.030f, w - 0.024f, 0.020f, fire ? 0x7A0A10FF : 0xFFFFFFFF, fire ? 0xFFD200FF : 0xE0201AFF, 0.010f);
    p.outline(0.012f, h - 0.030f, w - 0.024f, 0.020f, 0, 0.0012f, fire ? 0x5A0609FF : 0xC0C6CEFF);
    // a beacon on the top left: red, or red and blue in turn
    const float bcu = 0.036f, bcv = 0.040f, bR = 0.019f, k = pulse(r, 1.5f);
    const uint32_t bc = fire || blink(r, 1.5f) ? 0xFF2A1AFF : 0x2A6BFFFF;
    p.disc(bcu, bcv, bR * (1.5f + 0.6f * k), alpha(bc, uint32_t(0x28 + 0x40 * k)));
    p.disc(bcu, bcv, bR, mix(bc, 0xFFFFFFFF, 0.30f * k));
    p.band(bcu, bcv, bR * 0.55f, bR * 0.82f, -2.2f, -0.7f, 0xFFFFFF80);
    p.rrect(bcu - bR * 1.15f, bcv + bR * 0.75f, bR * 2.3f, bR * 0.55f, 0.002f, 0x2A2A2EFF);
    // the service's mark
    p.rrect(0.014f, 0.080f, 0.044f, 0.022f, 0.004f, mark);
    p.textMid(fire ? "FIRE" : "EMS", 0.036f, 0.091f, 0.013f, fire ? 0x7A0A10FF : 0xFFFFFFFF, 1, F_COND);
    // the speed, big
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), 0.152f, 0.066f, 0.064f, ink, 1, F_BLACK);
    p.textMid(r.UNIT, 0.152f, 0.104f, 0.012f, dim, 1, F_SEMI);
    Zones z = {redFrac(r) * 0.9f, redFrac(r), ink, ink, fire ? 0xFFD200FF : 0xE0201AFF, alpha(ink, 0x20), alpha(fire ? 0xFFD200FF : 0xE0201AFF, 0x40)};
    segBar(p, 0.070f, 0.120f, 0.164f, 0.010f, 24, revOrSpeed(r), z, 0.3f);
    // the right column: time since setting off, heading, gear, clock
    const float cu = 0.296f;
    p.textMid("RESPONSE", cu, 0.026f, 0.0085f, dim, 1, F_SEMI);
    p.rrect(cu - 0.050f, 0.034f, 0.100f, 0.034f, 0.005f, 0x0A0A0BFF);
    Str t;
    elapsedStr(t, r.inside);
    sevenSeg(p, t.c(), cu + 0.044f, 0.041f, 0.020f, fire ? 0xFFB020FF : 0xFF3A2AFF, fire ? 0xFFB02012 : 0xFF3A2A12, 2);
    Str hd, gr, ck;
    headingStr(hd, r.heading);
    gearStr(gr, r);
    clockStr(ck, r);
    const char* labels[3] = {"HDG", "GEAR", "TIME"};
    const char* values[3] = {hd.c(), gr.c(), ck.c()};
    for (int i = 0; i < 3; ++i) {
        const float v = 0.084f + i * 0.019f;
        p.textMid(labels[i], cu - 0.050f, v, 0.0085f, dim, 0, F_SEMI);
        p.textMid(values[i], cu + 0.050f, v, 0.012f, ink, 2, F_SEMI);
    }
    engineLamp(p, r, 0.036f, 0.118f, 0.009f);
    nameTag(p, r, 0.064f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Military: a night-vision screen: green (older: amber) lines on black, heading, a sight, grid reference --------
void drawMilitary(const Readout& r, const Pen& p) {
    const float w = 0.38f, h = 0.20f;
    const uint32_t ph = r.era == MODERN ? 0x5CFF8AFF : 0xFFB23CFF;
    const uint32_t ph2 = alpha(ph, 0x80), ph3 = alpha(ph, 0x1A);
    p.rrect(0.004f, 0.006f, w, h, 0.006f, 0x00000080);
    p.rrect(0, 0, w, h, 0.006f, 0x030604F2);
    for (float x = 0.019f; x < w; x += 0.038f) p.rect(x, 0.004f, 0.0008f, h - 0.008f, ph3);
    for (float y = 0.024f; y < h; y += 0.038f) p.rect(0.004f, y, w - 0.008f, 0.0008f, ph3);
    // corner brackets
    const float k = 0.016f, t = 0.0016f;
    p.rect(0.004f, 0.004f, k, t, ph2), p.rect(0.004f, 0.004f, t, k, ph2);
    p.rect(w - 0.004f - k, 0.004f, k, t, ph2), p.rect(w - 0.004f - t, 0.004f, t, k, ph2);
    p.rect(0.004f, h - 0.004f - t, k, t, ph2), p.rect(0.004f, h - 0.004f - k, t, k, ph2);
    p.rect(w - 0.004f - k, h - 0.004f - t, k, t, ph2), p.rect(w - 0.004f - t, h - 0.004f - k, t, k, ph2);
    // heading tape across the top, the bearing under its pointer
    const float cu = w * 0.5f;
    headingTape(p, cu - 0.110f, 0.010f, 0.220f, 0.026f, r.heading, 0.110f / 50.f, ph, ph, F_SEMI);
    p.tri(cu, 0.037f, cu - 0.004f, 0.043f, cu + 0.004f, 0.043f, ph);
    Str hd;
    hd.num(iround(r.heading) % 360, 3, '0');
    p.outline(cu - 0.017f, 0.045f, 0.034f, 0.016f, 0, 0.0012f, ph);
    p.textMid(hd.c(), cu, 0.053f, 0.011f, ph, 1, F_SEMI);
    // the sight: a ring, cross hairs, and a small horizon that tilts and dips with the vehicle
    const float cv = 0.118f, R = 0.040f;
    p.ring(cu, cv, R * 0.96f, R, ph2);
    const float gap = R * 0.30f;
    p.rect(cu - R * 1.25f, cv - 0.0006f, R * 1.25f - gap, 0.0012f, ph);
    p.rect(cu + gap, cv - 0.0006f, R * 1.25f - gap, 0.0012f, ph);
    p.rect(cu - 0.0006f, cv + gap, 0.0012f, R * 1.1f - gap, ph);
    p.disc(cu, cv, 0.0016f, ph, 8);
    if (r.hasTilt) {
        const float phi = r.roll * kDeg, nu = sinf_(phi), nv = cosf_(phi), du = cosf_(phi), dv = -sinf_(phi);
        const float d = clampf(r.pitch * R / 25.f, -R * 0.75f, R * 0.75f);
        const float half = sqrtf_(maxf(0.f, R * R * 0.80f - d * d));
        const float mu = cu + nu * d, mv = cv + nv * d;
        p.line(mu - du * half, mv - dv * half, mu + du * half, mv + dv * half, 0.0016f, ph2);
        for (int s = -1; s <= 1; s += 2)
            p.line(mu + du * half * s, mv + dv * half * s, mu + du * half * s + nu * R * 0.12f,
                   mv + dv * half * s + nv * R * 0.12f, 0.0016f, ph2);
    }
    // speed on the left, height on the right
    Str sp, alt;
    speedStr(sp, r);
    altStr(alt, r, false);
    const char* labels[2] = {"SPD", "ALT"};
    const char* values[2] = {sp.c(), alt.c()};
    const char* units[2] = {r.UNIT, r.imperial ? "FT" : "M"};
    for (int i = 0; i < 2; ++i) {
        const float bu = i ? w - 0.112f : 0.020f;
        p.outline(bu, 0.082f, 0.092f, 0.054f, 0, 0.0014f, ph2);
        p.textMid(labels[i], bu + 0.006f, 0.092f, 0.009f, ph2, 0, F_SEMI);
        p.textMid(units[i], bu + 0.086f, 0.092f, 0.009f, ph2, 2, F_SEMI);
        p.textMid(values[i], bu + 0.086f, 0.117f, 0.028f, ph, 2, F_SEMI);
    }
    // the grid reference (10 m squares), the time, gear and trip
    const int e = ((int(r.x / 10.f) % 10000) + 10000) % 10000, n = ((int(r.y / 10.f) % 10000) + 10000) % 10000;
    Str grid, ck, gr, trip;
    grid.add("GRID ").num(e, 4, '0').add(' ').num(n, 4, '0');
    if (r.hasClock) ck.num(r.hour, 2, '0').num(r.minute, 2, '0').add(" HRS");
    else ck.add("---- HRS");
    gr.add("GEAR ");
    gearStr(gr, r);
    tripStr(trip.add("TRIP "), r);
    p.textMid(grid.c(), 0.020f, 0.160f, 0.0105f, ph, 0, F_SEMI);
    p.textMid(ck.c(), w - 0.020f, 0.160f, 0.0105f, ph, 2, F_SEMI);
    p.textMid(trip.c(), 0.020f, 0.180f, 0.0095f, ph2, 0, F_SEMI);
    p.textMid(gr.c(), w - 0.020f, 0.180f, 0.0095f, ph2, 2, F_SEMI);
    engineLamp(p, r, cu, 0.176f, 0.009f);
    // scan lines over it all
    for (float y = 0.002f; y < h; y += 0.004f) p.rect(0, y, w, 0.0012f, 0x00000030);
    nameTag(p, r, 0.006f, -0.012f, 0.017f, ph, 0, F_SEMI);
}
