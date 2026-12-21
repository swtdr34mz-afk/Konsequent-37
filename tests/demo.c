/* KONSEQUENT 73: the engine's tests, a CPU check and the demo sounds (WAV files).
 *   cc -O2 demo.c ../dsp/konsequent.c ../dsp/params.c ../dsp/params_data.c ../dsp/presets.c ../dsp/fx.c -lm && ./demo */
#include "../dsp/konsequent.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)

typedef struct { float t, dur; int note; float vel; } ev_t;

static void wav(const char *path, const float *l, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    fwrite("RIFF", 1, 4, f); int x = 36 + bytes; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = SR; fwrite(&x, 4, 1, f); x = SR * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < n; i++) {
        short o = (short)lrintf(fmaxf(-1, fminf(1, l[i])) * 32000);
        short o2[2] = { o, o };
        fwrite(o2, 2, 2, f);
    }
    fclose(f);
}

/* plays the events (with a host clock at bpm), returns the peak; writes the wav if path */
static float play(ks_t *k, const ev_t *ev, int nev, float secs, const char *path, int *bad, float *rms)
{
    int n = (int)(secs * SR);
    float *l = malloc(sizeof(float) * n), *r = malloc(sizeof(float) * n);
    int on[64] = { 0 };
    float peak = 0; double sq = 0;
    for (int pos = 0; pos < n; pos += 64) {
        float t = (float)pos / SR;
        for (int e = 0; e < nev; e++) {
            if (!on[e] && t >= ev[e].t) { ks_note_on(k, ev[e].note, ev[e].vel); on[e] = 1; }
            if (on[e] == 1 && t >= ev[e].t + ev[e].dur) { ks_note_off(k, ev[e].note); on[e] = 2; }
        }
        int m = n - pos < 64 ? n - pos : 64;
        ks_transport(k, 120.0f, t * 2.0, 1);
        ks_render(k, l + pos, r + pos, m);
    }
    for (int i = 0; i < n; i++) {
        if (!isfinite(l[i])) { (*bad)++; l[i] = 0; }
        peak = fmaxf(peak, fabsf(l[i]));
        sq += (double)l[i] * l[i];
    }
    if (rms) *rms = (float)sqrt(sq / n);
    if (path) {
        float g = peak > 0 ? 0.89f / peak : 1;
        for (int i = 0; i < n; i++) l[i] *= g;
        wav(path, l, n);
    }
    free(l); free(r);
    return peak;
}

static void load(ks_t *k, int preset)
{
    float v[KS_NPARAM];
    ks_legacy_values(preset, v);
    for (int p = 0; p < KS_NPARAM; p++) ks_param(k, p, v[p]);
    ks_all_off(k);
}
static int find(const char *name)
{
    for (int i = 0; i < KS_NLEGACY; i++) if (!strcmp(KS_LEGACY[i].name, name)) return i;
    return 0;
}

