// Speedometer: two wheels: superbike, sport bike, cruiser, dirt bike, scooter, electric bike, bicycle.
// Part of speedometer.cpp.

// ---- Shared: a motorbike from behind, a lean meter, an LCD window, warning lamps ----------------------------------
// A motorbike and rider seen from behind, standing on (cu, cv), SIZE tall, leaning ROLL degrees (right down positive).
void bikeRear(const Pen& p, float cu, float cv, float size, float roll, uint32_t body, uint32_t tyre) {
    const float th = roll * kDeg, c = cosf_(th), s = sinf_(th);
    auto put = [&](float x, float y, float* u, float* v) {  // x across, y up (negative), turned about the tyre's foot
        *u = cu + (x * c - y * s) * size;
        *v = cv + (x * s + y * c) * size;
    };
    static const float tyreP[] = {-0.07f, 0.f, 0.07f, 0.f, 0.07f, -0.30f, -0.07f, -0.30f};
    static const float tail[] = {-0.16f, -0.28f, 0.16f, -0.28f, 0.25f, -0.46f, -0.25f, -0.46f};
    static const float rider[] = {-0.22f, -0.46f, 0.22f, -0.46f, 0.17f, -0.78f, -0.17f, -0.78f};
    const float* parts[3] = {tyreP, tail, rider};
    const uint32_t cols[3] = {tyre, body, body};
    for (int k = 0; k < 3; ++k) {
        float q[8];
        for (int i = 0; i < 4; ++i) put(parts[k][2 * i], parts[k][2 * i + 1], q + 2 * i, q + 2 * i + 1);
        p.poly(q, 4, cols[k]);
    }
    float hu, hv;
    put(0, -0.90f, &hu, &hv);
    p.disc(hu, hv, size * 0.13f, body, 16);
}
// A lean meter over the top of (cu, cv): a scale to 60 degrees each way, the furthest each way marked, the bike leaning.
void leanMeter(const Pen& p, float cu, float cv, float R, const Readout& r, uint32_t tick, uint32_t bike, uint32_t mark) {
    for (int k = -4; k <= 4; ++k)
        p.radial(cu, cv, R * (k % 2 ? 0.90f : 0.82f), R, k * 15.f * kDeg, R * (k ? 0.045f : 0.06f), tick);
    if (r.hasTilt) {
        p.radial(cu, cv, R * 0.74f, R * 1.04f, -minf(r.leanL, 60.f) * kDeg, R * 0.07f, mark);
        p.radial(cu, cv, R * 0.74f, R * 1.04f, minf(r.leanR, 60.f) * kDeg, R * 0.07f, mark);
    }
    bikeRear(p, cu, cv, R * 0.70f, r.hasTilt ? clampf(r.roll, -60.f, 60.f) : 0.f, bike, darken(bike, 0.5f));
}
// A liquid-crystal window sunk into its housing, its background fading from TOP to BOTTOM.
void lcdPanel(const Pen& p, float u, float v, float w, float h, float radius, uint32_t top, uint32_t bottom) {
    p.rrect(u - 0.002f, v - 0.002f, w + 0.004f, h + 0.004f, radius + 0.002f, 0x000000B0);
    p.grad(u, v, w, h, top, bottom, false, radius);
    p.grad(u, v, w, minf(h * 0.22f, 0.014f), 0x00000038, 0x00000000, false, radius);
}
// A row of warning lamps with a letter on each: neutral, main beam, oil, engine.
void bikeLamps(const Pen& p, const Readout& r, float u, float v, float step, float rad) {
    const bool neutral = r.hasRpm && r.gear == 0;
    const bool hurt = r.hasHealth && r.health < 400.f;
    const uint32_t cols[4] = {0x2BE36AFF, 0x3D7BFFFF, 0xFF3A2AFF, 0xFFB000FF};
    const bool on[4] = {neutral, false, hurt && r.health < 100.f, hurt};
    const char* const L[4] = {"N", "D", "O", "FI"};
    for (int i = 0; i < 4; ++i) {
        const float cu = u + step * i;
        lamp(p, cu, v, rad, cols[i], on[i]);
        p.textMid(L[i], cu, v, rad * (i == 3 ? 1.05f : 1.3f), on[i] ? 0x0A0A0AFF : 0x6A6E76FF, 1, F_SEMI);
    }
}
// A small seven-segment readout with a word before it, both on an LCD.
void lcdRow(const Pen& p, const char* label, const char* value, float uL, float uR, float v, float h, uint32_t ink,
            uint32_t ghost) {
    p.textMid(label, uL, v, h * 0.62f, ink, 0, F_SEMI);
    sevenSeg(p, value, uR, v - h * 0.5f, h, ink, ghost, 2, 0.08f, 0.15f);
}

