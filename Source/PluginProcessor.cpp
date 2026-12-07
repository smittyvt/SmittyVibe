// SmittyVibe -- photocell phase modulator plugin
// Copyright (C) 2026 Smith Multimedia
// SPDX-License-Identifier: AGPL-3.0-only
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU Affero General Public License, version 3, as published by the
// Free Software Foundation. It is distributed WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// LICENSE file or <https://www.gnu.org/licenses/agpl-3.0.html>.

#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
struct Preset { const char* name; float speed, intensity, stereo, volume; bool vibrato; int syncDiv = -1; };

// Index 0 must match the parameter defaults.
const Preset kPresets[] = {
    { "Classic Throb",      4.0f, 0.70f,  90.0f, 0.0f, false },
    { "Slow Swirl",         1.2f, 0.85f, 120.0f, 0.0f, false },
    { "Deep Throb",         2.5f, 1.00f,   0.0f, 0.0f, false },
    { "Mid Chorus",         4.5f, 0.55f,  60.0f, 0.0f, false },
    { "Subtle Shimmer",     3.0f, 0.30f,  45.0f, 0.0f, false },
    { "Wide Stereo Wash",   0.6f, 0.90f, 180.0f, 0.0f, false },
    { "Fast Rotary",        7.0f, 0.75f, 180.0f, 0.0f, true  },
    { "Pure Vibrato",       5.5f, 0.60f,  90.0f, 0.0f, true  },
    { "Warble",             8.5f, 0.50f,  90.0f, 0.0f, true  },
    { "Frozen Phase",       1.0f, 0.00f,   0.0f, 0.0f, false },
    // Tempo-synced (speed value unused): syncDiv indexes univibe::kDivisionNames
    { "Quarter Throb (Sync)",   0.0f, 0.80f,  90.0f, 0.0f, false, 6  },
    { "Half-Note Swell (Sync)", 0.0f, 0.90f, 120.0f, 0.0f, false, 3  },
    { "Triplet Pulse (Sync)",   0.0f, 0.65f,  60.0f, 0.0f, true,  10 },
};
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
}

APVTS::ParameterLayout SmittyVibeAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "speed", 1 }, "Speed",
        juce::NormalisableRange<float> (0.1f, 12.0f, 0.01f, 0.4f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "intensity", 1 }, "Intensity",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stereo", 1 }, "Stereo Phase",
        juce::NormalisableRange<float> (0.0f, 180.0f, 1.0f), 90.0f,
        juce::AudioParameterFloatAttributes().withLabel (juce::String::fromUTF8 ("\xC2\xB0"))));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 }, "Mode",
        juce::StringArray { "Chorus", "Vibrato" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "sync", 1 }, "Tempo Sync", false));

    juce::StringArray divNames;
    for (auto* n : univibe::kDivisionNames) divNames.add (n);
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "division", 1 }, "Sync Rate", divNames, univibe::kDefaultDivision));

    return { p.begin(), p.end() };
}

SmittyVibeAudioProcessor::SmittyVibeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    speed     = apvts.getRawParameterValue ("speed");
    intensity = apvts.getRawParameterValue ("intensity");
    stereo    = apvts.getRawParameterValue ("stereo");
    volume    = apvts.getRawParameterValue ("volume");
    mode      = apvts.getRawParameterValue ("mode");
    sync      = apvts.getRawParameterValue ("sync");
    division  = apvts.getRawParameterValue ("division");
}

void SmittyVibeAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, getTotalNumOutputChannels());
}

bool SmittyVibeAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == l.getMainInputChannelSet();
}

void SmittyVibeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    univibe::Params prm;
    prm.speedHz    = speed->load();
    prm.intensity  = intensity->load();
    prm.stereoDeg  = stereo->load();
    prm.volumeDb   = volume->load();
    prm.vibrato    = mode->load() > 0.5f;

    if (sync->load() > 0.5f)
    {
        const int div = juce::jlimit (0, univibe::kNumDivisions - 1, (int) std::lround (division->load()));
        const double beats = univibe::kDivisionBeats[div];

        double bpm = 120.0, ppq = 0.0;
        bool playing = false, havePpq = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (pos->getBpm().hasValue())         bpm = *pos->getBpm();
                if (pos->getPpqPosition().hasValue()) { ppq = *pos->getPpqPosition(); havePpq = true; }
                playing = pos->getIsPlaying();
            }
        if (bpm < 1.0) bpm = 120.0;

        prm.speedHz = (float) (bpm / 60.0 / beats);
        if (playing && havePpq)
        {
            prm.lockPhase = true;
            prm.lockCycles = ppq / beats;
        }
    }

    engine.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(),
                    buffer.getNumSamples(), prm);
    bulbLevel.store (engine.getBulbLevel(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* SmittyVibeAudioProcessor::createEditor()
{
    return new SmittyVibeEditor (*this);
}

int SmittyVibeAudioProcessor::getNumPrograms() { return kNumPresets; }

const juce::String SmittyVibeAudioProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, kNumPresets) ? juce::String (kPresets[i].name) : juce::String();
}

void SmittyVibeAudioProcessor::setParam (const juce::String& id, float v)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

void SmittyVibeAudioProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, kNumPresets))
        return;
    const auto& p = kPresets[i];
    if (p.syncDiv >= 0)
    {
        setParam ("sync", 1.0f);
        setParam ("division", (float) p.syncDiv);
    }
    else
    {
        setParam ("sync", 0.0f);
        setParam ("speed", p.speed);
    }
    setParam ("intensity", p.intensity);
    setParam ("stereo", p.stereo);
    setParam ("volume", p.volume);
    setParam ("mode", p.vibrato ? 1.0f : 0.0f);
    currentProgram.store (i);
}

bool SmittyVibeAudioProcessor::isPresetModified() const
{
    const int i = currentProgram.load();
    if (! juce::isPositiveAndBelow (i, kNumPresets))
        return false;
    const auto& p = kPresets[i];
    const bool wantSync = p.syncDiv >= 0;
    if ((sync->load() > 0.5f) != wantSync)
        return true;
    if (wantSync ? (int) std::lround (division->load()) != p.syncDiv
                 : std::abs (speed->load() - p.speed) > 0.02f)
        return true;
    return std::abs (intensity->load() - p.intensity) > 0.003f
        || std::abs (stereo->load() - p.stereo) > 0.6f
        || std::abs (volume->load() - p.volume) > 0.06f
        || (mode->load() > 0.5f) != p.vibrato;
}

void SmittyVibeAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentProgram.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void SmittyVibeAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentProgram.store (juce::jlimit (0, kNumPresets - 1, (int) state.getProperty ("preset", 0)));
            apvts.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SmittyVibeAudioProcessor();
}
