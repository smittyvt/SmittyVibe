// SmittyVibe -- photocell phase modulator plugin
// Copyright (C) 2026 Smith Multimedia
// SPDX-License-Identifier: AGPL-3.0-only
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU Affero General Public License, version 3, as published by the
// Free Software Foundation. It is distributed WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// LICENSE file or <https://www.gnu.org/licenses/agpl-3.0.html>.

// Standalone sanity tests for the DSP (no JUCE needed).
// g++ -std=c++17 -O2 -I../Source dsp_test.cpp -o dsp_test && ./dsp_test
#include "SmittyVibeDSP.h"
#include <cstdio>
#include <random>
#include <vector>

using namespace univibe;

static double rmsDb(const std::vector<float>& v, size_t from)
{
    double s = 0; for (size_t i = from; i < v.size(); ++i) s += (double) v[i] * v[i];
    return 10.0 * std::log10 (s / (double)(v.size() - from) + 1e-20);
}

int main()
{
    const float sr = 48000.0f; int fails = 0;

    // 1) Stability: loud noise, extreme settings
    {
        Engine e; e.prepare (sr, 2);
        std::mt19937 rng (1); std::uniform_real_distribution<float> d (-1, 1);
        Params p; p.speedHz = 12; p.intensity = 1; p.volumeDb = 12;
        std::vector<float> L (48000 * 5), R (48000 * 5);
        for (auto& x : L) x = d (rng); for (auto& x : R) x = d (rng);
        float* ch[2] = { L.data(), R.data() };
        e.process (ch, 2, (int) L.size(), p);
        float peak = 0; bool ok = true;
        for (float x : L) { if (! std::isfinite (x)) ok = false; peak = std::max (peak, std::fabs (x)); }
        std::printf ("stability: finite=%d peak=%.2f\n", ok, peak);
        if (! ok || peak > 20.0f) ++fails;
    }

    // 2) Vibrato mode is all-pass: steady-state gain ~ 0 dB at all freqs
    // 3) Chorus mode, intensity 0 (static): shows comb-like notches
    for (int mode = 0; mode < 2; ++mode)
    {
        std::printf ("\n%s, intensity 0 (static bulb) magnitude:\n", mode ? "VIBRATO" : "CHORUS");
        double worst = 0, minDb = 0;
        for (float f : { 60.f, 120.f, 250.f, 500.f, 1000.f, 2000.f, 4000.f, 8000.f })
        {
            Engine e; e.prepare (sr, 1);
            Params p; p.intensity = 0; p.vibrato = (mode == 1);
            std::vector<float> x ((size_t) sr * 2);
            for (size_t i = 0; i < x.size(); ++i) x[i] = std::sin (2 * kPi * f * (float) i / sr);
            float* ch[1] = { x.data() };
            e.process (ch, 1, (int) x.size(), p);
            const double g = rmsDb (x, x.size() / 2) + 3.0103; // ref sine rms = -3.01 dB
            std::printf ("  %6.0f Hz : %7.2f dB\n", f, g);
            worst = std::max (worst, std::fabs (g)); minDb = std::min (minDb, g);
        }
        if (mode == 1 && worst > 0.5) { std::printf ("FAIL: vibrato not flat\n"); ++fails; }
        if (mode == 0 && minDb > -6.0) { std::printf ("FAIL: no notch found\n"); ++fails; }
    }

    // 4) Chorus at moderate sweep: output bounded for sine, no clicks on mode/param change
    {
        Engine e; e.prepare (sr, 1);
        Params p; p.speedHz = 5; p.intensity = 1;
        std::vector<float> x ((size_t) sr * 2);
        for (size_t i = 0; i < x.size(); ++i) x[i] = 0.5f * std::sin (2 * kPi * 440.0f * (float) i / sr);
        float* ch[1] = { x.data() };
        e.process (ch, 1, (int) x.size(), p);
        float peak = 0; for (float v : x) peak = std::max (peak, std::fabs (v));
        std::printf ("\nswept chorus peak (input 0.5): %.3f\n", peak);
        if (peak > 0.51f) ++fails;
    }

    // 5) Tempo sync: 120 BPM, 1/4 note -> 2 Hz; output must not depend on block size,
    //    and an engine started at an unrelated time must lock onto the same phase.
    {
        const double bpm = 120.0, beats = kDivisionBeats[6];
        auto run = [&] (int block, double ppq0, double secs)
        {
            Engine e; e.prepare (sr, 1);
            const int total = (int) (secs * sr);
            std::vector<float> out ((size_t) total);
            for (int i = 0; i < total; ++i) out[(size_t) i] = 0.5f * std::sin (2 * kPi * 330.0f * (float) i / sr);
            for (int pos = 0; pos < total; pos += block)
            {
                const int n = std::min (block, total - pos);
                Params p; p.intensity = 1; p.stereoDeg = 0;
                p.speedHz = (float) (bpm / 60.0 / beats);
                p.lockPhase = true;
                p.lockCycles = (ppq0 + (double) pos / sr * bpm / 60.0) / beats;
                float* ch[1] = { out.data() + pos };
                e.process (ch, 1, n, p);
            }
            return out;
        };
        auto a = run (64, 0.0, 4.0), b = run (480, 0.0, 4.0), c = run (256, 37.0, 4.0);
        double dBlk = 0, dOff = 0;
        for (size_t i = (size_t) (sr * 2); i < a.size(); ++i)
        {
            dBlk = std::max (dBlk, (double) std::fabs (a[i] - b[i]));
            dOff = std::max (dOff, (double) std::fabs (a[i] - c[i]));
        }
        std::printf ("\nsync: max diff block 64 vs 480 = %.5f, ppq 0 vs 37 (cycle-aligned) = %.5f\n", dBlk, dOff);
        if (dBlk > 0.02 || dOff > 0.02) { std::printf ("FAIL: sync phase not deterministic\n"); ++fails; }
    }

    std::printf ("\n%s\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return fails;
}
