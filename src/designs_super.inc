// Speedometer: the super cars, each its own, the SFB 1000 and the Alvino V1. Part of speedometer.cpp.
// Each design draws inside its own box (kDesigns in frame.inc gives its width and height in units).

// ---- Tempesta: an exotic's angular screen: slanted rev bar, huge digits, a hex gear -------------------------------
void drawSuperHex(const Readout& r, const Pen& p) {
    const float w = 0.36f, h = 0.15f, cut = 0.028f;
    const uint32_t accent = accentOr(r, 0xFFC400FF);
    const bool flash = r.shift && blink(r, 8.f);
    const float shape[12] = {cut, 0, w, 0, w, h - cut, w - cut, h, 0, h, 0, cut};
    float sh[12];
    for (int i = 0; i < 6; ++i) sh[2 * i] = shape[2 * i] + 0.005f, sh[2 * i + 1] = shape[2 * i + 1] + 0.006f;
    p.poly(sh, 6, 0x00000080);
    p.poly(shape, 6, 0x07080BEC);
    const int cf = texture(T_CARBON);  // carbon fibre under it all, faint
    tile(p, cf, 0, cut, w, h - 2 * cut, 0, 0, 0.06f, 0.42f);
    tile(p, cf, cut, 0, w - cut, cut, 0, 0, 0.06f, 0.42f);
    tile(p, cf, 0, h - cut, w - cut, cut, 0, 0, 0.06f, 0.42f);
    p.grad(0, 0.05f, w, h - 0.05f, 0x00000000, 0x000000A0);  // darker toward the bottom, for the digits
    for (int i = 0; i < 6; ++i) {
        const int j = (i + 1) % 6;
        p.line(shape[2 * i], shape[2 * i + 1], shape[2 * j], shape[2 * j + 1], 0.0018f, alpha(accent, 0xB0));
    }
    // the rev bar: slanted segments rising toward the redline (the speed where the revs can't be read)
    const int segs = 36;
    const float bx = 0.030f, bw = w - 0.060f, by = 0.020f, bh = 0.024f, slant = 0.008f;
    const float frac = revOrSpeed(r), red = redFrac(r);
    const int lit = int(sat(frac) * segs + 0.5f);
    for (int i = 0; i < segs; ++i) {
        const float f = (i + 0.5f) / segs, sx = bx + bw * i / segs, sw = bw / segs * 0.70f;
        uint32_t c = f >= red ? 0xFF2A2AFF : f >= red * 0.75f ? accent : 0xF2F4F8FF;
        if (i >= lit) c = f >= red ? 0x4A1416FF : 0x262A31FF;
        if (flash && i < lit) c = 0xFF2A2AFF;
        const float hh = bh * (0.45f + 0.55f * f);
        p.quad(sx + slant, by + bh - hh, sx + slant + sw, by + bh - hh, sx + sw, by + bh, sx, by + bh, c);
    }
    if (r.hasRpm) {
        const int top = iround(r.rpmMax / 1000.f);
        for (int k = 0; k <= top; ++k) {
            Str n;
            n.num(k);
            p.textMid(n.c(), bx + bw * k / top, by + bh + 0.009f, 0.011f, k * 1000.f >= r.redline ? 0xFF4A4AFF : 0x8C93A0FF, 1, F_SEMI);
        }
    }
    // speed
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), w * 0.70f + 0.003f, 0.095f, 0.064f, 0x00000090, 2, F_IMPACT);
    p.textMid(sp.c(), w * 0.70f, 0.092f, 0.064f, 0xFFFFFFFF, 2, F_IMPACT);
    p.textMid(r.UNIT, w * 0.70f, 0.131f, 0.014f, accent, 2, F_SEMI);
    // the gear in a hexagon
    const float gu = w - 0.060f, gv = 0.095f, gr = 0.032f;
    float ho[12], hi[12];
    for (int i = 0; i < 6; ++i) {
        const float a = kPi / 6.f + i * kPi / 3.f;
        ho[2 * i] = Pen::pu(gu, gr, a), ho[2 * i + 1] = Pen::pv(gv, gr, a);
        hi[2 * i] = Pen::pu(gu, gr * 0.86f, a), hi[2 * i + 1] = Pen::pv(gv, gr * 0.86f, a);
    }
    p.poly(ho, 6, flash ? 0xFF2A2AFF : accent);
    p.poly(hi, 6, flash ? 0x3A0808FF : 0x0C0D10FF);
    Str g;
    gearStr(g, r);
    p.textMid(g.c(), gu, gv, gr * 1.25f, flash ? 0xFFFFFFFF : accent, 1, F_IMPACT);
    // the small print
    p.textMid("SUPER", cut + 0.004f, 0.011f, 0.011f, accent, 0, F_SEMI);
    if (r.hasRpm) {
        Str rv;
        rpmStr(rv, r);
        rv.add(" RPM");
        p.textMid(rv.c(), 0.018f, 0.074f, 0.014f, 0xA0A7B4FF, 0, F_SEMI);
    }
    Str top;
    top.add("TOP ").num(iround(r.peak));
    p.textMid(top.c(), 0.018f, 0.094f, 0.012f, 0x7C8494FF, 0, F_SEMI);
    engineLamp(p, r, 0.060f, 0.114f, 0.012f);
    nameTag(p, r, 0.018f, h - 0.017f, 0.017f, 0xC9CED8FF, 0, F_SEMI, false);
}