// ---- Superbike: a dark race display: a rev bar that sweeps up from the left, the speed and gear big, lean ----------
void drawSuperbike(const Readout& r, const Pen& p) {
    const float w = 0.30f, h = 0.15f;
    const uint32_t accent = accentOr(r, 0xE8202AFF), dim = 0x8C93A0FF, text = 0xD6DAE2FF;
    const bool flash = r.shift && blink(r, 10.f);
    // the housing: smoked glass with its top left corner cut away
    const float c = 0.034f, k = 0.010f;
    const float body[] = {c, 0, w - k, 0, w, k, w, h - k, w - k, h, k, h, 0, h - k, 0, c};
    float shadow[16];
    for (int i = 0; i < 8; ++i) shadow[2 * i] = body[2 * i] + 0.004f, shadow[2 * i + 1] = body[2 * i + 1] + 0.006f;
    p.poly(shadow, 8, 0x00000080);
    p.poly(body, 8, 0x0A0B0FF4);
    p.line(0, c, c, 0, 0.0025f, accent);
    p.line(c, 0.0005f, 0.120f, 0.0005f, 0.0025f, accent);
    // the rev bar: low at the left, sweeping up, then flat across the top
    const int n = 34;
    const float u0 = 0.018f, u1 = w - 0.012f, span = u1 - u0;
    auto base = [](float t) { return 0.022f + 0.040f * (1.f - smoothstep(t / 0.34f)); };
    const float red = redFrac(r);
    Zones z = {red * 0.80f, red, 0xFFFFFFFF, 0xFFC21AFF, accent, 0xFFFFFF14, alpha(accent, 0x45)};
    if (flash) z.c0 = z.c1 = z.c2 = accent;
    const int lit = int(sat(revOrSpeed(r)) * n + 0.5f);
    for (int i = 0; i < n; ++i) {
        const float t0 = float(i) / n, t1 = (i + 0.70f) / n, tm = (i + 0.5f) / n;
        const float x0 = u0 + span * t0, x1 = u0 + span * t1, hh = 0.009f + 0.009f * tm;
        const uint32_t col = zoneColour(z, tm, i < lit);
        p.quad(x0, base(t0) - hh, x1, base(t1) - hh, x1, base(t1), x0, base(t0), col);
    }
    if (r.hasRpm) {
        const int top = iround(r.rpmMax / 1000.f), every = top > 12 ? 2 : 1;
        for (int q = 0; q <= top; q += every) {
            const float t = q * 1000.f / r.rpmMax;
            p.textMid(Str().num(q).c(), u0 + span * t + 0.002f, base(t) + 0.009f, 0.0095f,
                      q * 1000.f >= r.redline ? accent : dim, 1, F_SEMI);
        }
    }
    // the speed and the gear
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), 0.200f, 0.084f, 0.060f, 0xFFFFFFFF, 2, F_BLACK_IT);
    p.textMid(r.unit, 0.200f, 0.114f, 0.011f, accent, 2, F_SEMI);
    p.rrect(0.218f, 0.050f, 0.068f, 0.066f, 0.008f, flash ? accent : 0x14161CFF);
    p.outline(0.218f, 0.050f, 0.068f, 0.066f, 0.008f, 0.0016f, flash ? 0xFFFFFFFF : alpha(accent, 0xC0));
    Str g;
    gearStr(g, r);
    p.textMid(g.c(), 0.252f, 0.083f, 0.054f, 0xFFFFFFFF, 1, F_BLACK_IT);
    // lean: the meter, how far now, the furthest each way
    const float lu = 0.048f, lv = 0.136f, lR = 0.038f;
    leanMeter(p, lu, lv, lR, r, 0x6A717DFF, text, accent);
    if (r.hasTilt) {
        Str now, L, R;
        deg(now.num(iround(fabsf_(r.roll))));
        deg(L.num(iround(r.leanL)));
        deg(R.num(iround(r.leanR)));
        p.textMid(now.c(), lu, lv - lR - 0.010f, 0.011f, text, 1, F_SEMI);
        p.textMid(L.c(), lu - lR * 0.87f, lv - 0.002f, 0.009f, dim, 1, F_SEMI);
        p.textMid(R.c(), lu + lR * 0.87f, lv - 0.002f, 0.009f, dim, 1, F_SEMI);
    }
    // the bottom line: best speed, time on the bike, the clock
    p.rect(0.096f, 0.126f, w - 0.108f, 0.001f, 0xFFFFFF22);
    Str best, t, ck;
    best.add("TOP ").num(iround(r.peak));
    t.add("TIME ");
    elapsedStr(t, r.inside);
    clockStr(ck, r);
    p.textMid(best.c(), 0.098f, 0.138f, 0.0105f, text, 0, F_SEMI);
    p.textMid(t.c(), 0.196f, 0.138f, 0.0105f, dim, 1, F_SEMI);
    p.textMid(ck.c(), w - 0.012f, 0.138f, 0.0105f, text, 2, F_SEMI);
    engineLamp(p, r, 0.252f, 0.041f, 0.009f);
    nameTag(p, r, 0.004f, -0.014f, 0.017f, 0xF2F4F8FF, 0, F_BOLD_IT);
}

