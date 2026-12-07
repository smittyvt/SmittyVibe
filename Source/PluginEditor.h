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
#include "PluginProcessor.h"

// Vintage look: chickenhead knobs, brass toggle lever, engraved panel.
class VintageLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool highlighted, bool down) override;

    static juce::Font serif (float h, bool bold = false);
    static juce::Font label (float h, float kerning = 0.18f);
    static juce::Font script (float h);
};

// Small brass-triangle button for the preset bar
class PresetArrow : public juce::Button
{
public:
    explicit PresetArrow (bool left) : juce::Button (left ? "prev" : "next"), isLeft (left) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    bool isLeft;
};

class SmittyVibeEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit SmittyVibeEditor (SmittyVibeAudioProcessor&);
    ~SmittyVibeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void drawLamp (juce::Graphics&, juce::Point<float> centre, float radius);
    void drawPanel (juce::Graphics&);

    SmittyVibeAudioProcessor& proc;
    VintageLookAndFeel laf;

    juce::Slider speed, divisionKnob, intensity, stereo, volume;
    juce::ToggleButton syncButton;
    bool syncShown = false;
    juce::ToggleButton modeSwitch;
    PresetArrow prevPreset { true }, nextPreset { false };
    juce::Rectangle<int> presetPlate { 510, 56, 192, 28 };
    void stepPreset (int delta);

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAtt> speedAtt, divisionAtt, intensityAtt, stereoAtt, volumeAtt;
    std::unique_ptr<ButtonAtt> modeAtt, syncAtt;

    float displayedBulb = 0.25f;

    static constexpr int kW = 780, kH = 430;
    static constexpr float kKnobY = 232.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmittyVibeEditor)
};