// ---- Zorrusso: a round carbon-fibre dial, a ring of rev segments, a green glow --------------------------------------
void drawSuperCarbon(const Readout& r, const Pen& p) {
    const float cu = 0.135f, cv = 0.135f, R = 0.130f;
    const uint32_t accent = accentOr(r, 0x7CFF3AFF);
    const bool flash = r.shift && blink(r, 8.f);
    const float a0 = -135.f * kDeg, a1 = 135.f * kDeg;
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.01f, 0x00000088);
    const int cf = texture(T_CARBON_DISC);
    if (cf >= 0) p.image(cf, cu - R, cv - R, 2 * R, 2 * R);
    else p.disc(cu, cv, R, 0x141518FF);
    p.disc(cu, cv, R * 0.60f, 0x050607D8);
    p.ring(cu, cv, R * 0.60f, R * 0.61f, alpha(accent, 0x50));
    metalRing(p, cu, cv, R * 0.965f, R * 1.005f, 0x16181CFF, 0x8A919CFF);
    const float red = redFrac(r);
    Zones z = {red * 0.8f, red, accent, 0xFFE03AFF, 0xFF3030FF, 0xFFFFFF18, 0xFF303040};
    if (flash) z.c0 = z.c1 = z.c2 = 0xFF3030FF;
    arcSegs(p, cu, cv, R * 0.80f, R * 0.93f, a0, a1, 54, revOrSpeed(r), 0.30f, z);
    // the scale's numbers: thousands of revs, or the speed
    const float top = r.hasRpm ? r.rpmMax / 1000.f : r.dialMax;
    const float step = r.hasRpm ? (top > 10.f ? 2.f : 1.f) : niceStep(r.dialMax, 8);
    for (float v = 0; v <= top + 0.01f; v += step) {
        const float a = a0 + (a1 - a0) * v / top;
        Str n;
        n.num(iround(v));
        const bool hot = r.hasRpm && v * 1000.f >= r.redline;
        p.textMid(n.c(), Pen::pu(cu, R * 0.725f, a), Pen::pv(cv, R * 0.725f, a), R * 0.075f, hot ? 0xFF5050FF : 0xC8CDD5FF, 1, F_SEMI);
    }
    // the speed, as a thin arc inside, and in big digits
    arcBar(p, cu, cv, R * 0.625f, R * 0.645f, a0, a1, speedFrac(r), 0xFFFFFF14, 0xFFFFFFC0);
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv - R * 0.02f, R * 0.50f, 0xFFFFFFFF, 1, F_IMPACT);
    p.textMid(r.UNIT, cu, cv + R * 0.27f, R * 0.105f, accent, 1, F_SEMI);
    p.textMid("CORSA", cu, cv - R * 0.40f, R * 0.085f, alpha(accent, 0xC0), 1, F_SEMI);
    if (r.hasRpm) {
        Str rv;
        rpmStr(rv, r);
        rv.add(" RPM");
        p.textMid(rv.c(), cu, cv + R * 0.42f, R * 0.08f, 0x9AA0AAFF, 1, F_SEMI);
    }
    // the gear, in the gap at the bottom
    const float gu = cu, gv = cv + R * 0.80f, gr = R * 0.15f;
    p.disc(gu, gv, gr * 1.6f, alpha(accent, flash ? 0x60 : 0x22), 24);
    p.disc(gu, gv, gr, flash ? 0xFF3030FF : accent, 24);
    p.disc(gu, gv, gr * 0.84f, 0x0B0C0EFF, 24);
    Str g;
    gearStr(g, r);
    p.textMid(g.c(), gu, gv, gr * 1.25f, 0xFFFFFFFF, 1, F_IMPACT);
    engineLamp(p, r, cu, cv + R * 0.53f, R * 0.08f);
    nameTag(p, r, cu, -0.012f, 0.017f, 0xE8ECF2FF, 1, F_SEMI);
}

// ---- Emerus: a slim strip, nothing more than it needs -------------------------------------------------------------
void drawSuperStrip(const Readout& r, const Pen& p) {
    const float w = 0.44f, h = 0.085f;
    const uint32_t accent = accentOr(r, 0xFF8000FF);
    const bool flash = r.shift && blink(r, 8.f);
    p.rrect(0.004f, 0.005f, w, h, 0.014f, 0x00000070);
    p.grad(0, 0, w, h, 0x121316F2, 0x050506F2, false, 0.014f);
    p.grad(0.014f, 0, w - 0.028f, 0.0035f, flash ? 0xFF2020FF : accent, flash ? 0xFF2020FF : alpha(accent, 0x30), true);
    // speed
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), 0.142f, 0.042f, 0.058f, 0xFFFFFFFF, 2, F_BLACK_IT);
    p.textMid(r.UNIT, 0.147f, 0.060f, 0.011f, accent, 0, F_SEMI);
    // the revs: one thin line, marks every thousand
    const float bu = 0.172f, bw = 0.182f, bv = 0.024f, bh = 0.009f;
    const float f = sat(revOrSpeed(r)), red = redFrac(r);
    p.rect(bu, bv, bw, bh, 0xFFFFFF18);
    if (red < 1.f) p.rect(bu + bw * red, bv, bw * (1.f - red), bh, 0xFF202048);
    const float fill = minf(f, red);
    if (fill > 0) p.grad(bu, bv, bw * fill, bh, alpha(accent, 0x70), accent, true);
    if (f > red) p.rect(bu + bw * red, bv, bw * (f - red), bh, 0xFF2A2AFF);
    if (flash && f > 0) p.rect(bu, bv, bw * f, bh, 0xFF2A2AFF);
    p.rect(bu + bw * f - 0.0015f, bv - 0.003f, 0.003f, bh + 0.006f, 0xFFFFFFFF);
    if (r.hasRpm) {
        const int top = iround(r.rpmMax / 1000.f);
        for (int k = 0; k <= top; ++k) {
            const float x = bu + bw * k / top;
            p.rect(x - 0.0005f, bv + bh + 0.001f, 0.001f, 0.004f, 0xFFFFFF60);
            Str n;
            n.num(k);
            p.textMid(n.c(), x, bv + bh + 0.012f, 0.0085f, k * 1000.f >= r.redline ? 0xFF5A3AFF : 0x80868FFF, 1, F_SEMI);
        }
    }
    Str a;
    if (r.hasRpm) rpmStr(a, r), a.add(" RPM");
    else headingStr(a, r.heading);
    p.textMid(a.c(), bu, 0.070f, 0.011f, 0x9AA0AAFF, 0, F_SEMI);
    Str b;
    b.add("TOP ").num(iround(r.peak));
    p.textMid(b.c(), bu + bw, 0.070f, 0.011f, 0x9AA0AAFF, 2, F_SEMI);
    // the gear
    p.rect(0.369f, 0.016f, 0.0015f, h - 0.032f, 0xFFFFFF30);
    Str g;
    gearStr(g, r);
    p.textMid(g.c(), 0.405f, 0.043f, 0.062f, flash ? 0xFF2A2AFF : accent, 1, F_BLACK_IT);
    engineLamp(p, r, 0.405f, 0.077f, 0.009f);
    nameTag(p, r, 0.006f, -0.016f, 0.016f, 0xF0F0F0FF, 0, F_SEMI);
}

