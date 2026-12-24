// Speedometer: water, air and rail: speedboat, yacht, jet ski, small boat, helicopter, prop plane, jet, fighter, train.
// Part of speedometer.cpp.

// ---- Shared: an instrument's round case, a fixed aircraft symbol, a bank scale -----------------------------------
void instrumentCase(const Pen& p, float cu, float cv, float R, uint32_t bezel, uint32_t trim = 0) {
    p.disc(cu + R * 0.04f, cv + R * 0.06f, R * 1.10f, 0x00000080);
    p.disc(cu, cv, R * 1.10f, bezel);
    p.ring(cu, cv, R * 1.06f, R * 1.10f, trim ? trim : lighten(bezel, 0.18f));
}
void planeSymbol(const Pen& p, float cu, float cv, float s, uint32_t c) {
    const float t = s * 0.11f;
    p.line(cu - s, cv, cu - s * 0.38f, cv, t * 1.2f, 0x000000A0);
    p.line(cu + s * 0.38f, cv, cu + s, cv, t * 1.2f, 0x000000A0);
    p.line(cu - s, cv, cu - s * 0.38f, cv, t, c);
    p.line(cu + s * 0.38f, cv, cu + s, cv, t, c);
    p.line(cu - s * 0.38f, cv, cu, cv + s * 0.24f, t * 0.9f, c);
    p.line(cu, cv + s * 0.24f, cu + s * 0.38f, cv, t * 0.9f, c);
    p.disc(cu, cv, t * 0.7f, c, 10);
}
// Marks round the top of an attitude ball at 10, 20, 30, 45 and 60 degrees, and a pointer that turns with the roll.
void bankScale(const Pen& p, float cu, float cv, float R, float roll, uint32_t c, bool bottom = false, int most = 60) {
    static const int marks[11] = {-60, -45, -30, -20, -10, 0, 10, 20, 30, 45, 60};
    const float base = bottom ? kPi : 0.f;
    for (int i = 0; i < 11; ++i) {
        const int m = marks[i];
        if (m > most || m < -most) continue;
        const bool big = m % 30 == 0;
        p.radial(cu, cv, R * (big ? 0.86f : 0.90f), R, base + m * kDeg, R * (big ? 0.030f : 0.020f), c);
    }
    const float a = base - clampf(roll, -70.f, 70.f) * kDeg;
    float q[6];
    along(cu, cv, a, R * 0.84f, 0, q + 0, q + 1);
    along(cu, cv, a, R * 0.72f, R * 0.06f, q + 2, q + 3);
    along(cu, cv, a, R * 0.72f, -R * 0.06f, q + 4, q + 5);
    p.poly(q, 3, c);
}
// A value in a dark box with a thin frame, centred on (cu, cv).
void readoutBox(const Pen& p, const char* t, float cu, float cv, float w, float h, uint32_t ink, uint32_t frame, int font) {
    p.rect(cu - w * 0.5f, cv - h * 0.5f, w, h, 0x000000E0);
    p.outline(cu - w * 0.5f, cv - h * 0.5f, w, h, 0, 0.0012f, frame);
    p.textMid(t, cu, cv, h * 0.62f, ink, 1, font);
}
inline float pitchOf(const Readout& r) { return r.hasTilt ? r.pitch : 0.f; }
inline float rollOf(const Readout& r) { return r.hasTilt ? r.roll : 0.f; }
inline float climbMps(const Readout& r) { return r.imperial ? r.climb / 196.85f : r.climb; }
void machStr(Str& s, const Readout& r) { s.add("M ").fix(r.kmh / 1225.f, 2); }
void climbStr(Str& s, const Readout& r) {
    if (r.climb >= 0) s.add('+');
    if (r.imperial) s.num(iround(r.climb / 10.f) * 10);
    else s.fix(r.climb, 1);
}

