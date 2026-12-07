// SmittyVibe -- photocell phase modulator plugin
// Copyright (C) 2026 Smith Multimedia
// SPDX-License-Identifier: AGPL-3.0-only
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU Affero General Public License, version 3, as published by the
// Free Software Foundation. It is distributed WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// LICENSE file or <https://www.gnu.org/licenses/agpl-3.0.html>.

// SmittyVibeDSP.h -- JUCE-independent Uni-Vibe model.
//
// Circuit idea (Shin-ei Uni-Vibe): a sine-ish LFO drives an incandescent bulb;
// four photocells (LDRs) watch the bulb and set the corner frequency of four
// first-order all-pass (phase-shift) stages with different capacitor values.
// Chorus mode sums dry + phase-shifted (notches); Vibrato mode is wet only.
//
// Modelled here:
//   * bulb brightness ~ (lamp drive)^2, with asymmetric thermal lag (fast heat, slow cool)
//   * LDR resistance falls exponentially with brightness -> exponential fc sweep
//   * per-stage cap values (15n, 220n, 470p, 4.7n) and slightly mismatched LDR sensitivity
// The per-stage frequency scaling is a tuned approximation of the circuit, not a
// component-level SPICE model.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace univibe
{
constexpr float kPi = 3.14159265358979323846f;

struct Allpass1
{
    float s = 0.0f;
    // H(z) = (g + z^-1) / (1 + g z^-1), g = (tan(pi fc/fs) - 1) / (tan(pi fc/fs) + 1)
    inline float process (float x, float g) noexcept
    {
        const float y = g * x + s;
        s = x - g * y;
        return y;
    }
    void reset() noexcept { s = 0.0f; }
};

// Tempo-sync divisions, slow -> fast. Length of one LFO cycle in quarter-note beats.
inline constexpr int kNumDivisions = 14;
inline constexpr const char* kDivisionNames[kNumDivisions] = {
    "2/1", "1/1", "1/2.", "1/2", "1/2T", "1/4.", "1/4", "1/4T",
    "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T" };
inline constexpr double kDivisionBeats[kNumDivisions] = {
    8.0, 4.0, 3.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0,
    0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0 };
inline constexpr int kDefaultDivision = 6; // 1/4

struct Params
{
    float speedHz = 4.0f;     // LFO rate
    float intensity = 0.7f;   // 0..1 lamp modulation depth
    float stereoDeg = 90.0f;  // LFO phase offset between channels
    float volumeDb = 0.0f;
    bool vibrato = false;     // false = chorus (dry+wet), true = vibrato (wet only)

    // Host phase lock (tempo sync). When lockPhase is true, speedHz must already be the
    // synced rate and lockCycles is the LFO cycle position at the start of the block
    // (host ppq position / beats per cycle).
    bool lockPhase = false;
    double lockCycles = 0.0;
};

class Engine
{
public:
    static constexpr int kStages = 4;
    static constexpr int kMaxChannels = 2;

    void prepare (double sampleRate, int channels)
    {
        sr = (float) sampleRate;
        numCh = std::min (channels, kMaxChannels);
        upCoef   = 1.0f - std::exp (-1.0f / (0.020f * sr)); // bulb heating
        downCoef = 1.0f - std::exp (-1.0f / (0.055f * sr)); // bulb cooling
        smoothCoef = 1.0f - std::exp (-1.0f / (0.020f * sr));
        reset();
    }

    // Current lamp brightness (0..1) of the first channel, for UI metering.
    float getBulbLevel() const noexcept { return ch[0].bulb; }

    void reset()
    {
        for (auto& c : ch) { for (auto& a : c.ap) a.reset(); c.bulb = 0.25f; }
        phase = 0.0;
        smoothedIntensity = -1.0f; // snap on first block
        smoothedGain = -1.0f;
    }

    void process (float* const* data, int channels, int numSamples, const Params& p)
    {
        const int nc = std::min (channels, numCh);
        const double inc = (double) std::clamp (p.speedHz, 0.01f, 40.0f) / (double) sr;
        if (p.lockPhase)
        {
            // Phase used for the first sample of this block is (phase + inc).
            double err = p.lockCycles - (phase + inc);
            err -= std::round (err);
            if (std::abs (err) > 0.002)
            {
                phase = p.lockCycles - inc;
                phase -= std::floor (phase);
            }
        }
        const float targetGain = std::pow (10.0f, p.volumeDb / 20.0f);
        const float targetInt = std::clamp (p.intensity, 0.0f, 1.0f);
        if (smoothedIntensity < 0.0f) { smoothedIntensity = targetInt; smoothedGain = targetGain; }
        const float chOffset = p.stereoDeg / 360.0f;
        const float fcMax = 0.45f * sr;

        for (int n = 0; n < numSamples; ++n)
        {
            smoothedIntensity += (targetInt - smoothedIntensity) * smoothCoef;
            smoothedGain += (targetGain - smoothedGain) * smoothCoef;
            phase += inc;
            if (phase >= 1.0) phase -= 1.0;

            for (int c = 0; c < nc; ++c)
            {
                auto& st = ch[c];
                double ph = phase + (double) c * (double) chOffset;
                ph -= std::floor (ph);
                const float lfo = std::sin (2.0f * kPi * (float) ph);

                // Lamp drive -> brightness -> thermal lag
                const float drive = 0.5f + 0.5f * smoothedIntensity * lfo; // 0..1
                const float target = drive * drive;
                st.bulb += (target - st.bulb) * (target > st.bulb ? upCoef : downCoef);
                const float b = std::clamp (st.bulb, 0.0f, 1.0f);

                const float dry = data[c][n];
                float wet = dry;
                for (int i = 0; i < kStages; ++i)
                {
                    const float x = std::clamp (b * kSens[i], 0.0f, 1.0f);
                    float fc = kScale[i] * kFcLo * std::pow (kFcHi / kFcLo, x);
                    fc = std::clamp (fc, 5.0f, fcMax);
                    const float t = std::tan (kPi * fc / sr);
                    wet = st.ap[i].process (wet, (t - 1.0f) / (t + 1.0f));
                }
                const float out = p.vibrato ? wet : 0.5f * (dry + wet);
                data[c][n] = out * smoothedGain;
            }
        }
    }

private:
    struct Chan { std::array<Allpass1, kStages> ap; float bulb = 0.25f; };
    std::array<Chan, kMaxChannels> ch;

    // Capacitor values 15n, 220n, 470p, 4.7n -> frequency scale ~ (15n/C)^0.4
    static constexpr std::array<float, kStages> kScale { 1.000f, 0.342f, 4.000f, 1.590f };
    static constexpr std::array<float, kStages> kSens  { 1.000f, 0.900f, 1.100f, 0.950f };
    static constexpr float kFcLo = 70.0f, kFcHi = 2500.0f;

    float sr = 44100.0f, upCoef = 0, downCoef = 0, smoothCoef = 0;
    double phase = 0.0;
    float smoothedIntensity = -1.0f, smoothedGain = -1.0f;
    int numCh = 2;
};
} // namespace univibe