// ---- Furia: a yellow tachometer between two angled screens ----------------------------------------------------------
void tripodScreen(const Pen& p, const float* q, uint32_t edge) {
    float s[8];
    for (int i = 0; i < 4; ++i) s[2 * i] = q[2 * i] + 0.004f, s[2 * i + 1] = q[2 * i + 1] + 0.006f;
    p.poly(s, 4, 0x00000070);
    p.poly(q, 4, 0x0A0B0EF2);
    for (int i = 0; i < 4; ++i) {
        const int j = (i + 1) & 3;
        p.line(q[2 * i], q[2 * i + 1], q[2 * j], q[2 * j + 1], 0.0016f, edge);
    }
}
void drawSuperTripod(const Readout& r, const Pen& p) {
    const uint32_t accent = accentOr(r, 0xE21B1BFF), yellow = 0xFFCC1AFF, ink = 0x111111FF;
    const bool flash = r.shift && blink(r, 8.f);
    const float cu = 0.22f, cv = 0.103f, R = 0.094f;
    // left: the drive mode and the best so far
    const float L[8] = {0.004f, 0.050f, 0.128f, 0.030f, 0.128f, 0.176f, 0.004f, 0.156f};
    tripodScreen(p, L, alpha(accent, 0x90));
    static const char* const modes[3] = {"STRADA", "SPORT", "CORSA"};
    const int mode = r.kmh < 90.f ? 0 : r.kmh < 180.f ? 1 : 2;
    for (int i = 0; i < 3; ++i) {
        const float v = 0.074f + i * 0.024f;
        if (i == mode) p.rect(0.016f, v - 0.008f, 0.003f, 0.016f, yellow);
        p.textMid(modes[i], 0.024f, v, 0.013f, i == mode ? yellow : 0x6A707AFF, 0, F_SEMI);
    }
    Str top;
    top.add("TOP ").num(iround(r.peak));
    p.textMid(top.c(), 0.118f, 0.150f, 0.012f, 0xC8CCD4FF, 2, F_SEMI);
    // right: a g-meter, the clock and the heading
    const float Rr[8] = {0.312f, 0.030f, 0.436f, 0.050f, 0.436f, 0.156f, 0.312f, 0.176f};
    tripodScreen(p, Rr, alpha(accent, 0x90));
    const float gu = 0.348f, gv = 0.088f, gR = 0.026f;
    p.ring(gu, gv, gR - 0.001f, gR, 0xFFFFFF50);
    p.ring(gu, gv, gR * 0.5f - 0.0008f, gR * 0.5f, 0xFFFFFF28);
    p.line(gu - gR, gv, gu + gR, gv, 0.0008f, 0xFFFFFF28);
    p.line(gu, gv - gR, gu, gv + gR, 0.0008f, 0xFFFFFF28);
    const float gy = clampf(r.accelG, -1.f, 1.f);
    p.disc(gu, gv - gy * gR, 0.006f, alpha(yellow, 0x50), 16);
    p.disc(gu, gv - gy * gR, 0.0035f, yellow, 12);
    Str gs;
    gs.fix(fabsf_(r.accelG), 2).add(" G");
    p.textMid(gs.c(), 0.428f, 0.074f, 0.012f, 0xC8CCD4FF, 2, F_SEMI);
    Str hd;
    headingStr(hd, r.heading);
    p.textMid(hd.c(), 0.428f, 0.096f, 0.010f, 0x8A909AFF, 2, F_SEMI);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), 0.374f, 0.146f, 0.016f, 0xE8EAEEFF, 1, F_SEMI);
    // the tachometer: yellow face, the gear in its middle, the speed below
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.09f, 0x00000090);
    metalRing(p, cu, cv, R * 0.99f, R * 1.07f, 0x0E0F11FF, 0x5C6068FF);
    p.disc(cu, cv, R, 0xC99A00FF);
    p.disc(cu, cv, R * 0.965f, yellow);
    GaugeStyle g = {-130.f * kDeg, 130.f * kDeg, 0, 0, ink, alpha(ink, 0xC0), ink, accent, 0, accent, ink, F_BLACK_IT,
                    N_TAPER, 0.71f, 0.17f, 0.95f, 0.82f, 0.88f, 0.035f, 0.016f, 0.93f, 0.07f, 0.f, 0.f};
    float ang;
    if (r.hasRpm) {
        const float top = r.rpmMax / 1000.f;
        ang = gauge(p, cu, cv, R, r.rpmG / 1000.f, top, 1.f, 1.f, 2, r.redline / 1000.f, nullptr, g, false);
    } else {
        const float step = niceStep(r.dialMax, 8);
        ang = gauge(p, cu, cv, R, r.spdG, niceTop(r.dialMax, step), step, 1.f, 2, -1.f, nullptr, g, false);
    }
    // a pointer from the hub's edge to the scale
    for (int pass = 0; pass < 2; ++pass) {
        float q[6];
        const float o = pass ? 0.f : 0.003f;
        along(cu + o, cv + o * 1.4f, ang, R * 0.93f, 0, q + 0, q + 1);
        along(cu + o, cv + o * 1.4f, ang, R * 0.36f, R * 0.045f, q + 2, q + 3);
        along(cu + o, cv + o * 1.4f, ang, R * 0.36f, -R * 0.045f, q + 4, q + 5);
        p.poly(q, 3, pass ? accent : 0x00000060);
    }
    p.disc(cu, cv, R * 0.34f, flash ? accent : 0x141414FF, 32);
    p.disc(cu, cv, R * 0.30f, 0x0A0A0AFF, 32);
    Str gr;
    gearStr(gr, r);
    p.textMid(gr.c(), cu, cv, R * 0.42f, flash ? 0xFFFFFFFF : yellow, 1, F_BLACK_IT);
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv + R * 0.56f, R * 0.25f, ink, 1, F_BLACK_IT);
    p.textMid(r.UNIT, cu, cv + R * 0.76f, R * 0.09f, ink, 1, F_SEMI);
    if (!r.hasRpm) p.textMid(r.UNIT, cu, cv - R * 0.46f, R * 0.09f, ink, 1, F_SEMI);
    else p.textMid("RPM x1000", cu, cv - R * 0.46f, R * 0.08f, ink, 1, F_SEMI);
    engineLamp(p, r, 0.066f, 0.164f, 0.010f);
    nameTag(p, r, cu, -0.012f, 0.017f, 0xF2F2F2FF, 1, F_SEMI);
}