// ---- Speedboat: a white gelcoat dash with a blue pinstripe: chrome-ringed speedometer and rev counter, trim -------
void drawSpeedboat(const Readout& r, const Pen& p) {
    const float w = 0.40f, h = 0.21f;
    const bool old = r.era == CLASSIC || r.era == RETRO;
    const uint32_t navy = 0x13285CFF, sky = accentOr(r, 0x2E8BFFFF), label = 0x3A4250FF;
    p.rrect(0.005f, 0.007f, w, h, 0.020f, 0x00000070);
    p.grad(0, 0, w, h, 0xFAFAF8FF, 0xD5D9DDFF, false, 0.020f);
    const int gel = texture(T_GELCOAT);
    if (gel >= 0) {
        p.clip(0.010f, 0.010f, w - 0.020f, h - 0.020f);
        p.image(gel, 0.010f, 0.010f, w - 0.020f, h - 0.020f, 0.5f);
        p.unclip();
    }
    p.outline(0, 0, w, h, 0.020f, 0.0015f, 0xB4BAC2FF);
    p.rect(0.014f, h - 0.030f, w - 0.028f, 0.006f, navy);
    p.rect(0.014f, h - 0.021f, w - 0.028f, 0.0025f, sky);
    // two chrome-ringed dials
    const float R = 0.064f, cv = 0.082f, cuS = 0.094f, cuT = 0.306f;
    const uint32_t ink = old ? 0xF2F2F2FF : 0x111316FF;
    GaugeStyle g = classicStyle(ink, ink, old ? 0xFF7A1AFF : 0xE0201AFF, 0x202226FF, 0xE0302AFF, old ? 0xC8CCD4FF : 0x555A62FF,
                                old ? F_COND : F_SEMI, old ? N_TAPER : N_SWORD);
    g.face = old ? 0x0E0E0FFF : 0xF7F7F5FF, g.faceEdge = old ? 0x1C1C1EFF : 0xDDDFE2FF, g.numSize = 0.17f;
    for (int k = 0; k < 2; ++k) {
        const float c = k ? cuT : cuS;
        p.disc(c + 0.003f, cv + 0.005f, R * 1.13f, 0x00000060);
        metalRing(p, c, cv, R * 0.98f, R * 1.12f, 0x6A7078FF, 0xFCFDFEFF);
    }
    speedGauge(p, cuS, cv, R, r, g, 7, 2, true, r.UNIT);
    Str kn;
    kn.num(iround(knots(r))).add(" kn");
    p.rrect(cuS - 0.019f, cv + R * 0.47f, 0.038f, 0.014f, 0.003f, old ? 0x2A1A08FF : 0x15171BFF);
    p.textMid(kn.c(), cuS, cv + R * 0.47f + 0.007f, 0.0095f, old ? 0xFFB13BFF : 0xF2F2F2FF, 1, F_SEMI);
    glare(p, cuS, cv, R);
    if (r.hasRpm) {
        tachGauge(p, cuT, cv, R, r, g, "x1000 RPM");
    } else {  // no engine reading: a compass instead
        p.disc(cuT, cv, R, g.face);
        compassCard(p, cuT, cv, R * 0.94f, r.heading, ink, ink, 0xE0201AFF, g.font, false);
        p.tri(cuT, cv - R * 0.60f, cuT - R * 0.08f, cv - R * 0.46f, cuT + R * 0.08f, cv - R * 0.46f, 0xFF7A1AFF);
    }
    glare(p, cuT, cv, R);
    // trim: how far the bow is up or down
    const float tu = w * 0.5f, tv0 = 0.030f, th = 0.072f, mid = tv0 + th * 0.5f;
    p.rrect(tu - 0.005f, tv0, 0.010f, th, 0.003f, 0x1A1C20FF);
    for (int k = -2; k <= 2; ++k) p.rect(tu - 0.009f, mid + k * th * 0.2f - 0.0005f, 0.004f, 0.001f, label);
    const float tm = mid - clampf(pitchOf(r) / 10.f, -1.f, 1.f) * th * 0.42f;
    p.tri(tu + 0.004f, tm, tu + 0.012f, tm - 0.005f, tu + 0.012f, tm + 0.005f, sky);
    p.rect(tu - 0.004f, tm - 0.001f, 0.008f, 0.002f, sky);
    p.textMid("UP", tu, tv0 - 0.008f, 0.0080f, label, 1, F_SEMI);
    p.textMid("TRIM", tu, tv0 + th + 0.010f, 0.0080f, label, 1, F_SEMI);
    // heading, the distance run, the clock
    Str hd, trip, ck;
    headingStr(hd, r.heading);
    tripStr(trip, r);
    clockStr(ck, r);
    p.textMid(hd.c(), 0.030f, 0.166f, 0.0105f, label, 0, F_SEMI);
    p.textMid(trip.c(), w * 0.5f, 0.166f, 0.0105f, label, 1, F_SEMI);
    p.textMid(ck.c(), w - 0.030f, 0.166f, 0.0115f, navy, 2, F_SEMI);
    engineLamp(p, r, w * 0.5f, 0.140f, 0.009f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Yacht: a chart plotter in a teak surround: a heading-up compass rose, speed over ground in knots, course -----
void drawYacht(const Readout& r, const Pen& p) {
    const float w = 0.38f, h = 0.22f;
    p.rrect(0.005f, 0.007f, w, h, 0.014f, 0x00000080);
    const int teak = texture(T_TEAK);
    if (teak >= 0) {
        p.clip(0, 0, w, h);
        p.image(teak, 0, 0, w, h);
        p.unclip();
    } else {
        p.rrect(0, 0, w, h, 0.014f, 0x8A5A2EFF);
    }
    p.outline(0, 0, w, h, 0, 0.002f, 0x3A2210FF);
    const float su = 0.016f, sv = 0.016f, sw = w - 0.032f, sh = h - 0.032f;
    p.rrect(su - 0.003f, sv - 0.003f, sw + 0.006f, sh + 0.006f, 0.010f, 0x0A0A0AFF);
    p.grad(su, sv, sw, sh, 0x0E2448FF, 0x07142CFF, false, 0.008f);
    const uint32_t cyan = accentOr(r, 0x5FD7FFFF), text = 0xE8F2FFFF, dim = 0x7F9CC4FF;
    // the rose, turning so that ahead is up
    const float cu = su + 0.086f, cv = sv + sh * 0.5f, R = 0.072f;
    p.disc(cu, cv, R, 0x0A1A36FF);
    p.ring(cu, cv, R * 0.98f, R, alpha(cyan, 0x90));
    compassCard(p, cu, cv, R * 0.95f, r.heading, alpha(text, 0xB0), text, 0xFF5A4AFF, F_SEMI);
    p.tri(cu, cv - R + 0.006f, cu - 0.005f, cv - R - 0.004f, cu + 0.005f, cv - R - 0.004f, 0xFFB020FF);
    // the course over the ground, from the boat outward
    if (r.kmh > 2.f) {
        const float a = wrap180(r.course - r.heading) * kDeg;
        for (int i = 0; i < 4; ++i)
            p.radial(cu, cv, R * (0.18f + i * 0.14f), R * (0.25f + i * 0.14f), a, 0.0016f, cyan);
    }
    const float hull[10] = {cu, cv - 0.017f, cu + 0.008f, cv - 0.004f, cu + 0.007f, cv + 0.013f, cu - 0.007f, cv + 0.013f,
                            cu - 0.008f, cv - 0.004f};
    p.poly(hull, 5, 0xF2F6FAFF);
    // the numbers: speed over ground, course, heading, distance, time
    const float du = cu + R + 0.018f, dr = su + sw - 0.010f;
    p.textMid("SOG", du, sv + 0.016f, 0.0095f, dim, 0, F_SEMI);
    Str kn, sp;
    kn.fix(knots(r), knots(r) < 100.f ? 1 : 0);
    p.textMid(kn.c(), dr - 0.020f, sv + 0.040f, 0.040f, text, 2, F_SEMI);
    p.textMid("kn", dr, sv + 0.048f, 0.011f, cyan, 2, F_SEMI);
    speedStr(sp, r);
    sp.add(' ').add(r.unit);
    p.textMid(sp.c(), dr, sv + 0.070f, 0.0105f, dim, 2, F_SEMI);
    Str cog, hdg, run, ck;
    deg(cog.num(iround(wrap360(r.course)) % 360, 3, '0'));
    deg(hdg.num(iround(r.heading) % 360, 3, '0'));
    run.fix(r.imperial ? r.trip * 1.609344f / 1.852f : r.trip / 1.852f, 1).add(" nm");
    clockStr(ck, r);
    const char* labels[4] = {"COG", "HDG", "LOG", "TIME"};
    const char* values[4] = {r.kmh > 2.f ? cog.c() : "---", hdg.c(), run.c(), ck.c()};
    for (int i = 0; i < 4; ++i) {
        const float v = sv + 0.094f + i * 0.022f;
        p.rect(du, v - 0.011f, dr - du, 0.0008f, 0xFFFFFF18);
        p.textMid(labels[i], du, v, 0.0095f, dim, 0, F_SEMI);
        p.textMid(values[i], dr, v, 0.012f, text, 2, F_SEMI);
    }
    engineLamp(p, r, cu, cv + R * 0.55f, 0.008f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Jet ski: a slanted neon screen: a rising rev bar, slanted digits, forward / neutral / reverse ----------------
void drawJetski(const Readout& r, const Pen& p) {
    const float w = 0.24f, h = 0.14f, k = 0.030f;
    const uint32_t mag = accentOr(r, 0xFF2EC8FFu), cyan = 0x2EF2FFFF;
    const float body[8] = {k, 0, w, 0, w - k, h, 0, h};
    float shadow[8];
    for (int i = 0; i < 4; ++i) shadow[2 * i] = body[2 * i] + 0.004f, shadow[2 * i + 1] = body[2 * i + 1] + 0.006f;
    p.poly(shadow, 4, 0x00000080);
    p.poly(body, 4, 0x0A0A14F2);
    for (int i = 0; i < 4; ++i) {
        const int j = (i + 1) % 4;
        p.line(body[2 * i], body[2 * i + 1], body[2 * j], body[2 * j + 1], 0.0050f, alpha(mag, 0x40));
        p.line(body[2 * i], body[2 * i + 1], body[2 * j], body[2 * j + 1], 0.0018f, mag);
    }
    // the rev bar, rising to the right
    Zones z = {redFrac(r) * 0.75f, redFrac(r), cyan, mag, 0xFF3A5AFF, 0xFFFFFF12, 0xFF3A5A28};
    segBar(p, k + 0.006f, 0.012f, w - k - 0.026f, 0.030f, 18, revOrSpeed(r), z, 0.32f, 0.005f, true);
    // the speed
    Str sp;
    speedStr(sp, r);
    sevenSeg(p, sp.c(), w - 0.040f, 0.052f, 0.050f, cyan, alpha(cyan, 0x14), 2, 0.22f);
    p.textMid(r.UNIT, w - 0.046f, 0.114f, 0.0090f, mag, 2, F_SEMI);
    // the clock, and forward / neutral / reverse
    Str ck;
    clockStr(ck, r);
    sevenSeg(p, ck.c(), 0.026f, 0.058f, 0.013f, alpha(cyan, 0xC0), 0, 0, 0.22f, 0.15f);
    const int dir = !r.hasRpm ? (r.kmh > 0.5f ? 1 : 0) : r.gear < 0 ? -1 : r.gear == 0 ? 0 : 1;
    const char* const L[3] = {"F", "N", "R"};
    for (int i = 0; i < 3; ++i) {
        const bool on = (i == 0 && dir > 0) || (i == 1 && dir == 0) || (i == 2 && dir < 0);
        const float x = 0.020f + i * 0.017f, v = 0.112f;
        if (on) p.rrect(x - 0.007f, v - 0.008f, 0.014f, 0.016f, 0.003f, mag);
        p.textMid(L[i], x, v, 0.011f, on ? 0x0A0A14FF : alpha(mag, 0x70), 1, F_BOLD_IT);
    }
    engineLamp(p, r, 0.060f, 0.090f, 0.008f);
    nameTag(p, r, k, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_BOLD_IT);
}

// ---- Small boat: a binnacle compass under a glass dome, and the speed on a brass plate --------------------------
void drawSmallBoat(const Readout& r, const Pen& p) {
    const float w = 0.22f, cu = w * 0.5f, cv = 0.090f, R = 0.074f;
    p.disc(cu + 0.004f, cv + 0.006f, R * 1.17f, 0x00000080);
    p.disc(cu, cv, R * 1.17f, 0x141518FF);
    p.ring(cu, cv, R * 1.11f, R * 1.17f, 0x34373CFF);
    p.disc(cu, cv, R, 0x0B0C0EFF);
    compassCard(p, cu, cv, R * 0.94f, r.heading, 0xE8E8E8FF, 0xF2F2F2FF, 0xFF3A2AFF, F_SEMI);
    p.disc(cu, cv, R * 0.20f, 0x0B0C0EFF);
    p.disc(cu, cv, R * 0.05f, 0x8A8F98FF, 10);
    p.rect(cu - 0.0009f, cv - R * 0.99f, 0.0018f, R * 0.34f, 0xFF7A1AFF);
    glare(p, cu, cv, R, 0xFFFFFF22);
    p.band(cu, cv, R * 0.90f, R * 0.97f, -2.5f, -1.0f, 0xFFFFFF38);
    // the brass plate
    const float pu = 0.024f, pv = 0.184f, pw = w - 0.048f, ph = 0.050f;
    p.rrect(pu + 0.003f, pv + 0.004f, pw, ph, 0.008f, 0x00000070);
    p.grad(pu, pv, pw, ph, 0xE9CD86FF, 0xA4803CFF, false, 0.008f);
    p.outline(pu, pv, pw, ph, 0.008f, 0.0012f, 0x6E5523FF);
    for (int i = 0; i < 2; ++i) screw(p, i ? pu + pw - 0.008f : pu + 0.008f, pv + ph * 0.5f, 0.0035f);
    Str sp, kn;
    speedStr(sp, r);
    kn.fix(knots(r), 1).add(" kn");
    p.textMid(sp.c(), pu + pw * 0.52f, pv + 0.020f, 0.028f, 0x3A2A10FF, 2, F_SERIF_BOLD);
    p.textMid(r.unit, pu + pw * 0.54f, pv + 0.026f, 0.0105f, 0x5A4320FF, 0, F_SERIF);
    p.textMid(kn.c(), pu + pw * 0.5f, pv + 0.041f, 0.0095f, 0x5A4320FF, 1, F_SERIF);
    nameTag(p, r, cu, -0.010f, 0.016f, 0xF2F4F8FF, 1, F_SEMI);
}

// ---- Helicopter: airspeed, attitude and radar altitude in a row; heading and climb over the attitude -------------
void drawHelicopter(const Readout& r, const Pen& p) {
    const float w = 0.46f, h = 0.19f, cv = 0.106f, R = 0.062f;
    const float cuA = 0.082f, cuH = w * 0.5f, cuR = w - 0.082f;
    const uint32_t ink = 0xF2F2F2FF, dim = 0x9AA1ABFF, amber = 0xFFB020FF;
    p.rrect(0.005f, 0.007f, w, h, 0.012f, 0x00000080);
    p.grad(0, 0, w, h, 0x26282DFF, 0x16171AFF, false, 0.012f);
    for (int i = 0; i < 4; ++i) screw(p, i % 2 ? w - 0.010f : 0.010f, i < 2 ? 0.010f : h - 0.010f, 0.0040f);
    GaugeStyle g = classicStyle(ink, ink, ink, 0x202226FF, 0xE0302AFF, dim, F_SEMI, N_TAPER);
    g.face = 0x0D0E10FF, g.numSize = 0.17f;
    // airspeed, with knots under it
    instrumentCase(p, cuA, cv, R, 0x08090AFF);
    speedGauge(p, cuA, cv, R, r, g, 8, 2, true, r.UNIT);
    Str kt;
    kt.num(iround(knots(r))).add(" KT");
    p.textMid(kt.c(), cuA, cv + R * 0.58f, 0.0095f, amber, 1, F_SEMI);
    // attitude
    instrumentCase(p, cuH, cv, R, 0x08090AFF);
    horizonDisc(p, cuH, cv, R * 0.96f, pitchOf(r), rollOf(r), 0x2F7FD0FF, 0x7A4E26FF, 0xFFFFFFFF, R / 40.f);
    bankScale(p, cuH, cv, R * 0.96f, rollOf(r), 0xFFFFFFFF);
    planeSymbol(p, cuH, cv, R * 0.55f, amber);
    // heading and climb in boxes over it
    Str hd, vs;
    deg(hd.add("HDG ").num(iround(r.heading) % 360, 3, '0'));
    climbStr(vs.add("VS "), r);
    readoutBox(p, hd.c(), cuH - 0.050f, 0.019f, 0.054f, 0.018f, ink, dim, F_SEMI);
    readoutBox(p, vs.c(), cuH + 0.050f, 0.019f, 0.054f, 0.018f, r.climb >= 0 ? ink : amber, dim, F_SEMI);
    p.textMid(r.climbUnit, cuH + 0.081f, 0.019f, 0.0080f, dim, 0, F_SEMI);
    // radar altitude: height over the ground (or the sea, if the game won't say)
    instrumentCase(p, cuR, cv, R, 0x08090AFF);
    const float agl = r.hasAgl ? r.agl : r.alt, top = r.imperial ? 2000.f : 500.f;
    gauge(p, cuR, cv, R, maxf(agl, 0.f), top, top / 5.f, r.imperial ? 100.f : 1.f, 2, -1.f, r.hasAgl ? "RAD ALT" : "ALT", g);
    Str al;
    al.num(iround(agl)).add(' ').add(r.height);
    p.textMid(al.c(), cuR, cv + R * 0.58f, 0.0095f, amber, 1, F_SEMI);
    if (r.imperial) p.textMid("x100 ft", cuR, cv - R * 0.32f, 0.0075f, dim, 1, F_SEMI);
    engineLamp(p, r, cuH, h - 0.010f, 0.008f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Prop plane: the classic six: airspeed, attitude, altimeter; turn, heading, climb ----------------------------
void drawPropPlane(const Readout& r, const Pen& p) {
    const float w = 0.36f, h = 0.24f, R = 0.047f;
    const bool old = r.era == CLASSIC || r.era == RETRO;
    const uint32_t ink = old ? 0xF0E6C8FF : 0xF2F2F2FF, dim = old ? 0xB4A880FF : 0x9AA1ABFF, amber = 0xFFB020FF;
    const uint32_t trim = old ? 0xB08A4AFF : 0;
    p.rrect(0.005f, 0.007f, w, h, 0.012f, 0x00000080);
    p.grad(0, 0, w, h, old ? 0x34363AFF : 0x1E2024FF, old ? 0x222428FF : 0x0F1012FF, false, 0.012f);
    for (int i = 0; i < 4; ++i) screw(p, i % 2 ? w - 0.010f : 0.010f, i < 2 ? 0.010f : h - 0.010f, 0.0042f);
    const float cus[3] = {0.064f, 0.180f, 0.296f}, cvs[2] = {0.066f, 0.178f};
    for (int i = 0; i < 6; ++i) instrumentCase(p, cus[i % 3], cvs[i / 3], R, 0x08090AFF, trim);
    GaugeStyle g = classicStyle(ink, ink, ink, 0x202226FF, 0xE0302AFF, dim, old ? F_COND : F_SEMI, N_TAPER);
    g.face = 0x0D0E10FF, g.numSize = 0.19f, g.numR = 0.60f;
    // 1: airspeed, with its coloured arcs
    {
        const float cu = cus[0], cv = cvs[0];
        p.disc(cu, cv, R, g.face);
        const float st = niceStep(r.dialMax, 6), top = niceTop(r.dialMax, st), a0 = -135.f * kDeg, sp = 270.f * kDeg;
        p.band(cu, cv, R * 0.92f, R * 0.97f, a0 + sp * 0.10f, a0 + sp * 0.40f, 0xF2F2F2FF);
        p.band(cu, cv, R * 0.86f, R * 0.92f, a0 + sp * 0.25f, a0 + sp * 0.70f, 0x2BC25AFF);
        p.band(cu, cv, R * 0.86f, R * 0.92f, a0 + sp * 0.70f, a0 + sp * 0.90f, 0xF2C200FF);
        p.radial(cu, cv, R * 0.80f, R * 0.97f, a0 + sp * 0.90f, R * 0.05f, 0xE0302AFF);
        GaugeStyle a = g;
        a.face = 0;
        gauge(p, cu, cv, R, r.spdG, top, st, 1.f, 2, -1.f, r.UNIT, a);
    }
    // 2: attitude
    horizonDisc(p, cus[1], cvs[0], R, pitchOf(r), rollOf(r), 0x2F7FD0FF, 0x7A4E26FF, 0xFFFFFFFF, R / 40.f);
    bankScale(p, cus[1], cvs[0], R, rollOf(r), 0xFFFFFFFF);
    planeSymbol(p, cus[1], cvs[0], R * 0.55f, amber);
    // 3: altimeter: the long hand hundreds, the short one thousands
    {
        const float cu = cus[2], cv = cvs[0], alt = maxf(r.alt, 0.f);
        p.disc(cu, cv, R, g.face);
        for (int i = 0; i < 50; ++i)
            p.radial(cu, cv, R * (i % 5 ? 0.88f : 0.80f), R * 0.96f, i * 7.2f * kDeg, R * (i % 5 ? 0.014f : 0.030f), ink);
        for (int k = 0; k < 10; ++k)
            p.textMid(Str().num(k).c(), Pen::pu(cu, R * 0.63f, k * 36.f * kDeg), Pen::pv(cv, R * 0.63f, k * 36.f * kDeg), R * 0.19f, ink, 1, g.font);
        Str al;
        al.num(iround(alt));
        p.rect(cu - R * 0.34f, cv + R * 0.22f, R * 0.68f, R * 0.22f, 0x000000FF);
        p.textMid(al.c(), cu, cv + R * 0.33f, R * 0.17f, ink, 1, F_SEMI);
        p.textMid(r.imperial ? "FT" : "M", cu, cv - R * 0.30f, R * 0.13f, dim, 1, F_SEMI);
        needle(p, cu, cv, fracf(alt / 10000.f) * kTwoPi, R * 0.50f, R * 0.14f, R * 0.10f, ink, N_TAPER);
        needle(p, cu, cv, fracf(alt / 1000.f) * kTwoPi, R * 0.86f, R * 0.08f, R * 0.14f, ink, N_TAPER);
        p.disc(cu, cv, R * 0.08f, 0x202226FF, 12);
    }
    // 4: turn and roll: a little aeroplane from behind, leaning with the roll
    {
        const float cu = cus[0], cv = cvs[1], a = rollOf(r) * kDeg;
        p.disc(cu, cv, R, g.face);
        for (int s = -1; s <= 1; s += 2) {
            p.radial(cu, cv, R * 0.72f, R * 0.92f, s * kHalfPi, R * 0.05f, ink);
            p.radial(cu, cv, R * 0.72f, R * 0.92f, s * (kHalfPi + 20.f * kDeg), R * 0.05f, ink);
        }
        p.textMid("L", cu - R * 0.62f, cv + R * 0.42f, R * 0.17f, ink, 1, g.font);
        p.textMid("R", cu + R * 0.62f, cv + R * 0.42f, R * 0.17f, ink, 1, g.font);
        float u0, v0, u1, v1;
        along(cu, cv, kHalfPi + a, -R * 0.66f, 0, &u0, &v0);
        along(cu, cv, kHalfPi + a, R * 0.66f, 0, &u1, &v1);
        p.line(u0, v0, u1, v1, R * 0.07f, ink);
        along(cu, cv, a, R * 0.26f, 0, &u1, &v1);
        p.line(cu, cv, u1, v1, R * 0.06f, ink);
        p.disc(cu, cv, R * 0.11f, ink, 14);
        p.band(cu, cv + R * 0.40f, R * 0.30f, R * 0.40f, kPi - 0.9f, kPi + 0.9f, 0xFFFFFF30);
        p.disc(cu, cv + R * 0.75f, R * 0.06f, 0x111111FF, 10);
        p.textMid("2 MIN", cu, cv - R * 0.55f, R * 0.12f, dim, 1, F_SEMI);
    }
    // 5: heading: the card turns under a fixed aeroplane
    {
        const float cu = cus[1], cv = cvs[1];
        p.disc(cu, cv, R, g.face);
        compassCard(p, cu, cv, R * 0.96f, r.heading, ink, ink, amber, g.font);
        const float plane[16] = {cu, cv - R * 0.38f, cu + R * 0.05f, cv - R * 0.10f, cu + R * 0.34f, cv + R * 0.02f,
                                 cu + R * 0.05f, cv + R * 0.06f, cu + R * 0.04f, cv + R * 0.26f, cu - R * 0.04f,
                                 cv + R * 0.26f, cu - R * 0.05f, cv + R * 0.06f, cu - R * 0.34f, cv + R * 0.02f};
        p.poly(plane, 8, amber);
        p.tri(cu, cv - R * 0.97f, cu - R * 0.07f, cv - R * 0.84f, cu + R * 0.07f, cv - R * 0.84f, amber);
    }
    // 6: climb: up over the top, down underneath
    {
        const float cu = cus[2], cv = cvs[1], m = r.climbMax;
        p.disc(cu, cv, R, g.face);
        for (int k = -8; k <= 8; ++k) {
            const float a = -kHalfPi + 170.f * kDeg * k / 8.f;
            p.radial(cu, cv, R * (k % 2 ? 0.86f : 0.78f), R * 0.96f, a, R * (k % 2 ? 0.016f : 0.030f), ink);
            if (k % 4 == 0) {
                const float val = fabsf_(float(k)) / 8.f * m;
                Str n;
                n.num(iround(r.imperial ? val / 1000.f : val));
                p.textMid(n.c(), Pen::pu(cu, R * 0.60f, a), Pen::pv(cv, R * 0.60f, a), R * 0.18f, ink, 1, g.font);
            }
        }
        p.textMid("UP", cu + R * 0.10f, cv - R * 0.30f, R * 0.13f, dim, 1, F_SEMI);
        p.textMid("DN", cu + R * 0.10f, cv + R * 0.30f, R * 0.13f, dim, 1, F_SEMI);
        p.textMid(r.imperial ? "x1000 FT/MIN" : "M/S", cu + R * 0.32f, cv, R * 0.10f, dim, 1, F_SEMI);
        const float a = -kHalfPi + 170.f * kDeg * clampf(r.climb / m, -1.f, 1.f);
        needle(p, cu, cv, a, R * 0.86f, R * 0.08f, R * 0.14f, ink, N_TAPER);
        p.disc(cu, cv, R * 0.08f, 0x202226FF, 12);
    }
    for (int i = 0; i < 6; ++i) glare(p, cus[i % 3], cvs[i / 3], R, 0xFFFFFF10);
    engineLamp(p, r, w * 0.5f, 0.122f, 0.008f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Jet: a glass primary flight display: the horizon, speed and altitude tapes, heading under it, Mach, climb -----
void drawJet(const Readout& r, const Pen& p) {
    const float w = 0.38f, h = 0.26f;
    const uint32_t white = 0xF2F4F7FF, cyan = 0x3FE0FFFF, magenta = 0xFF5AE0FF, tape = 0x3A3F48D0;
    p.rrect(0.005f, 0.007f, w, h, 0.012f, 0x00000080);
    p.rrect(0, 0, w, h, 0.012f, 0x050607F4);
    const float au = 0.080f, av = 0.022f, aw = 0.220f, ah = 0.170f, cu = au + aw * 0.5f, cv = av + ah * 0.5f;
    horizonRect(p, au, av, aw, ah, pitchOf(r), rollOf(r), 0x1C58C0FF, 0x5C9CEEFF, 0x8A5A2EFF, 0x5A3A1EFF, white, ah / 50.f, F_SEMI);
    bankScale(p, cu, cv, ah * 0.48f, rollOf(r), white);
    planeSymbol(p, cu, cv, aw * 0.26f, 0xFFD000FF);
    // speed tape on the left, altitude on the right
    const float tw = 0.060f, su = au - tw - 0.006f, alu = au + aw + 0.006f;
    p.rect(su, av, tw, ah, tape);
    const float range = maxf(r.dialMax * 0.25f, 40.f), sst = niceStep(range, 25);
    valueTape(p, su, av, tw, ah, r.spd, ah / range, sst, sst * 5.f, false, white, white, F_SEMI);
    p.rect(alu, av, tw, ah, tape);
    const float arange = r.imperial ? 1500.f : 500.f, ast = r.imperial ? 100.f : 20.f;
    valueTape(p, alu, av, tw, ah, r.alt, ah / arange, ast, ast * 5.f, true, white, white, F_SEMI);
    Str sp, al;
    speedStr(sp, r);
    al.num(iround(r.alt));
    readoutBox(p, sp.c(), su + tw * 0.5f, cv, tw, 0.024f, white, white, F_SEMI);
    readoutBox(p, al.c(), alu + tw * 0.5f, cv, tw, 0.024f, white, white, F_SEMI);
    p.textMid(r.UNIT, su + tw * 0.5f, av - 0.010f, 0.0085f, cyan, 1, F_SEMI);
    p.textMid(r.imperial ? "FT" : "M", alu + tw * 0.5f, av - 0.010f, 0.0085f, cyan, 1, F_SEMI);
    // under the tapes: Mach, climb
    Str m, vs;
    machStr(m, r);
    climbStr(vs, r);
    p.textMid(m.c(), su + tw * 0.5f, av + ah + 0.014f, 0.011f, white, 1, F_SEMI);
    p.textMid(vs.c(), alu + tw * 0.5f, av + ah + 0.014f, 0.011f, r.climb >= 0 ? white : magenta, 1, F_SEMI);
    p.textMid(r.climbUnit, alu + tw * 0.5f, av + ah + 0.030f, 0.0080f, cyan, 1, F_SEMI);
    // the heading under the horizon
    const float hv = av + ah + 0.008f, hh = 0.034f;
    p.rect(au, hv, aw, hh, tape);
    headingTape(p, au, hv, aw, hh, r.heading, aw * 0.5f / 40.f, white, white, F_SEMI);
    Str hd;
    hd.num(iround(r.heading) % 360, 3, '0');
    readoutBox(p, hd.c(), cu, hv + hh + 0.010f, 0.036f, 0.018f, white, white, F_SEMI);
    p.tri(cu, hv + 0.002f, cu - 0.004f, hv - 0.004f, cu + 0.004f, hv - 0.004f, white);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), w - 0.012f, h - 0.014f, 0.0105f, cyan, 2, F_SEMI);
    engineLamp(p, r, 0.040f, h - 0.014f, 0.009f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}

// ---- Fighter: a green head-up display: pitch ladder, the flight path marker, speed, altitude, Mach, bank ------------
void drawFighter(const Readout& r, const Pen& p) {
    const float w = 0.36f, h = 0.26f, cu = w * 0.5f, cv = 0.128f, sc = 0.0042f;  // units per degree
    const uint32_t hud = accentOr(r, 0x3CFF6AFF), hud2 = alpha(hud, 0x90);
    p.rrect(0, 0, w, h, 0.022f, 0x0012062E);
    p.outline(0, 0, w, h, 0.022f, 0.0012f, alpha(hud, 0x30));
    // the pitch ladder, every 5 degrees, turning with the roll
    const float pitch = pitchOf(r), phi = rollOf(r) * kDeg;
    const float nu = sinf_(phi), nv = cosf_(phi), du = cosf_(phi), dv = -sinf_(phi);
    p.clip(0.085f, 0.050f, w - 0.170f, 0.138f);
    const int first = int(floorf_((pitch - 20.f) / 5.f)), last = first + 9;
    for (int k = first; k <= last; ++k) {
        const float L = k * 5.f, off = (pitch - L) * sc;
        if (L < -90.f || L > 90.f) continue;
        const float mu = cu + nu * off, mv = cv + nv * off;
        const float half = k == 0 ? 0.080f : 0.042f, gap = k == 0 ? 0.014f : 0.016f;
        for (int s = -1; s <= 1; s += 2) {
            const float a0 = s * gap, a1 = s * half;
            if (L >= 0) {
                p.line(mu + du * a0, mv + dv * a0, mu + du * a1, mv + dv * a1, 0.0016f, hud);
            } else {  // below the horizon: dashed
                for (int d = 0; d < 3; ++d) {
                    const float b0 = a0 + (a1 - a0) * d / 3.f, b1 = a0 + (a1 - a0) * (d + 0.6f) / 3.f;
                    p.line(mu + du * b0, mv + dv * b0, mu + du * b1, mv + dv * b1, 0.0016f, hud);
                }
            }
            if (k && !(k & 1)) {  // labels every 10 degrees
                const float t = (L > 0 ? 1.f : -1.f) * 0.006f;  // end ticks toward the horizon
                p.line(mu + du * a1, mv + dv * a1, mu + du * a1 + nu * t, mv + dv * a1 + nv * t, 0.0016f, hud);
                Str n;
                n.num(iround(fabsf_(L)));
                p.textMid(n.c(), mu + du * (a1 + s * 0.012f), mv + dv * (a1 + s * 0.012f), 0.0095f, hud, 1, F_SEMI);
            }
        }
    }
    // the flight path marker: where it's really going
    if (r.kmh > 20.f) {
        const float fpa = atan2f_(climbMps(r), r.kmh / 3.6f) / kDeg, off = clampf((pitch - fpa) * sc, -0.07f, 0.07f);
        const float fu = cu + nu * off, fv = cv + nv * off, fr = 0.0055f;
        p.ring(fu, fv, fr, fr + 0.0016f, hud);
        p.line(fu - fr - 0.010f, fv, fu - fr, fv, 0.0016f, hud);
        p.line(fu + fr, fv, fu + fr + 0.010f, fv, 0.0016f, hud);
        p.line(fu, fv - fr - 0.006f, fu, fv - fr, 0.0016f, hud);
    }
    p.unclip();
    // the gun cross in the middle
    p.line(cu - 0.010f, cv - 0.030f, cu - 0.005f, cv - 0.022f, 0.0016f, hud);
    p.line(cu - 0.005f, cv - 0.022f, cu, cv - 0.028f, 0.0016f, hud);
    p.line(cu, cv - 0.028f, cu + 0.005f, cv - 0.022f, 0.0016f, hud);
    p.line(cu + 0.005f, cv - 0.022f, cu + 0.010f, cv - 0.030f, 0.0016f, hud);
    // heading across the top
    headingTape(p, cu - 0.080f, 0.010f, 0.160f, 0.022f, r.heading, 0.080f / 30.f, hud, hud, F_SEMI);
    Str hd;
    hd.num(iround(r.heading) % 360, 3, '0');
    p.outline(cu - 0.015f, 0.034f, 0.030f, 0.014f, 0, 0.0012f, hud);
    p.textMid(hd.c(), cu, 0.041f, 0.0095f, hud, 1, F_SEMI);
    // speed and altitude in boxes, Mach and height above the ground under them
    Str sp, al, m, agl;
    speedStr(sp, r);
    al.num(iround(r.alt));
    machStr(m, r);
    const float bw = 0.052f, bh = 0.022f;
    p.outline(0.020f, cv - bh * 0.5f, bw, bh, 0, 0.0014f, hud);
    p.textMid(sp.c(), 0.020f + bw - 0.005f, cv, 0.014f, hud, 2, F_SEMI);
    p.textMid(r.UNIT, 0.020f, cv - bh * 0.5f - 0.008f, 0.0085f, hud2, 0, F_SEMI);
    p.textMid(m.c(), 0.020f, cv + bh * 0.5f + 0.012f, 0.0105f, hud, 0, F_SEMI);
    p.outline(w - 0.020f - bw, cv - bh * 0.5f, bw, bh, 0, 0.0014f, hud);
    p.textMid(al.c(), w - 0.025f, cv, 0.014f, hud, 2, F_SEMI);
    p.textMid(r.imperial ? "FT" : "M", w - 0.020f, cv - bh * 0.5f - 0.008f, 0.0085f, hud2, 2, F_SEMI);
    if (r.hasAgl) {
        agl.add("R ").num(iround(r.agl));
        p.textMid(agl.c(), w - 0.020f, cv + bh * 0.5f + 0.012f, 0.0105f, hud, 2, F_SEMI);
    }
    Str vs;
    climbStr(vs, r);
    vs.add(' ').add(r.climbUnit);
    p.textMid(vs.c(), w - 0.020f, cv + bh * 0.5f + 0.028f, 0.0090f, hud2, 2, F_SEMI);
    // bank scale under it all
    bankScale(p, cu, 0.136f, 0.074f, rollOf(r), hud, true, 45);
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), 0.020f, h - 0.016f, 0.0095f, hud2, 0, F_SEMI);
    engineLamp(p, r, w - 0.040f, h - 0.016f, 0.009f);
    nameTag(p, r, 0.010f, -0.012f, 0.017f, hud, 0, F_SEMI);
}

// ---- Train: a cab display: a dial with the speed in its white hub, the clock, power and brake, distance -----------
void drawTrain(const Readout& r, const Pen& p) {
    const float w = 0.32f, h = 0.24f, cu = 0.118f, cv = 0.120f, R = 0.100f;
    const uint32_t bg = 0x031122F2, grey = 0xC3C3C3FF, white = 0xFFFFFFFF, dim = 0x6E7F99FF;
    p.rrect(0.004f, 0.006f, w, h, 0.010f, 0x00000080);
    p.rrect(0, 0, w, h, 0.010f, bg);
    p.outline(0, 0, w, h, 0.010f, 0.0014f, 0x2A3A52FF);
    // the dial: white marks, the figures inside
    const float a0 = -144.f * kDeg, a1 = 144.f * kDeg;
    const float st = niceStep(r.dialMax, 10), top = niceTop(r.dialMax, st);
    const int minors = 4;
    for (int i = 0; i <= int(top / st + 0.01f) * minors; ++i) {
        const float v = st / minors * i, a = a0 + (a1 - a0) * v / top;
        const bool major = i % minors == 0;
        p.radial(cu, cv, R * (major ? 0.82f : 0.89f), R * 0.96f, a, R * (major ? 0.022f : 0.011f), white);
        if (major) p.textMid(Str().num(iround(v)).c(), Pen::pu(cu, R * 0.68f, a), Pen::pv(cv, R * 0.68f, a), R * 0.12f, white, 1, F_SEMI);
    }
    // the pointer: grey, orange near the top of the dial, red past it
    const float f = r.spdG / top, a = a0 + (a1 - a0) * clampf(f, 0.f, 1.02f);
    const uint32_t c = f > 1.f ? 0xBF0002FF : f > 0.9f ? 0xEA9100FF : grey;
    needle(p, cu, cv, a, R * 0.90f, R * 0.08f, 0, c, N_TAPER, false);
    p.disc(cu, cv, R * 0.26f, c, 32);
    Str sp;
    speedStr(sp, r);
    p.textMid(sp.c(), cu, cv, R * 0.22f, 0x000000FF, 1, F_SEMI);
    p.textMid(r.unit, cu, cv + R * 0.48f, R * 0.11f, white, 1, F_SEMI);
    // the right column: the clock, power and brake, the distance run
    const float ru = 0.250f;
    Str ck;
    clockStr(ck, r);
    p.textMid(ck.c(), ru + 0.020f, 0.030f, 0.020f, white, 1, F_SEMI);
    const float bv = 0.060f, bh = 0.110f, mid = bv + bh * 0.5f, pw = clampf(r.accelG / 0.15f, -1.f, 1.f);
    p.rect(ru + 0.012f, bv, 0.016f, bh, 0x0A1A30FF);
    p.outline(ru + 0.012f, bv, 0.016f, bh, 0, 0.0012f, dim);
    p.rect(ru + 0.008f, mid - 0.0006f, 0.024f, 0.0012f, white);
    if (pw > 0.03f) p.rect(ru + 0.014f, mid - bh * 0.5f * pw, 0.012f, bh * 0.5f * pw, 0x3CD26AFF);
    else if (pw < -0.03f) p.rect(ru + 0.014f, mid, 0.012f, -bh * 0.5f * pw, 0xEA9100FF);
    p.textMid("POWER", ru + 0.020f, bv - 0.008f, 0.0080f, dim, 1, F_SEMI);
    p.textMid("BRAKE", ru + 0.020f, bv + bh + 0.008f, 0.0080f, dim, 1, F_SEMI);
    Str trip;
    tripStr(trip, r);
    p.textMid("DISTANCE", ru + 0.020f, 0.200f, 0.0080f, dim, 1, F_SEMI);
    p.textMid(trip.c(), ru + 0.020f, 0.214f, 0.0105f, white, 1, F_SEMI);
    engineLamp(p, r, cu, cv + R * 0.70f, 0.009f);
    nameTag(p, r, 0.008f, -0.012f, 0.017f, 0xF2F4F8FF, 0, F_SEMI);
}