int main(void)
{
    CHECK(KS_NPRESETS == 4, "factory: INIT + 3 SIGNATURE");
    {   /* VOLUME law 3: an old project's setting comes back just as loud; the default leaves 9 dB of room */
        float v = ks_volume_from_v2(0.7f);
        CHECK(fabsf(ks_volume_gain(v) - 1.6f * 0.49f) < 0.01f && v < 1.0f, "old VOLUME 0.7 -> same loudness");
        CHECK(fabsf(20.0f * log10f(ks_volume_gain(0.7f) / (1.6f * 0.49f)) + 9.0f) < 0.2f, "default VOLUME 9 dB lower");
        CHECK(ks_volume_gain(0.0f) == 0.0f, "VOLUME 0 is silent");
    }
    {   /* the displays: WAVE by name, a synced LFO as a note value */
        char t[32]; float all[KS_NPARAM] = { 0 };
        ks_value_text(P_O1_WAVE, 0.0f, t, 32); CHECK(!strcmp(t, "TRI"), "WAVE 0 -> TRI");
        ks_value_text(P_O1_WAVE, 1.0f / 3.0f, t, 32); CHECK(!strcmp(t, "SAW"), "WAVE 1/3 -> SAW");
        ks_value_text(P_O2_WAVE, 0.4667f, t, 32); CHECK(!strcmp(t, "SAW > SQUARE 40%"), "WAVE between -> SAW > SQUARE 40%");
        ks_value_text(P_O2_WAVE, 1.0f, t, 32); CHECK(!strcmp(t, "PULSE"), "WAVE 1 -> PULSE");
        all[P_MOD1 + M_SYNC] = 1;
        ks_value_text_ex(P_MOD1 + M_RATE, 6.0f / 15.0f, all, t, 32); CHECK(!strcmp(t, "1/4"), "MOD 1 synced -> 1/4");
        ks_value_text_ex(P_MOD1 + M_RATE, 9.0f / 15.0f, all, t, 32); CHECK(!strcmp(t, "1/8"), "MOD 1 synced -> 1/8");
        all[P_MOD1 + M_SYNC] = 0;
        ks_value_text_ex(P_MOD1 + M_RATE, 6.0f / 15.0f, all, t, 32); CHECK(strstr(t, "Hz") != 0, "MOD 1 free -> Hz");
        all[P_MOD2 + M_HI] = 1;
        ks_value_text_ex(P_MOD2 + M_RATE, 0.0f, all, t, 32); CHECK(!strcmp(t, "1.00 Hz"), "MOD 2 HI RANGE -> x10");
    }
    ks_t *k = ks_new(SR);
    int bad = 0;
    float rms;
    /* every factory sound: a phrase, finite, not silent, not clipping wildly */
    static const ev_t phrase[] = { { 0.0f, 0.4f, 36, 0.9f }, { 0.5f, 0.4f, 43, 0.7f }, { 1.0f, 0.4f, 48, 1.0f },
                                   { 1.5f, 0.8f, 39, 0.8f }, { 1.6f, 0.6f, 46, 0.8f } };
    for (int i = 0; i < KS_NLEGACY; i++) {
        load(k, i);
        int b = 0;
        float pk = play(k, phrase, 5, 3.0f, 0, &b, &rms);
        char msg[128];
        snprintf(msg, sizeof msg, "%-14s peak %.2f rms %.3f", KS_LEGACY[i].name, pk, rms);
        CHECK(b == 0 && pk > 0.003f && pk < 4.0f, msg);   /* (since VOLUME law 3 the output sits 9 dB lower) */
    }
    /* the demo sounds */
    {
        static const ev_t bass[] = { { 0.0f, 0.2f, 36, 1 }, { 0.25f, 0.2f, 36, 0.7f }, { 0.5f, 0.2f, 48, 1 }, { 0.75f, 0.2f, 36, 0.6f },
                                     { 1.0f, 0.2f, 39, 1 }, { 1.25f, 0.2f, 36, 0.6f }, { 1.5f, 0.4f, 43, 1 }, { 2.0f, 0.2f, 34, 1 },
                                     { 2.25f, 0.2f, 34, 0.7f }, { 2.5f, 0.2f, 46, 1 }, { 2.75f, 0.2f, 34, 0.6f }, { 3.0f, 0.8f, 41, 1 } };
        load(k, find("FOUNDATION")); play(k, bass, 12, 4.5f, "out/foundation.wav", &bad, 0);
        load(k, find("GROWL")); play(k, bass, 12, 4.5f, "out/growl.wav", &bad, 0);
        load(k, find("ACID LINE")); play(k, bass, 12, 4.5f, "out/acid.wav", &bad, 0);
        static const ev_t lead[] = { { 0.0f, 0.6f, 60, 0.9f }, { 0.5f, 0.6f, 63, 0.9f }, { 1.0f, 0.4f, 67, 1 }, { 1.4f, 1.2f, 70, 1 },
                                     { 2.6f, 0.4f, 67, 0.8f }, { 3.0f, 1.4f, 72, 1 } };
        load(k, find("SOLO LEAD")); ks_modwheel(k, 0.4f); play(k, lead, 6, 5.0f, "out/sololead.wav", &bad, 0); ks_modwheel(k, 0);
        load(k, find("SYNC SCREAM")); play(k, lead, 6, 5.0f, "out/syncscream.wav", &bad, 0);
        static const ev_t duo[] = { { 0.0f, 1.8f, 48, 0.9f }, { 0.0f, 1.8f, 55, 0.9f }, { 2.0f, 1.8f, 50, 0.9f }, { 2.0f, 1.8f, 58, 0.9f } };
        load(k, find("DUO FIFTHS")); play(k, duo, 4, 4.5f, "out/duo.wav", &bad, 0);
        static const ev_t pad[] = { { 0.0f, 4.0f, 48, 0.8f }, { 0.0f, 4.0f, 55, 0.8f } };
        load(k, find("SLOW BLOOM")); play(k, pad, 2, 6.0f, "out/slowbloom.wav", &bad, 0);
        static const ev_t arp[] = { { 0.0f, 0.3f, 48, 0.9f }, { 0.0f, 0.3f, 51, 0.9f }, { 0.0f, 0.3f, 55, 0.9f } };
        load(k, find("ARP PULSE")); play(k, arp, 3, 5.0f, "out/arp.wav", &bad, 0);
        load(k, find("BOUNCE")); play(k, arp, 3, 5.0f, "out/bounce.wav", &bad, 0);
        load(k, find("WOBBLE 1/4")); play(k, pad, 1, 4.0f, "out/wobble.wav", &bad, 0);
        /* (E2 to E3: where a bass line sits) */
        static const ev_t riff[] = { { 0.0f, 0.18f, 40, 1 }, { 0.25f, 0.18f, 40, 0.6f }, { 0.5f, 0.18f, 52, 0.9f }, { 0.75f, 0.18f, 40, 0.6f },
                                     { 1.0f, 0.18f, 43, 1 }, { 1.25f, 0.18f, 40, 0.6f }, { 1.5f, 0.4f, 47, 1 }, { 2.0f, 0.18f, 38, 1 },
                                     { 2.25f, 0.18f, 38, 0.7f }, { 2.5f, 0.18f, 50, 1 }, { 2.75f, 0.18f, 38, 0.6f }, { 3.0f, 0.8f, 45, 1 } };
        load(k, find("FETTES BRETT")); play(k, riff, 12, 4.5f, "out/moogfat.wav", &bad, 0);
        load(k, find("SUB PRESSURE")); play(k, riff, 12, 4.5f, "out/subpressure.wav", &bad, 0);
        load(k, find("PUNCH FUNK")); play(k, riff, 12, 4.5f, "out/punchfunk.wav", &bad, 0);
        load(k, find("DIRTY GROWL")); play(k, riff, 12, 4.5f, "out/dirtygrowl.wav", &bad, 0);
        load(k, find("DUB BASS")); play(k, riff, 12, 5.5f, "out/dubbass.wav", &bad, 0);
        load(k, find("SPACE LEAD")); play(k, lead, 6, 7.0f, "out/spacelead.wav", &bad, 0);
        load(k, find("SHIMMER")); play(k, duo, 4, 9.0f, "out/shimmer.wav", &bad, 0);
        CHECK(bad == 0, "the demo sounds are finite");
    }
    /* the sequencer: REC writes steps, SEQ plays them transposed */
    {
        load(k, 0);
        ks_param(k, P_AR_PATTERN, AP_REC);
        ks_seq_clear(k);
        ks_note_on(k, 60, 1); ks_note_off(k, 60);
        ks_seq_rest(k);
        ks_note_on(k, 63, 1); ks_note_off(k, 63);
        ks_seq_tie(k);
        CHECK(ks_seq_length(k) == 4, "REC: 4 steps (note, rest, note, tie)");
        ks_param(k, P_AR_PATTERN, AP_SEQ); ks_param(k, P_AR_ON, 1); ks_param(k, P_AR_LATCH, 1);
        static const ev_t key[] = { { 0.0f, 0.2f, 62, 1 } };
        int b = 0;
        float pk = play(k, key, 1, 2.0f, "out/seq.wav", &b, 0);
        CHECK(pk > 0.01f && b == 0, "SEQ plays");
    }
    /* the slopes: each passes sound; the 24 dB is darker than the 6 dB */
    {
        float r6, r24;
        static const ev_t note[] = { { 0.0f, 1.0f, 60, 1 } };
        load(k, 0); ks_param(k, P_CUTOFF, 0.2f); ks_param(k, P_SLOPE, SL_6); play(k, note, 1, 1.0f, 0, &bad, &r6);
        load(k, 0); ks_param(k, P_CUTOFF, 0.2f); ks_param(k, P_SLOPE, SL_24); play(k, note, 1, 1.0f, 0, &bad, &r24);
        CHECK(r6 > r24 * 1.2f, "the 6 dB slope lets more through than the 24 dB");
        float ro;
        load(k, 0); ks_param(k, P_MX_O1, 0); ks_param(k, P_RES, 0.95f); ks_param(k, P_CUTOFF, 0.5f);
        play(k, note, 1, 1.0f, "out/selfosc.wav", &bad, &ro);
        CHECK(ro > 0.02f, "the filter self-oscillates (RESONANCE 9.5, no oscillators)");
    }
    /* legato notes of different velocities (held by the pedal): the VCA's gain glides, no click */
    {
        load(k, 0); ks_param(k, EA(E_VEL), 1.0f); ks_param(k, P_CUTOFF, 0.3f); ks_param(k, P_RES, 0.7f);
        ks_sustain(k, 1);
        float buf[2][64], prev = 0, prev2 = 0, worst = 0, typ = 0; long cnt = 0;
        for (int b = 0; b < SR / 64; b++) {
            if (b % 94 == 10) { int nn = 40 + (b / 94) % 7; ks_note_on(k, nn, (b / 94) % 2 ? 0.25f : 0.95f); ks_note_off(k, nn); }
            ks_render(k, buf[0], buf[1], 64);
            for (int i = 0; i < 64; i++) {
                float d = fabsf(buf[0][i] - 2 * prev + prev2);
                if (b > 20) { if (b % 94 >= 10 && b % 94 <= 12) worst = fmaxf(worst, d); else { typ += d; cnt++; } }
                prev2 = prev; prev = buf[0][i];
            }
        }
        ks_sustain(k, 0);
        char m[96]; snprintf(m, sizeof m, "legato velocity change: no click (%.5f, the wave's own %.5f)", worst, typ / cnt);
        CHECK(worst < 0.004f, m);
    }
    /* the reverb: both spaces decay to silence; HOLD keeps the tail; nothing runs away at any setting */
    {
        static const ev_t hit[] = { { 0.0f, 0.3f, 48, 1 } };
        float r1, r2;
        for (int sp = 0; sp < 2; sp++) {
            load(k, 0); ks_param(k, P_RV_ON, 1); ks_param(k, P_RV_TYPE, (float)sp); ks_param(k, P_RV_DECAY, 0.3f); ks_param(k, P_RV_MIX, 0.6f);
            int b = 0;
            play(k, hit, 1, 1.0f, 0, &b, &r1);
            play(k, hit, 0, 8.0f, 0, &b, &r2);
            char m[96]; snprintf(m, sizeof m, "REVERB %s: a tail (rms %.4f), then silence (%.6f)", sp ? "CATHEDRAL" : "PLATE", r1, r2);
            CHECK(b == 0 && r1 > 0.01f && r2 < 0.002f, m);
        }
        load(k, 0); ks_param(k, P_RV_ON, 1); ks_param(k, P_RV_DECAY, 1.0f); ks_param(k, P_RV_MIX, 0.6f);
        int b = 0;
        play(k, hit, 1, 1.0f, 0, &b, &r1);
        play(k, hit, 0, 6.0f, 0, &b, &r2);
        CHECK(b == 0 && r2 > 0.2f * r1, "REVERB HOLD: the tail stays");
        float worst = 0;
        for (int t = 0; t < 40; t++) {        /* every corner of both effects */
            load(k, 0);
            uint32_t s = 0x9E3779B9u * (uint32_t)(t + 1);
            for (int p = P_RV_ON; p < KS_NPARAM; p++) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; ks_param(k, p, (float)(s % 1000) / 999.0f * ks_param_max(p)); }
            ks_param(k, P_RV_ON, 1);
            float pk = play(k, phrase, 5, 4.0f, 0, &b, 0);
            worst = fmaxf(worst, pk);
        }
        char m[64]; snprintf(m, sizeof m, "40 random reverb settings: finite, peak %.2f", worst);
        CHECK(b == 0 && worst < 6.0f, m);
    }
    /* CPU: one minute of a busy sound at each quality */
    {
        static const char *q[] = { "ECO 1X", "HIGH 2X", "ULTRA 4X", "MAX 8X" };
        for (int qi = 0; qi < 4; qi++) {
            load(k, find("GROWL"));
            ks_param(k, P_QUALITY, (float)qi);
            ks_set_rate(k, 44100);
            ks_note_on(k, 40, 1);
            float buf[2][256];
            clock_t c0 = clock();
            for (int i = 0; i < 44100 * 20 / 256; i++) ks_render(k, buf[0], buf[1], 256);
            double s = (double)(clock() - c0) / CLOCKS_PER_SEC;
            printf("cpu:  %-9s %.2f %% of a core\n", q[qi], s / 20.0 * 100.0);
            ks_set_rate(k, SR);
        }
    }
    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    ks_free(k);
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        ks_t *w = ks_new(SR); load(w, 0);
        ks_param(w, EA(E_S), 1.0f); ks_param(w, EA(E_R), 1.0f);
        static float l[SR], r[SR];
        ks_render(w, l, r, SR / 10); ks_note_on(w, 60, 0.8f); ks_render(w, l, r, SR / 2); ks_note_off(w, 60);
        ks_render(w, l, r, SR); ks_render(w, l, r, SR / 10);
        double s2 = 0; for (int k = 0; k < SR / 10; k++) s2 += l[k] * l[k] + r[k] * r[k];
        double rms = sqrt(s2 / (SR / 5));
        printf("release max: %.4f rms a second after the key\n", rms);
        CHECK(rms > 0.001, "AMP EG RELEASE at max: still sounds a second after the key");
        ks_free(w);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        static float hl[1024], hr[1024], hv[KS_NPARAM];
        for (int k = 0; k < KS_NLEGACY; k++) {
            int k2 = (k + 1) % KS_NLEGACY;
            double res[2];
            for (int pass = 0; pass < 2; pass++) {
                ks_t *w = ks_new(SR);
                ks_legacy_values(pass ? k2 : k, hv);
                for (int i = 0; i < KS_NPARAM; i++) ks_param(w, i, hv[i]);
                ks_param(w, P_RV_ON, 0);   /* (notes are what must end: a long reverb tail is the room, not a stuck note) */
                double s2 = 0;
                int total = SR / 10 + (pass ? 0 : SR / 10) + SR / 20 + SR * 12 + SR / 10;
                for (int t = 0, step = 0; t < total; step++) {
                    if (step == 0) { int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; ks_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 1) { ks_note_on(w, 60, 0.8f); ks_note_on(w, 64, 0.8f); int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; ks_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 2) {
                        if (!pass) { ks_legacy_values(k2, hv); for (int i = 0; i < KS_NPARAM; i++) ks_param(w, i, hv[i]); ks_param(w, P_RV_ON, 0); }
                        int M = SR / 20; while (M > 0) { int m = M > 1024 ? 1024 : M; ks_render(w, hl, hr, m); M -= m; t += m; }
                        ks_note_off(w, 60); ks_note_off(w, 64);
                        continue;
                    }
                    int m = total - t > 1024 ? 1024 : total - t;
                    ks_render(w, hl, hr, m);
                    t += m;
                    if (t > total - SR / 10)
                        for (int i = 0; i < m; i++) s2 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
                }
                res[pass] = sqrt(s2 / (SR / 5));
                ks_free(w);
            }
            double a = res[0], b = res[1];
            char what[160];
            snprintf(what, sizeof what, "patch %d -> %d while keys are held: %.5f rms 12 s after the keys (%.5f without the change)", k, k2, a, b);
            if (a > b * 2.0 + 1e-4) printf("FAIL held %s\n", what);
            CHECK(a <= b * 2.0 + 5e-3, what);   /* (a hanging note is far louder than a tail dying away) */
        }
    }
    #define NOTE(n_) ks_note_on(w, n_, 0.9f)
    /* crackle and NaN check (as pluginval does): every parameter at random, presets and automation; a NaN fails */
    {
        unsigned seed = 0x1234567u;
        #define RNDU() (seed = seed * 1664525u + 1013904223u, (float)(seed >> 8) / 16777216.0f)
        #define RNDV(p_) (ks_param_info(p_)->count > 1 ? (float)(int)(RNDU() * ks_param_info(p_)->count * 0.999f) : RNDU())
        int nanAt = -1;
        static float fl[64], fr[64], pv[KS_NPARAM];
        for (int it = 0; it < 120; it++) {
            ks_t *w = ks_new(48000.0f);
            ks_legacy_values(it % KS_NLEGACY, pv);
            for (int i = 0; i < KS_NPARAM; i++) ks_param(w, i, it >= 30 ? RNDV(i) : pv[i]);
            NOTE(48); NOTE(55); NOTE(60); NOTE(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = (int)(RNDU() * KS_NPARAM) % KS_NPARAM; ks_param(w, k, RNDV(k)); }
                ks_render(w, fl, fr, 64);
                for (int i = 0; i < 64; i++)
                    if ((!isfinite(fl[i]) || !isfinite(fr[i])) && nanAt < 0) nanAt = it;
            }
            ks_free(w);
        }
        if (nanAt >= 0) { printf("FAIL: fuzz: NaN or infinity (run %d)\n", nanAt); fails++; }
        #undef RNDU
        #undef RNDV
    }
    /* clicks: a switch while a chord sounds (a wave, the effects in and out, a cutoff jump). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of its loudest burst before) - a click stands out */
    {
        struct { const char *what; int p; float from, to; } evs[] = {
            {"DRIVE", P_DRIVE, 0.0f, 1.0f},
            {"WAVE", P_O1_WAVE, 0.0f, 1.0f},
            {"RV_MIX IN", P_RV_MIX, 0.0f, 0.8f},
            {"RV_MIX OUT", P_RV_MIX, 0.8f, 0.0f},
            {"RV_ON ON", P_RV_ON, 0.0f, 1.0f},
            {"RV_ON OFF", P_RV_ON, 1.0f, 0.0f},
            {"CUTOFF jump", P_CUTOFF, 1.0f, 0.5f}
        };
        static float cl[48000], cr[48000], pv[KS_NPARAM];
        float worst = 0.0f;
        const char *worstWhat = "";
        for (unsigned e = 0; e < sizeof evs / sizeof evs[0]; e++) {
            ks_t *w = ks_new(48000.0f);
            ks_legacy_values(0, pv);
            pv[evs[e].p] = evs[e].from;
            for (int i = 0; i < KS_NPARAM; i++) ks_param(w, i, pv[i]);
            NOTE(48); NOTE(55); NOTE(60);
            const int W = 64;
            #define HF(w_) ({ double s_ = 0; for (int i_ = (w_) * W + 2; i_ < ((w_) + 1) * W; i_++) { float a_ = cl[i_] - 2 * cl[i_ - 1] + cl[i_ - 2], b_ = cr[i_] - 2 * cr[i_ - 1] + cr[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
            for (int k = 0; k < 24000; k += 1000) ks_render(w, cl, cr, 1000);
            ks_render(w, cl, cr, 1777);
            double bef[64]; int nb = 0;
            for (int q = 0; q < 1777 / W; q++) bef[nb++] = HF(q);
            ks_param(w, evs[e].p, evs[e].to);
            ks_render(w, cl, cr, 4800);
            double burst = 0, aft[64]; int na = 0;
            for (int q = 0; q < 720 / W + 1; q++) if (HF(q) > burst) burst = HF(q);
            for (int q = 1440 / W; q < 3840 / W; q++) aft[na++] = HF(q);
            #undef HF
            /* the medians */
            for (int i = 0; i < nb; i++) for (int j = i + 1; j < nb; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
            for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
            double usual = (bef[nb / 2] > aft[na / 2] ? bef[nb / 2] : aft[na / 2]) + 1e-9;
            if (bef[nb - 1] / 4 > usual) usual = bef[nb - 1] / 4;
            if (aft[na - 1] / 4 > usual) usual = aft[na - 1] / 4;   /* (a driven wave's own edges, after) */   /* (a sharp low wave has a burst every period: a click must stand out of those) */
            float ratio = (float)(burst / usual);
            printf("  click %-16s %.1f x\n", evs[e].what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = evs[e].what; }
            ks_free(w);
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 20.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
    }
    #undef NOTE

    return fails ? 1 : 0;
}