// ---- Sport bike: a white-faced rev counter beside a grey-green LCD with the speed ---------------------------------
void drawSportBike(const Readout& r, const Pen& p) {
    const float cu = 0.084f, cv = 0.092f, R = 0.078f;
    const uint32_t accent = accentOr(r, 0xFF7A00FF), ink = 0x1B2318FF, ghost = 0x1B231814;
    // the housing: the round rev counter joined to a box for the screen
    const float bu = 0.100f, bv = 0.040f, bw = 0.168f, bh = 0.116f;
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.14f, 0x00000080);
    p.rrect(bu + 0.004f, bv + 0.006f, bw, bh, 0.016f, 0x00000080);
    p.rrect(bu, bv, bw, bh, 0.016f, 0x17181CFF);
    p.disc(cu, cv, R * 1.14f, 0x17181CFF);
    p.grad(bu, bv, bw, 0.010f, 0xFFFFFF18, 0xFFFFFF00, false, 0.016f);
    metalRing(p, cu, cv, R * 1.00f, R * 1.06f, 0x2A2D33FF, 0x9EA4ACFF);
    GaugeStyle g = classicStyle(0x15171BFF, 0x15171BFF, accent, 0x15171BFF, 0xE0201AFF, 0x5A5F68FF, F_SEMI, N_SWORD);
    g.face = 0xF6F6F3FF, g.faceEdge = 0xD8DADDFF, g.numSize = 0.17f, g.needleW = 0.075f;
    if (r.hasRpm) tachGauge(p, cu, cv, R, r, g, "x1000 r/min");
    else speedGauge(p, cu, cv, R, r, g);
    glare(p, cu, cv, R);
    // the screen
    const float lu = 0.176f, lv = 0.050f, lw = 0.084f, lh = 0.090f;
    lcdPanel(p, lu, lv, lw, lh, 0.006f, 0xB5C2A6FF, 0x97A589FF);
    Str sp;
    speedStr(sp, r);
    sevenSeg(p, sp.c(), lu + lw - 0.006f, lv + 0.008f, 0.034f, ink, ghost, 2);
    p.textMid(r.unit, lu + lw - 0.006f, lv + 0.050f, 0.0085f, ink, 2, F_SEMI);
    Str ck;
    clockStr(ck, r);
    sevenSeg(p, ck.c(), lu + 0.006f, lv + 0.044f, 0.011f, ink, 0, 0, 0.08f, 0.15f);
    p.rect(lu + 0.004f, lv + 0.060f, lw - 0.008f, 0.0008f, alpha(ink, 0x50));
    Str gr, trip;
    gearStr(gr, r);
    p.textMid("GEAR", lu + 0.006f, lv + 0.068f, 0.0072f, ink, 0, F_SEMI);
    sevenSeg(p, gr.c(), lu + 0.008f, lv + 0.073f, 0.014f, ink, ghost, 0);
    tripStr(trip, r, false);
    p.textMid("TRIP", lu + lw - 0.006f, lv + 0.068f, 0.0072f, ink, 2, F_SEMI);
    sevenSeg(p, trip.c(), lu + lw - 0.006f, lv + 0.074f, 0.012f, ink, ghost, 2, 0.08f, 0.15f);
    // warning lamps under the screen
    bikeLamps(p, r, lu + 0.012f, lv + lh + 0.009f, 0.020f, 0.0055f);
    nameTag(p, r, 0.006f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Cruiser: a chrome console on the tank: a round speedometer, lamps, then a little screen or an odometer -----
void drawCruiser(const Readout& r, const Pen& p) {
    const bool old = r.era == CLASSIC || r.era == RETRO;
    const float pu = 0.035f, pw = 0.130f, ph = 0.232f, cu = 0.100f, cv = 0.067f, R = 0.054f;
    // the console: a chrome-edged pill standing on end
    p.rrect(pu + 0.004f, 0.006f, pw, ph, pw * 0.5f, 0x00000080);
    p.grad(pu, 0, pw, ph, 0xEEF1F4FF, 0x6E747CFF, true, pw * 0.5f);
    p.grad(pu + 0.005f, 0.005f, pw - 0.010f, ph - 0.010f, old ? 0x2A1E16FF : 0x1C1D20FF, old ? 0x120C08FF : 0x0A0A0BFF,
           false, pw * 0.5f - 0.005f);
    // the speedometer in a deep chrome bezel
    metalRing(p, cu, cv, R * 0.98f, R * 1.16f, 0x50555CFF, 0xF4F6F8FF);
    GaugeStyle g = old ? classicStyle(0x1A1612FF, 0x1A1612FF, 0xC8261EFF, 0x1A1A1AFF, 0xC8261EFF, 0x5A4632FF, F_SERIF, N_SWORD)
                       : classicStyle(0xF2F2F2FF, 0xF2F2F2FF, 0xFF7A1AFF, 0x202226FF, 0xE0302AFF, 0xB0B4BAFF, F_UI, N_TAPER);
    g.face = old ? 0xF0E7CFFF : 0x0E0F11FF, g.faceEdge = old ? 0xD9CDB0FF : 0x1A1B1EFF;
    g.numSize = 0.17f;
    speedGauge(p, cu, cv, R, r, g, 7, 2, true, r.UNIT);
    glare(p, cu, cv, R, 0xFFFFFF18);
    // the lamps
    bikeLamps(p, r, cu - 0.033f, 0.144f, 0.022f, 0.0060f);
    // below: a little screen (newer), or a mileage drum (older)
    const float wu = cu - 0.040f, wv = 0.160f, ww = 0.080f, wh = 0.036f;
    if (old) {
        p.rrect(wu, wv + 0.004f, ww, 0.022f, 0.003f, 0x0A0A0AFF);
        Str od;
        od.num((long long)(r.trip * 10.f) % 100000, 5, '0');
        for (int i = 0; i < 5; ++i) {
            const char ch[2] = {od.s[i], 0};
            const float x = wu + 0.004f + (ww - 0.008f) * (i + 0.5f) / 5.f;
            if (i == 4) p.rect(x - 0.0072f, wv + 0.006f, 0.0144f, 0.018f, 0xEDE4CCFF);
            p.textMid(ch, x, wv + 0.015f, 0.013f, i == 4 ? 0x1A1612FF : 0xEDE4CCFF, 1, F_SERIF);
        }
        p.textMid("TRIP", cu, wv + 0.036f, 0.0085f, 0xC9B48AFF, 1, F_SERIF);
    } else {
        lcdPanel(p, wu, wv, ww, wh, 0.005f, 0x1E2A33FF, 0x0F161CFF);
        const uint32_t ink = 0xBFE6FFFF, gh = 0xBFE6FF14;
        Str gr, trip, ck;
        gearStr(gr, r);
        sevenSeg(p, gr.c(), wu + 0.006f, wv + 0.006f, 0.024f, ink, gh, 0);
        tripStr(trip, r, false);
        sevenSeg(p, trip.c(), wu + ww - 0.005f, wv + 0.006f, 0.011f, ink, 0, 2, 0.08f, 0.15f);
        clockStr(ck, r);
        sevenSeg(p, ck.c(), wu + ww - 0.005f, wv + 0.021f, 0.010f, alpha(ink, 0xB0), 0, 2, 0.08f, 0.15f);
    }
    // a badge at the foot
    p.disc(cu, 0.212f, 0.010f, old ? 0xC9A45AFF : 0xFF7A1AFF, 20);
    p.disc(cu, 0.212f, 0.007f, old ? 0x5A3A14FF : 0x1C1D20FF, 20);
    p.textMid(old ? "V" : "V2", cu, 0.212f, 0.008f, old ? 0xE8CF8AFF : 0xFF9A4AFF, 1, F_SEMI);
    nameTag(p, r, cu, -0.012f, 0.016f, old ? 0xF0E2C0FF : 0xF2F4F8FF, 1, old ? F_SERIF_BOLD : F_SEMI);
}

// ---- Dirt bike: a grey-green LCD in an orange rubber surround (older: two round pods in black rubber) ------------
void drawDirtBike(const Readout& r, const Pen& p) {
    const float w = 0.22f, h = 0.14f;
    if (r.era == CLASSIC || r.era == RETRO) {
        // a 70s trail bike: speedometer and rev counter in rubber cups
        const float cuS = 0.064f, cuT = 0.160f, cvS = 0.072f, cvT = 0.080f, RS = 0.058f, RT = 0.046f;
        for (int k = 0; k < 2; ++k) {
            const float cu = k ? cuT : cuS, cv = k ? cvT : cvS, R = k ? RT : RS;
            p.disc(cu + 0.003f, cv + 0.005f, R * 1.18f, 0x00000080);
            p.disc(cu, cv, R * 1.18f, 0x1C1C1EFF);
            p.band(cu, cv, R * 1.10f, R * 1.18f, -2.2f, -0.2f, 0xFFFFFF14);
            metalRing(p, cu, cv, R * 0.97f, R * 1.03f, 0x3A3D42FF, 0xC9CED5FF, 20);
        }
        GaugeStyle g = classicStyle(0xF2F2F2FF, 0xF2F2F2FF, 0xFF6A10FF, 0x202020FF, 0xE0302AFF, 0xFF8A3AFF, F_COND, N_TAPER);
        g.face = 0x0E0E0FFF;
        speedGauge(p, cuS, cvS, RS * 0.97f, r, g, 6);
        glare(p, cuS, cvS, RS * 0.97f);
        g.numSize = 0.19f;
        if (r.hasRpm) tachGauge(p, cuT, cvT, RT * 0.97f, r, g, "x1000");
        else {
            p.disc(cuT, cvT, RT * 0.97f, 0x0E0E0FFF);
            clockDial(p, cuT, cvT, RT * 0.97f, r, 0xF2F2F2FF, 0xF2F2F2FF, 0xFF6A10FF, F_COND, false);
        }
        glare(p, cuT, cvT, RT * 0.97f);
        const float nu = 0.117f, nv = 0.130f;
        p.disc(nu, nv, 0.0085f, 0x1C1C1EFF, 16);
        lamp(p, nu, nv, 0.0055f, 0x2BE36AFF, r.hasRpm && r.gear == 0);
        p.textMid("N", nu, nv, 0.0068f, 0x0A0A0AFF, 1, F_SEMI);
        nameTag(p, r, 0.006f, -0.012f, 0.016f, 0xF2E4C2FF, 0, F_COND);
        return;
    }
    const uint32_t rubber = accentOr(r, 0xFF6A10FF), ink = 0x1B2318FF, ghost = 0x1B231812;
    p.rrect(0.004f, 0.006f, w, h, 0.028f, 0x00000080);
    p.grad(0, 0, w, h, lighten(rubber, 0.12f), darken(rubber, 0.25f), false, 0.028f);
    p.outline(0, 0, w, h, 0.028f, 0.0018f, darken(rubber, 0.45f));
    const float lu = 0.014f, lv = 0.014f, lw = w - 0.028f, lh = h - 0.028f;
    lcdPanel(p, lu, lv, lw, lh, 0.012f, 0xB9C5AAFF, 0x98A58AFF);
    // a thin rev bar across the top of the screen
    Zones z = {redFrac(r) * 0.85f, redFrac(r), ink, ink, 0xB0201AFF, alpha(ink, 0x14), 0xB0201A30};
    segBar(p, lu + 0.008f, lv + 0.006f, lw - 0.016f, 0.008f, 30, revOrSpeed(r), z, 0.30f, 0.002f, true);
    // the speed, big; the gear beside it
    Str sp;
    speedStr(sp, r);
    sevenSeg(p, sp.c(), lu + 0.128f, lv + 0.022f, 0.048f, ink, ghost, 2);
    p.textMid(r.UNIT, lu + 0.128f, lv + 0.080f, 0.0085f, ink, 2, F_SEMI);
    p.rect(lu + 0.136f, lv + 0.020f, 0.0010f, 0.064f, alpha(ink, 0x40));
    Str gr;
    gearStr(gr, r);
    p.textMid("GEAR", lu + 0.163f, lv + 0.026f, 0.0075f, ink, 1, F_SEMI);
    sevenSeg(p, gr.c(), lu + 0.163f, lv + 0.033f, 0.030f, ink, ghost, 1);
    // which way: an arrow pointing north, and the bearing
    const float au = lu + 0.020f, av = lv + 0.044f, aR = 0.011f, a = -r.heading * kDeg;
    p.ring(au, av, aR * 1.25f, aR * 1.40f, alpha(ink, 0x60));
    float q[8];
    along(au, av, a, aR, 0, q + 0, q + 1);
    along(au, av, a, -aR * 0.6f, aR * 0.62f, q + 2, q + 3);
    along(au, av, a, -aR * 0.25f, 0, q + 4, q + 5);
    along(au, av, a, -aR * 0.6f, -aR * 0.62f, q + 6, q + 7);
    p.poly(q, 4, ink);
    p.textMid(compassPoint(r.heading), au, av + aR * 2.3f, 0.0085f, ink, 1, F_SEMI);
    // the bottom row: trip, height, clock
    p.rect(lu + 0.006f, lv + 0.090f, lw - 0.012f, 0.0008f, alpha(ink, 0x50));
    Str trip, alt, ck;
    tripStr(trip, r);
    altStr(alt, r);
    clockStr(ck, r);
    const float bv = lv + 0.101f;
    p.textMid(trip.c(), lu + 0.008f, bv, 0.0095f, ink, 0, F_SEMI);
    p.textMid(alt.c(), lu + lw * 0.53f, bv, 0.0095f, ink, 1, F_SEMI);
    p.textMid(ck.c(), lu + lw - 0.008f, bv, 0.0095f, ink, 2, F_SEMI);
    engineLamp(p, r, lu + 0.163f, lv + 0.074f, 0.0085f);
    nameTag(p, r, 0.006f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Scooter: a cream pill with a mint edge: a half-round dial, the speed in a little window, an ECO leaf --------
void leaf(const Pen& p, float cu, float cv, float size, uint32_t c, uint32_t vein) {
    float q[40];
    int n = 0;
    for (int i = 0; i <= 9; ++i) {  // one side of the leaf, then back down the other, leaning 40 degrees
        const float x = (i / 9.f - 0.5f) * 2.f, bulge = 0.42f * (1.f - x * x);
        along(cu, cv, 0.7f, x * size, -bulge * size, q + 2 * n, q + 2 * n + 1), ++n;
    }
    for (int i = 8; i >= 1; --i) {
        const float x = (i / 9.f - 0.5f) * 2.f, bulge = 0.42f * (1.f - x * x);
        along(cu, cv, 0.7f, x * size, bulge * size, q + 2 * n, q + 2 * n + 1), ++n;
    }
    p.poly(q, n, c);
    float u0, v0, u1, v1;
    along(cu, cv, 0.7f, -size * 1.15f, 0, &u0, &v0);
    along(cu, cv, 0.7f, size * 0.8f, 0, &u1, &v1);
    p.line(u0, v0, u1, v1, size * 0.12f, vein);
}
void drawScooter(const Readout& r, const Pen& p) {
    const float w = 0.24f, h = 0.15f, cu = w * 0.5f, cv = 0.100f, R = 0.082f;
    const uint32_t mint = accentOr(r, 0x5CC9A7FF), cream = 0xF6EFE2FF, ink = 0x4A3B2EFF, coral = 0xFF6F61FF;
    p.rrect(0.004f, 0.006f, w, h, 0.050f, 0x00000070);
    p.grad(0, 0, w, h, 0xFBF6ECFF, 0xE9DFCBFF, false, 0.050f);
    p.outline(0, 0, w, h, 0.050f, 0.0040f, mint);
    // the half-round dial over the top
    const float a0 = -90.f * kDeg, a1 = 90.f * kDeg;
    p.band(cu, cv, R * 0.80f, R * 0.88f, a0, a1, alpha(mint, 0x40));
    arcBar(p, cu, cv, R * 0.80f, R * 0.88f, a0, a1, speedFrac(r), 0, mint);
    const float st = niceStep(r.dialMax, 6), top = niceTop(r.dialMax, st);
    for (int i = 0; i <= int(top / st * 2 + 0.01f); ++i) {
        const float v = st * 0.5f * i, a = a0 + (a1 - a0) * v / top;
        const bool major = i % 2 == 0;
        p.radial(cu, cv, R * (major ? 0.68f : 0.72f), R * 0.77f, a, R * (major ? 0.030f : 0.016f), ink);
        if (major) p.textMid(Str().num(iround(v)).c(), Pen::pu(cu, R * 0.56f, a), Pen::pv(cv, R * 0.56f, a), 0.011f, ink, 1, F_SEMI);
    }
    const float a = a0 + (a1 - a0) * clampf(r.spdG / top, 0.f, 1.02f);
    needle(p, cu, cv, a, R * 0.84f, R * 0.07f, R * 0.10f, coral, N_TAPER);
    p.disc(cu, cv, R * 0.09f, ink, 20);
    p.disc(cu, cv, R * 0.04f, cream, 12);
    // the speed in a small mint window under the hub
    Str sp;
    speedStr(sp, r);
    const float wu = cu - 0.030f, wv = cv + 0.012f;
    p.rrect(wu, wv, 0.060f, 0.026f, 0.010f, alpha(mint, 0x38));
    p.textMid(sp.c(), cu - 0.004f, wv + 0.013f, 0.018f, ink, 1, F_SEMI);
    p.textMid(r.unit, cu + 0.018f, wv + 0.016f, 0.0075f, ink, 1, F_SEMI);
    // ECO when riding gently, the clock
    const bool eco = r.kmh > 1.f && r.accelG < 0.12f;
    leaf(p, 0.040f, 0.122f, 0.010f, eco ? 0x3DBE6AFF : 0xCFC6B4FF, eco ? 0xE9FFF0FF : 0xEFE8DAFF);
    p.textMid("ECO", 0.056f, 0.123f, 0.0095f, eco ? 0x2E9E56FF : 0xBDB3A0FF, 0, F_SEMI);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), w - 0.034f, 0.123f, 0.012f, ink, 2, F_SEMI);
    engineLamp(p, r, cu, 0.140f, 0.008f);
    nameTag(p, r, cu, -0.012f, 0.016f, 0xF6EFE2FF, 1, F_SEMI);
}

// ---- Electric bike: a slim ring: speed round the outside, power and regeneration inside, the speed in thin type ---
void lightning(const Pen& p, float cu, float cv, float s, uint32_t c) {
    const float q[12] = {cu + s * 0.15f, cv - s, cu - s * 0.45f, cv + s * 0.12f, cu - s * 0.02f, cv + s * 0.12f,
                         cu - s * 0.15f, cv + s, cu + s * 0.45f, cv - s * 0.12f, cu + s * 0.02f, cv - s * 0.12f};
    p.poly(q, 6, c);
}
void drawEBike(const Readout& r, const Pen& p) {
    const float cu = 0.110f, cv = 0.110f, R = 0.106f;
    const uint32_t cyan = accentOr(r, 0x2EE6FFFF), green = 0x4CFF8AFF, text = 0xF2F6FAFF, dim = 0x7C8796FF;
    p.disc(cu + 0.003f, cv + 0.005f, R, 0x00000070);
    p.disc(cu, cv, R, 0x0A0E13EE);
    p.ring(cu, cv, R * 0.975f, R, 0x2A3644FF);
    // speed round the outside
    const float a0 = -135.f * kDeg, a1 = 135.f * kDeg;
    arcBar(p, cu, cv, R * 0.86f, R * 0.92f, a0, a1, speedFrac(r), 0xFFFFFF12, cyan);
    const float st = niceStep(r.dialMax, 4), top = niceTop(r.dialMax, st);
    for (float v = 0; v <= top + 0.01f; v += st) {
        const float a = a0 + (a1 - a0) * v / top;
        p.textMid(Str().num(iround(v)).c(), Pen::pu(cu, R * 0.76f, a), Pen::pv(cv, R * 0.76f, a), 0.0085f, dim, 1, F_SEMI);
    }
    // power (speeding up) to the right of the top, regeneration (slowing) to the left
    const float pw = clampf(r.accelG / 0.35f, -1.f, 1.f), b = 70.f * kDeg;
    p.band(cu, cv, R * 0.64f, R * 0.67f, -b, b, 0xFFFFFF10);
    if (pw > 0.02f) p.band(cu, cv, R * 0.62f, R * 0.69f, 0, b * pw, cyan);
    else if (pw < -0.02f) p.band(cu, cv, R * 0.62f, R * 0.69f, b * pw, 0, green);
    p.radial(cu, cv, R * 0.60f, R * 0.71f, 0, 0.0012f, 0xFFFFFF60);
    lightning(p, cu, cv - R * 0.44f, 0.007f, pw > 0.02f ? cyan : dim);
    // the speed
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv + 0.004f, 0.056f, text, 1, F_THIN);
    p.textMid(r.unit, cu, cv + 0.036f, 0.011f, cyan, 1, F_SEMI);
    // trip and clock in the gap at the bottom
    Str trip, ck;
    tripStr(trip, r);
    clockStr(ck, r);
    p.textMid(trip.c(), cu, cv + R * 0.62f, 0.0095f, dim, 1, F_SEMI);
    p.textMid(ck.c(), cu, cv + R * 0.80f, 0.0110f, text, 1, F_SEMI);
    engineLamp(p, r, cu, cv - R * 0.27f, 0.008f);
    nameTag(p, r, cu, -0.012f, 0.016f, 0xF2F4F8FF, 1, F_SEMI);
}