// ---- Thrax: one big brushed-aluminium dial to 500, slim screens either side --------------------------------------
void drawSuperChiron(const Readout& r, const Pen& p) {
    const uint32_t accent = accentOr(r, 0x2F7BFFFF), ink = 0x15171BFF;
    const bool flash = r.shift && blink(r, 8.f);
    const float cu = 0.21f, cv = 0.118f, R = 0.104f;
    // the side screens: dark glass arcs hugging the dial
    const float r0 = R * 1.15f, r1 = R * 1.36f;
    const float la0 = -145.f * kDeg, la1 = -35.f * kDeg, ra0 = 35.f * kDeg, ra1 = 145.f * kDeg;
    p.band(cu + 0.003f, cv + 0.005f, r0, r1, la0, la1, 0x00000070);
    p.band(cu + 0.003f, cv + 0.005f, r0, r1, ra0, ra1, 0x00000070);
    p.band(cu, cv, r0, r1, la0, la1, 0x0A0C10EC);
    p.band(cu, cv, r0, r1, ra0, ra1, 0x0A0C10EC);
    p.band(cu, cv, r1 - 0.0012f, r1, la0, la1, alpha(accent, 0x90));
    p.band(cu, cv, r1 - 0.0012f, r1, ra0, ra1, alpha(accent, 0x90));
    // left: the revs, filling upward
    const float red = redFrac(r);
    Zones z = {red * 0.8f, red, 0xE8F0FFFF, accent, 0xFF3040FF, 0xFFFFFF16, 0xFF304038};
    if (flash) z.c0 = z.c1 = z.c2 = 0xFF3040FF;
    arcSegs(p, cu, cv, r0 + 0.006f, r1 - 0.006f, la0 + 0.03f, la1 - 0.03f, 26, revOrSpeed(r), 0.3f, z);
    p.textMid(r.hasRpm ? "RPM" : r.UNIT, Pen::pu(cu, (r0 + r1) / 2, la1 + 0.08f) + 0.010f, Pen::pv(cv, (r0 + r1) / 2, la1 + 0.08f) - 0.010f, 0.011f, 0xA8B0BEFF, 1, F_SEMI);
    if (r.hasRpm) {
        Str rv;
        rpmStr(rv, r);
        p.textMid(rv.c(), Pen::pu(cu, (r0 + r1) / 2, la0 - 0.10f) + 0.004f, Pen::pv(cv, (r0 + r1) / 2, la0 - 0.10f) + 0.006f, 0.013f, 0xFFFFFFFF, 1, F_SEMI);
    }
    // right: how hard it's pulling (or braking), filling upward
    const float g = clampf(fabsf_(r.accelG), 0.f, 1.2f) / 1.2f;
    const uint32_t gc = r.accelG >= 0 ? accent : 0xFFA030FF;
    const float mid = (r0 + r1) / 2;
    p.band(cu, cv, r0 + 0.006f, r1 - 0.006f, ra0 + 0.03f, ra1 - 0.03f, 0xFFFFFF12);
    if (g > 0.01f) p.band(cu, cv, r0 + 0.006f, r1 - 0.006f, ra1 - 0.03f - (ra1 - ra0 - 0.06f) * g, ra1 - 0.03f, gc);
    p.textMid(r.accelG >= 0 ? "POWER" : "BRAKE", Pen::pu(cu, mid, ra0 - 0.08f) - 0.010f, Pen::pv(cv, mid, ra0 - 0.08f) - 0.010f, 0.011f, 0xA8B0BEFF, 1, F_SEMI);
    Str gs;
    gs.fix(fabsf_(r.accelG), 2).add(" G");
    p.textMid(gs.c(), Pen::pu(cu, mid, ra1 + 0.10f) - 0.004f, Pen::pv(cv, mid, ra1 + 0.10f) + 0.006f, 0.013f, 0xFFFFFFFF, 1, F_SEMI);
    // the dial
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.10f, 0x00000090);
    metalRing(p, cu, cv, R * 0.99f, R * 1.09f, 0x2A2D33FF, 0xF0F3F7FF, 36);
    const int br = texture(T_BRUSHED_DISC);
    if (br >= 0) p.image(br, cu - R, cv - R, 2 * R, 2 * R);
    else p.disc(cu, cv, R, 0xB9BEC6FF);
    GaugeStyle gs2 = {-135.f * kDeg, 135.f * kDeg, 0, 0, ink, alpha(ink, 0xB0), ink, accent, 0x15171BFF, 0, ink, F_SEMI,
                      N_SWORD, 0.72f, 0.115f, 0.96f, 0.84f, 0.90f, 0.022f, 0.010f, 0.94f, 0.06f, 0.18f, 0.11f};
    const float step = niceStep(r.dialMax, 10), top = niceTop(r.dialMax, step);
    gauge(p, cu, cv, R, r.spdG, top, step, 1.f, 5, -1.f, nullptr, gs2, false);
    // the readouts on the face, then the needle over them
    Str sp;
    speedStr(sp, r);
    p.rrect(cu - 0.034f, cv + R * 0.34f, 0.068f, 0.027f, 0.005f, 0x0B0C0EF0);
    p.textMid(sp.c(), cu, cv + R * 0.34f + 0.0135f, 0.021f, 0xFFFFFFFF, 1, F_SEMI);
    p.textMid(r.unit, cu, cv + R * 0.68f, 0.010f, 0x30343AFF, 1, F_SEMI);
    p.rrect(cu - 0.013f, cv - R * 0.50f - 0.013f, 0.026f, 0.026f, 0.004f, flash ? 0xFF3040FF : 0x0B0C0EF0);
    Str gr;
    gearStr(gr, r);
    p.textMid(gr.c(), cu, cv - R * 0.50f, 0.019f, flash ? 0xFFFFFFFF : accent, 1, F_SEMI);
    const float a = -135.f * kDeg + 270.f * kDeg * clampf(r.spdG / top, 0.f, 1.02f);
    needle(p, cu, cv, a, R * 0.94f, R * 0.06f, R * 0.18f, accent, N_SWORD);
    p.disc(cu, cv, R * 0.11f, 0x15171BFF, 24);
    p.disc(cu, cv, R * 0.05f, accent, 16);
    glare(p, cu, cv, R, 0xFFFFFF18);
    engineLamp(p, r, cu, cv + R * 0.86f, 0.010f);
    nameTag(p, r, cu, -0.010f, 0.017f, 0xF0F3F7FF, 1, F_SEMI);
}

