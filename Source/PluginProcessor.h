// SmittyVibe -- photocell phase modulator plugin
// Copyright (C) 2026 Smith Multimedia
// SPDX-License-Identifier: AGPL-3.0-only
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU Affero General Public License, version 3, as published by the
// Free Software Foundation. It is distributed WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// LICENSE file or <https://www.gnu.org/licenses/agpl-3.0.html>.

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SmittyVibeDSP.h"

class SmittyVibeAudioProcessor : public juce::AudioProcessor
{
public:
    SmittyVibeAudioProcessor();
    ~SmittyVibeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SmittyVibe"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    // Factory presets are exposed as host "programs" so Logic's preset menu sees them.
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    // True if any knob differs from the loaded preset (UI shows an asterisk).
    bool isPresetModified() const;

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Lamp brightness 0..1, updated each block; read by the editor.
    float getBulbLevel() const noexcept { return bulbLevel.load (std::memory_order_relaxed); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<int> currentProgram { 0 };
    void setParam (const juce::String& id, float plainValue);

    univibe::Engine engine;
    std::atomic<float> bulbLevel { 0.25f };
    std::atomic<float>* speed = nullptr;
    std::atomic<float>* intensity = nullptr;
    std::atomic<float>* stereo = nullptr;
    std::atomic<float>* volume = nullptr;
    std::atomic<float>* mode = nullptr;
    std::atomic<float>* sync = nullptr;
    std::atomic<float>* division = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmittyVibeAudioProcessor)
};