// ---- Bicycle: a handlebar bike computer: grey LCD, the speed big, then trip, time and height ---------------------
void drawBicycle(const Readout& r, const Pen& p) {
    const float w = 0.18f, h = 0.20f, bu = 0.012f, bw = w - 0.024f;
    const uint32_t ink = 0x20251DFF, ghost = 0x20251D10, accent = accentOr(r, 0xFF5A36FF);
    // buttons on the sides, then the body
    for (int k = 0; k < 2; ++k) {
        p.rrect(bu - 0.006f, 0.040f + k * 0.090f, 0.010f, 0.024f, 0.003f, 0x2A2C30FF);
        p.rrect(bu + bw - 0.004f, 0.040f + k * 0.090f, 0.010f, 0.024f, 0.003f, 0x2A2C30FF);
    }
    p.rrect(bu + 0.004f, 0.006f, bw, h - 0.006f, 0.030f, 0x00000080);
    p.grad(bu, 0, bw, h - 0.006f, 0x45484EFF, 0x1E2024FF, false, 0.030f);
    p.outline(bu, 0, bw, h - 0.006f, 0.030f, 0.0015f, 0x5A5E66FF);
    const float lu = bu + 0.012f, lv = 0.014f, lw = bw - 0.024f, lh = 0.150f;
    lcdPanel(p, lu, lv, lw, lh, 0.012f, 0xC3CCB8FF, 0xA6B09BFF);
    // the speed
    Str sp;
    speedStr(sp, r);
    sevenSeg(p, sp.c(), lu + lw - 0.008f, lv + 0.012f, 0.046f, ink, ghost, 2);
    p.textMid(r.unit, lu + lw - 0.008f, lv + 0.068f, 0.009f, ink, 2, F_SEMI);
    // which way it's heading, small at the left, with an arrow to the north
    p.textMid(compassPoint(r.heading), lu + 0.008f, lv + 0.018f, 0.011f, ink, 0, F_SEMI);
    float q[6];
    const float au = lu + 0.014f, av = lv + 0.042f, a = -r.heading * kDeg;
    along(au, av, a, 0.008f, 0, q + 0, q + 1);
    along(au, av, a, -0.006f, 0.005f, q + 2, q + 3);
    along(au, av, a, -0.006f, -0.005f, q + 4, q + 5);
    p.poly(q, 3, alpha(ink, 0xA0));
    p.rect(lu + 0.006f, lv + 0.080f, lw - 0.012f, 0.0009f, alpha(ink, 0x60));
    // trip, time riding, height
    Str trip, t, alt;
    tripStr(trip, r, false);
    elapsedStr(t, r.inside);
    altStr(alt, r, false);
    const float uL = lu + 0.008f, uR = lu + lw - 0.008f;
    lcdRow(p, r.imperial ? "TRIP mi" : "TRIP km", trip.c(), uL, uR, lv + 0.094f, 0.013f, ink, ghost);
    lcdRow(p, "TIME", t.c(), uL, uR, lv + 0.115f, 0.013f, ink, ghost);
    lcdRow(p, r.imperial ? "ALT ft" : "ALT m", alt.c(), uL, uR, lv + 0.136f, 0.013f, ink, ghost);
    // the clock and the brand stripe under the screen
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), bu + bw * 0.5f, lv + lh + 0.016f, 0.010f, 0xD8DCE2FF, 1, F_SEMI);
    p.rect(bu + bw * 0.5f - 0.012f, lv + lh + 0.027f, 0.024f, 0.0025f, accent);
    nameTag(p, r, w * 0.5f, -0.012f, 0.016f, 0xF2F4F8FF, 1, F_SEMI);
}