// ---- Vitello: arcs floating in the air, thin type ------------------------------------------------------------------
void drawSuperPulse(const Readout& r, const Pen& p) {
    const uint32_t accent = accentOr(r, 0xB45CFFFF), accent2 = 0xFF5CE1FF;
    const float cu = 0.13f, cv = 0.13f, a0 = -140.f * kDeg, a1 = 140.f * kDeg;
    p.disc(cu, cv, 0.128f, 0x0000005C);
    p.ring(cu, cv, 0.1268f, 0.128f, 0xFFFFFF22);
    // outer: the speed, violet into pink, a glowing head
    const float f = sat(speedFrac(r));
    p.band(cu, cv, 0.110f, 0.118f, a0, a1, 0xFFFFFF10);
    const int pieces = 18;
    for (int i = 0; i < pieces && f > 0; ++i) {
        const float b0 = a0 + (a1 - a0) * f * i / pieces, b1 = a0 + (a1 - a0) * f * (i + 1) / pieces + 0.004f;
        p.band(cu, cv, 0.110f, 0.118f, b0, b1, mix(accent, accent2, f * (i + 1) / pieces));
    }
    const float ah = a0 + (a1 - a0) * f;
    p.disc(Pen::pu(cu, 0.114f, ah), Pen::pv(cv, 0.114f, ah), 0.011f, alpha(accent2, 0x40), 20);
    p.disc(Pen::pu(cu, 0.114f, ah), Pen::pv(cv, 0.114f, ah), 0.0055f, 0xFFFFFFFF, 14);
    const float step = niceStep(r.dialMax, 9);
    for (float v = 0; v <= r.dialMax + 0.01f; v += step) {
        const float a = a0 + (a1 - a0) * v / r.dialMax;
        p.disc(Pen::pu(cu, 0.1235f, a), Pen::pv(cv, 0.1235f, a), 0.0011f, 0xFFFFFF90, 8);
    }
    // middle: the revs
    arcBar(p, cu, cv, 0.097f, 0.101f, a0, a1, rpmFrac(r), 0xFFFFFF10, 0xFFFFFFD8, redFrac(r), 0xFF3B5CFF, 0xFF3B5C38);
    // inner: pulling (clockwise) or braking (the other way), from the top
    const float g = clampf(r.accelG, -1.f, 1.f);
    p.band(cu, cv, 0.0865f, 0.0895f, a0, a1, 0xFFFFFF0C);
    if (g > 0.01f) p.band(cu, cv, 0.0865f, 0.0895f, 0, a1 * g, 0x5CE1FFFF);
    else if (g < -0.01f) p.band(cu, cv, 0.0865f, 0.0895f, a0 * -g, 0, 0xFFB05CFF);
    p.rect(cu - 0.0006f, cv - 0.092f, 0.0012f, 0.008f, 0xFFFFFF70);
    // the middle
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv + 0.004f, 0.074f, 0xFFFFFFFF, 1, F_THIN);
    p.textMid(r.unit, cu, cv + 0.046f, 0.014f, alpha(accent2, 0xE0), 1, F_THIN);
    if (r.hasRpm) {
        Str rv;
        rpmStr(rv, r);
        rv.add(" rpm");
        p.textMid(rv.c(), cu, cv + 0.064f, 0.011f, 0xB8BCC8FF, 1, F_THIN);
    }
    p.outline(cu - 0.017f, cv - 0.071f, 0.034f, 0.024f, 0.012f, 0.0012f, r.shift && blink(r, 8.f) ? 0xFF3B5CFF : accent);
    Str gr;
    gearStr(gr, r);
    p.textMid(gr.c(), cu, cv - 0.059f, 0.017f, 0xFFFFFFFF, 1, F_UI);
    engineLamp(p, r, cu, cv - 0.084f, 0.010f);
    nameTag(p, r, cu, cv + 0.112f, 0.013f, 0xE6E0F0FF, 1, F_THIN, false);
}

