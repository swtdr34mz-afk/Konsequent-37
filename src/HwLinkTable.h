/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KONSEQUENT 73) */
#pragma once
/* HW LINK's table for a Moog Subsequent 37 (or a Sub 37): which CC turns each of KONSEQUENT 73's parameters. From the
 * Subsequent 37 manual's MIDI CC list; the continuous ones as 14-bit pairs (CC n and n + 32, the hardware's
 * KNB CC FORMAT does not matter for receiving). The switches and choices as the values the manual lists. Left out:
 * what the Sub 37 only takes as an NRPN (the EG loop/sync/latch, the arpeggiator's timing, the PGM routings). */
#include "HwLinkCore.h"
#include "../dsp/konsequent.h"

namespace hw
{
inline const char *const DEVICE = "Subsequent 37";

inline std::vector<Entry> table()
{
    std::vector<Entry> t;
    auto knob = [&](int msb, int p) { t.push_back({CC14, msb, msb + 32, p, {}}); };
    auto cc = [&](int c, int p) { t.push_back({CC7, c, 0, p, {}}); };
    auto pick = [&](int c, int p, std::vector<int> l) { t.push_back({CC7, c, 0, p, std::move(l)}); };
    auto sw = [&](int c, int p) { pick(c, p, {0, 64}); };
    auto level = [&](int c, int p, int on) { t.push_back({CC7, c, 0, p, {}, on}); };

    /* MOD 1 and MOD 2: rate, source, pitch / filter / destination amounts */
    const int rate[2] = {3, 8}, src[2] = {71, 72}, rst[2] = {93, 95}, pitch[2] = {4, 15}, posc[2] = {70, 88},
              filt[2] = {11, 16}, dest[2] = {91, 92}, amt[2] = {20, 17};
    for (int i = 0; i < 2; i++) {
        const int b = i == 0 ? P_MOD1 : P_MOD2;
        knob(rate[i], b + M_RATE);
        pick(src[i], b + M_SOURCE, {0, 21, 43, 64, 85, 107});          /* TRI SQR SAW RAMP S+H F.EG/PGM */
        sw(rst[i], b + M_KBRESET);
        knob(pitch[i], b + M_PITCH);
        pick(posc[i], b + M_PITCH_OSC, {43, 0, 85});                     /* OSC 1, BOTH, OSC 2 */
        knob(filt[i], b + M_FILTER);
        pick(dest[i], b + M_DEST, {0, 18, 37, 73, 55, 91, 110});         /* RATE VCA W1 W2 W1+2 NOISE EG/PGM */
        knob(amt[i], b + M_AMT);
    }
    /* the two EGs */
    const int a[2] = {23, 28}, dly[2] = {103, 104}, hold[2] = {105, 106}, vel[2] = {86, 87}, kb[2] = {79, 80},
              multi[2] = {112, 113}, reset[2] = {82, 83};
    for (int i = 0; i < 2; i++) {
        const int b = i == 0 ? P_FEG : P_AEG;
        knob(a[i], b + E_A);
        knob(a[i] + 1, b + E_D);
        knob(a[i] + 2, b + E_S);
        knob(a[i] + 3, b + E_R);
        cc(dly[i], b + E_DELAY);
        cc(hold[i], b + E_HOLD);
        cc(vel[i], b + E_VEL);
        cc(kb[i], b + E_KB);
        sw(multi[i], b + E_MULTI);
        sw(reset[i], b + E_RESET);
    }
    /* OSCILLATORS */
    pick(74, P_O1_OCT, {0, 32, 64, 96});
    knob(9, P_O1_WAVE);
    pick(75, P_O2_OCT, {0, 32, 64, 96});
    knob(14, P_O2_WAVE);
    knob(12, P_O2_FREQ);
    knob(13, P_O2_BEAT);
    sw(77, P_SYNC);
    sw(81, P_KBRESET);
    sw(110, P_DUO);
    pick(111, P_KBCTRL, {32, 0, 64});                                    /* LO, OFF, HI */
    /* MIXER: a channel switched off sends 0 */
    level(114, P_MX_O1, P_ON_O1);
    level(115, P_MX_SUB, P_ON_SUB);
    level(116, P_MX_O2, P_ON_O2);
    level(117, P_MX_NOISE, P_ON_NOISE);
    level(118, P_MX_FB, P_ON_FB);
    /* FILTER */
    knob(19, P_CUTOFF);
    knob(21, P_RES);
    knob(18, P_DRIVE);
    pick(109, P_SLOPE, {0, 32, 64, 96});
    knob(27, P_EGAMT);
    knob(22, P_KBTRACK);
    /* GLIDE */
    knob(5, P_GL_TIME);
    pick(102, P_GL_OSC, {43, 0, 85});                                    /* OSC 1, BOTH, OSC 2 */
    pick(85, P_GL_TYPE, {0, 43, 85});                                    /* LCR LCT EXP */
    sw(94, P_GL_LEGATO);
    sw(65, P_GL_ON);
    /* ARPEGGIATOR, OUTPUT */
    sw(73, P_AR_ON);
    sw(69, P_AR_LATCH);
    knob(7, P_VOLUME);
    pick(89, P_KB_OCT, {0, 26, 51, 77, 102});
    pick(107, P_BEND_UP, {0, 1, 2, 3, 4, 5, 7, 12, 24});
    pick(108, P_BEND_DN, {0, 1, 2, 3, 4, 5, 7, 12, 24});
    return t;
}
} // namespace hw