// ---- SFB 1000: a race TFT in the bike's three colours: rev arc, lean angle, best speed -----------------------------
void drawSFB(const Readout& r, const Pen& p) {
    const float w = 0.32f, h = 0.17f;
    const uint32_t sky = 0x4FC3F7FF, navy = 0x283593FF, red = 0xE53935FF;
    const uint32_t accent = accentOr(r, sky);
    const bool flash = r.shift && blink(r, 8.f);
    p.rrect(0.004f, 0.006f, w, h, 0.016f, 0x00000080);
    p.grad(0, 0, w, h, 0x0C0E14F4, 0x040507F4, false, 0.016f);
    // the livery: three stripes across the top-left corner
    p.clip(0, 0, w, h);
    const uint32_t cols[3] = {sky, navy, red};
    for (int k = 0; k < 3; ++k) {
        const float x0 = 0.050f + k * 0.017f;
        p.quad(x0, 0, x0 + 0.013f, 0, x0 + 0.013f - 0.075f, 0.075f, x0 - 0.075f, 0.075f, cols[k]);
    }
    p.unclip();
    p.outline(0, 0, w, h, 0.016f, 0.0015f, 0xFFFFFF22);
    // the rev arc, sweeping over the top
    const float acu = 0.165f, acv = 0.300f, b0 = -33.f * kDeg, b1 = 33.f * kDeg;
    const float rf = redFrac(r);
    Zones z = {rf * 0.75f, rf, 0xFFFFFFFF, accent, red, 0xFFFFFF16, 0xE5393540};
    if (flash) z.c0 = z.c1 = z.c2 = red;
    arcSegs(p, acu, acv, 0.250f, 0.272f, b0, b1, 40, revOrSpeed(r), 0.30f, z);
    if (r.hasRpm) {
        const int top = iround(r.rpmMax / 1000.f), every = top > 12 ? 2 : 1;
        for (int k = 0; k <= top; k += every) {
            const float a = b0 + (b1 - b0) * k / top;
            Str n;
            n.num(k);
            p.textMid(n.c(), Pen::pu(acu, 0.237f, a), Pen::pv(acv, 0.237f, a), 0.010f,
                      k * 1000.f >= r.redline ? 0xFF6A5AFF : 0x8C93A0FF, 1, F_SEMI);
        }
    }
    // speed and gear
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), 0.196f, 0.106f, 0.070f, 0xFFFFFFFF, 2, F_BLACK_IT);
    p.textMid(r.unit, 0.200f, 0.124f, 0.012f, accent, 0, F_SEMI);
    p.rrect(0.258f, 0.099f, 0.046f, 0.043f, 0.007f, flash ? red : 0x12151CFF);
    p.outline(0.258f, 0.099f, 0.046f, 0.043f, 0.007f, 0.0016f, flash ? red : accent);
    Str gr;
    gearStr(gr, r);
    p.textMid(gr.c(), 0.281f, 0.1205f, 0.040f, 0xFFFFFFFF, 1, F_BLACK_IT);
    // RACE mode, best speed
    p.rrect(0.014f, 0.112f, 0.040f, 0.017f, 0.004f, red);
    p.textMid("RACE", 0.034f, 0.1205f, 0.011f, 0xFFFFFFFF, 1, F_BOLD_IT);
    Str top;
    top.add("TOP ").num(iround(r.peak));
    p.textMid(top.c(), 0.014f, 0.152f, 0.012f, 0xC8CCD4FF, 0, F_SEMI);
    // lean angle: where it is now, and the furthest each way
    const float lu = 0.122f, lw = 0.110f, lv = 0.152f;
    p.rect(lu, lv - 0.001f, lw, 0.002f, 0xFFFFFF40);
    for (int k = -2; k <= 2; ++k) p.rect(lu + lw * 0.5f + k * lw * 0.25f - 0.0006f, lv - (k ? 0.004f : 0.006f), 0.0012f, k ? 0.008f : 0.012f, 0xFFFFFF60);
    if (r.hasTilt) {
        const float half = lw * 0.5f;
        p.rect(lu + half - half * minf(r.leanL, 60.f) / 60.f - 0.0008f, lv - 0.007f, 0.0016f, 0.014f, red);
        p.rect(lu + half + half * minf(r.leanR, 60.f) / 60.f - 0.0008f, lv - 0.007f, 0.0016f, 0.014f, red);
        const float mu = lu + half + half * clampf(r.roll / 60.f, -1.f, 1.f);
        p.tri(mu, lv - 0.002f, mu - 0.005f, lv - 0.011f, mu + 0.005f, lv - 0.011f, accent);
        Str l, rr;
        deg(l.add("L ").num(iround(r.leanL)));
        deg(rr.add("R ").num(iround(r.leanR)));
        p.textMid(l.c(), lu - 0.006f, lv, 0.011f, 0xC8CCD4FF, 2, F_SEMI);
        p.textMid(rr.c(), lu + lw + 0.006f, lv, 0.011f, 0xC8CCD4FF, 0, F_SEMI);
    }
    p.textMid("LEAN", lu + lw * 0.5f, lv + 0.010f, 0.008f, 0x6A707AFF, 1, F_SEMI);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), w - 0.014f, 0.152f, 0.012f, 0xC8CCD4FF, 2, F_SEMI);
    engineLamp(p, r, 0.066f, 0.1205f, 0.009f);
    nameTag(p, r, 0.0f, -0.014f, 0.017f, 0xF2F4F8FF, 0, F_BOLD_IT);
}

// ---- Alvino V1: Principe's race screen: a round rev counter with the gear in it, set in carbon, the tricolore ------
// The pod on the left holds the rev counter, the gear in its middle and a fan for the lean under it; the panel on the
// right has the riding mode, the tricolore and a stopwatch, the speed beside a g bar, the rider aids (each lit when it
// would be at work: traction control, wheelie control, ABS, and the quickshifter on an upshift), the best speed and
// the trip.
// A pod and a panel as one outline: a circle of radius R round (cu, cv) and, from its middle to RIGHT, a panel from
// T to B with its top right corner cut C1 across and its bottom right corner C2, moved by (du, dv). 53 points.
int podPanel(float* out, float cu, float cv, float R, float t, float b, float right, float c1, float c2, float du = 0,
             float dv = 0) {
    int n = 0;
    auto put = [&](float u, float v) { out[2 * n] = u + du, out[2 * n + 1] = v + dv, ++n; };
    const float aT = acosf_(clampf((cv - t) / R, -1.f, 1.f)), aB = acosf_(clampf((cv - b) / R, -1.f, 1.f));
    const int steps = 48;
    for (int i = 0; i <= steps; ++i) {  // round the outside of the pod, from the panel's bottom edge to its top edge
        const float a = aB + (kTwoPi + aT - aB) * i / steps;
        put(Pen::pu(cu, R, a), Pen::pv(cv, R, a));
    }
    put(right - c1, t);
    put(right, t + c1 * 0.6f);
    put(right, b - c2);
    put(right - c2, b);
    return n;
}
void drawAlvino(const Readout& r, const Pen& p) {
    const float w = 0.36f, cu = 0.088f, cv = 0.090f;     // the box; the pod's middle
    const float Rh = 0.086f, top = 0.016f, bot = 0.166f;  // the carbon: the pod, the panel's top and bottom
    const float Rg = 0.077f, gTop = 0.025f, gBot = 0.157f, gRight = w - 0.009f;  // the glass in it
    const EraLook& e = eraOf(r);
    const bool modern = r.era == MODERN;
    const uint32_t accent = accentOr(r, modern ? 0xE2231AFF : e.accent);
    const uint32_t ink = modern ? 0xFFFFFFFF : e.lit, soft = modern ? 0xC4C9D2FF : mix(e.lit, e.dim, 0.35f);
    const uint32_t dim = modern ? 0x7C838DFF : e.dim, amber = 0xFFB000FF, green = 0x2BD46AFF;
    const bool flash = r.shift && blink(r, 8.f);

    // the housing: carbon, the pod and the panel in one piece, a shadow under it
    float q[128];
    int n = podPanel(q, cu, cv, Rh, top, bot, w, 0.034f, 0.010f, 0.004f, 0.006f);
    p.poly(q, n, 0x00000080);
    n = podPanel(q, cu, cv, Rh, top, bot, w, 0.034f, 0.010f);
    p.poly(q, n, 0x111216F8);
    const int cfd = texture(T_CARBON_DISC), cf = texture(T_CARBON);
    const float d0u = cu - Rh, d0v = cv - Rh, dd = 2.f * Rh;
    p.clip(d0u, d0v, cu - d0u, dd);  // the pod's round half, then its rims above and below the panel
    p.image(cfd, d0u, d0v, dd, dd, 0.62f);
    p.unclip();
    p.clip(cu, d0v, Rh, top - d0v);
    p.image(cfd, d0u, d0v, dd, dd, 0.62f);
    p.unclip();
    p.clip(cu, bot, Rh, d0v + dd - bot);
    p.image(cfd, d0u, d0v, dd, dd, 0.62f);
    p.unclip();
    tile(p, cf, cu, top, w - cu - 0.034f, bot - top, 0, 0, 0.06f, 0.62f);
    tile(p, cf, w - 0.034f, top + 0.0204f, 0.034f, bot - top - 0.0304f, 0, 0, 0.06f, 0.62f);
    // a red line along the top: round the pod, along the panel, down the cut corner
    const float aT = acosf_((cv - top) / Rh), rl = Rh - 0.0014f, lv = cv - rl * cosf_(aT);
    const uint32_t line = alpha(accent, 0xE0);
    p.band(cu, cv, Rh - 0.0022f, Rh - 0.0006f, -128.f * kDeg, aT, line);
    p.line(Pen::pu(cu, rl, aT), lv, w - 0.0345f, lv, 0.0016f, line);
    p.line(w - 0.0345f, lv, w - 0.0008f, lv + 0.0204f, 0.0016f, line);
    // the glass
    n = podPanel(q, cu, cv, Rg, gTop, gBot, gRight, 0.026f, 0.006f);
    p.poly(q, n, 0x050608F6);
    p.grad(cu, gTop, gRight - cu - 0.026f, 0.030f, 0xFFFFFF0C, 0xFFFFFF00);
    glare(p, cu, cv, Rg, 0xFFFFFF0A);

    // the rev counter: 44 segments over three quarters of a turn, the thousands inside them
    const float a0 = -135.f * kDeg, a1 = 135.f * kDeg;
    const float rf = redFrac(r);
    Zones z = {rf * 0.82f, rf, ink, amber, accent, 0xFFFFFF14, alpha(accent, 0x50)};
    if (flash) z.c0 = z.c1 = z.c2 = accent;
    p.band(cu, cv, 0.0566f, 0.0576f, a0, a1, 0xFFFFFF20);
    arcSegs(p, cu, cv, 0.0600f, 0.0716f, a0, a1, 44, revOrSpeed(r), 0.26f, z);
    if (r.hasRpm) {
        const int topK = iround(r.rpmMax / 1000.f), every = topK > 12 ? 2 : 1;
        for (int k = 0; k <= topK; k += every) {
            const float a = a0 + (a1 - a0) * k / topK;
            p.textMid(Str().num(k).c(), Pen::pu(cu, 0.0475f, a), Pen::pv(cv, 0.0475f, a), 0.0088f,
                      k * 1000.f >= r.redline ? accent : soft, 1, F_SEMI);
        }
    } else {  // no revs to read: the speed round it instead
        const float step = niceStep(r.dialMax, 6);
        for (float k = 0; k <= r.dialMax + 0.5f; k += step) {
            const float a = a0 + (a1 - a0) * k / r.dialMax;
            p.textMid(Str().num(iround(k)).c(), Pen::pu(cu, 0.0475f, a), Pen::pv(cv, 0.0475f, a), 0.0080f, soft, 1, F_SEMI);
        }
    }
    // the gear, in a ring
    const float gv = cv - 0.008f;
    p.ring(cu, gv, 0.0290f, 0.0305f, flash ? accent : alpha(accent, 0x90));
    Str g;
    gearStr(g, r);
    p.textMid(g.c(), cu, gv, 0.046f, flash ? accent : ink, 1, F_BLACK_IT);
    // the lean fan under it: 60 degrees each way, the furthest each way in red, a marker for now
    const float fu = cu, fv = 0.158f, fr = 0.027f;
    p.band(fu, fv, fr - 0.0032f, fr, -60.f * kDeg, 60.f * kDeg, 0xFFFFFF26);
    for (int k = -2; k <= 2; ++k) p.radial(fu, fv, fr - (k ? 0.0045f : 0.006f), fr, k * 30.f * kDeg, 0.0012f, k ? 0x8C93A0FF : soft);
    if (r.hasTilt) {
        p.radial(fu, fv, fr - 0.006f, fr + 0.002f, -minf(r.leanL, 60.f) * kDeg, 0.0018f, accent);
        p.radial(fu, fv, fr - 0.006f, fr + 0.002f, minf(r.leanR, 60.f) * kDeg, 0.0018f, accent);
        const float la = clampf(r.roll, -60.f, 60.f) * kDeg;
        float tu, tv, lu, lv2, ru, rv;
        along(fu, fv, la, fr + 0.0005f, 0, &tu, &tv);
        along(fu, fv, la, fr + 0.0070f, -0.0040f, &lu, &lv2);
        along(fu, fv, la, fr + 0.0070f, 0.0040f, &ru, &rv);
        p.tri(tu, tv, lu, lv2, ru, rv, ink);
        Str now, L, R;
        deg(now.num(iround(fabsf_(r.roll))));
        deg(L.num(iround(r.leanL)));
        deg(R.num(iround(r.leanR)));
        p.textMid(now.c(), fu, fv - 0.0085f, 0.0100f, ink, 1, F_SEMI);
        p.textMid(L.c(), fu - fr - 0.003f, fv - 0.010f, 0.0080f, dim, 2, F_SEMI);
        p.textMid(R.c(), fu + fr + 0.003f, fv - 0.010f, 0.0080f, dim, 0, F_SEMI);
    } else {
        p.textMid("LEAN", fu, fv - 0.0085f, 0.0075f, dim, 1, F_SEMI);
    }

    // the panel: the riding mode, the tricolore, the stopwatch
    const float L0 = 0.182f;
    p.rrect(L0, 0.031f, 0.046f, 0.017f, 0.004f, accent);
    p.textMid("CORSA", L0 + 0.023f, 0.0395f, 0.0095f, 0xFFFFFFFF, 1, F_BOLD_IT);
    const uint32_t tricolore[3] = {0x009246FF, 0xF4F5F0FF, 0xCE2B37FF};
    for (int k = 0; k < 3; ++k) {
        const float x0 = 0.235f + k * 0.0085f;
        p.quad(x0 + 0.004f, 0.031f, x0 + 0.0105f, 0.031f, x0 + 0.0065f, 0.048f, x0, 0.048f, tricolore[k]);
    }
    Str crono;
    elapsedStr(crono, r.inside);
    p.textMid("CRONO", 0.268f, 0.0400f, 0.0075f, dim, 0, F_SEMI);
    p.textMid(crono.c(), 0.335f, 0.0400f, 0.0125f, ink, 2, F_SEMI);
    // the speed, and beside it a bar for the pull: speeding up (green, up) or braking (red, down)
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), 0.343f, 0.083f, 0.064f, ink, 2, F_BLACK_IT);
    p.textMid(r.UNIT, 0.343f, 0.1115f, 0.0105f, accent, 2, F_SEMI);
    const float gu = 0.183f, gt = 0.058f, gh = 0.048f, gm = gt + gh * 0.5f;
    p.rect(gu, gt, 0.0055f, gh, 0xFFFFFF14);
    p.rect(gu - 0.002f, gm - 0.0006f, 0.0095f, 0.0012f, soft);
    const float pull = clampf(r.accelG, -1.2f, 1.2f) / 1.2f * gh * 0.5f;
    if (pull > 0.0005f) p.rect(gu, gm - pull, 0.0055f, pull, green);
    else if (pull < -0.0005f) p.rect(gu, gm, 0.0055f, -pull, accent);
    p.textMid("G", gu + 0.00275f, 0.1135f, 0.0075f, dim, 1, F_SEMI);
    // the rider aids, lit when they would be at work
    static int s_gear = 0;
    static double s_upshift = -10;
    if (r.hasRpm) {
        if (r.gear > s_gear && s_gear > 0) s_upshift = r.now;
        s_gear = r.gear;
    }
    const char* const aid[4] = {"TC", "WC", "ABS", "QS"};
    const bool on[4] = {r.accelG > 0.40f && r.kmh > 8.f, r.hasTilt && r.pitch > 5.f && r.kmh > 15.f,
                        r.accelG < -0.60f && r.kmh > 8.f, r.now - s_upshift < 0.35};
    for (int k = 0; k < 4; ++k) {
        const float x0 = L0 + k * 0.0415f, cy = 0.128f;
        const uint32_t lit = k == 3 ? green : amber;
        if (on[k]) p.rrect(x0, cy - 0.008f, 0.036f, 0.016f, 0.003f, lit);
        else p.outline(x0, cy - 0.008f, 0.036f, 0.016f, 0.003f, 0.0011f, 0xFFFFFF30);
        p.textMid(aid[k], x0 + 0.018f, cy, 0.0090f, on[k] ? 0x0A0A0AFF : dim, 1, F_SEMI);
    }
    // the bottom line: the best speed, the engine's warning, the trip
    p.textMid("TOP", L0, 0.1475f, 0.0075f, dim, 0, F_SEMI);
    p.textMid(Str().num(iround(r.peak)).c(), L0 + 0.020f, 0.1475f, 0.0115f, ink, 0, F_SEMI);
    engineLamp(p, r, 0.243f, 0.1475f, 0.0085f);
    Str trip;
    tripStr(trip, r);
    p.textMid("TRIP", 0.264f, 0.1475f, 0.0075f, dim, 0, F_SEMI);
    p.textMid(trip.c(), 0.343f, 0.1475f, 0.0115f, ink, 2, F_SEMI);
    nameTag(p, r, 0.004f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_BOLD_IT);
}
