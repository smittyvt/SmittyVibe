// SmittyVibe -- photocell phase modulator plugin
// Copyright (C) 2026 Smith Multimedia
// SPDX-License-Identifier: AGPL-3.0-only
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU Affero General Public License, version 3, as published by the
// Free Software Foundation. It is distributed WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// LICENSE file or <https://www.gnu.org/licenses/agpl-3.0.html>.

#include "PluginEditor.h"

namespace
{
const juce::Colour cream      { 0xffeadfc0 };
const juce::Colour creamDark  { 0xffb7a678 };
const juce::Colour brass      { 0xffc9a24a };
const juce::Colour brassDark  { 0xff7a5d1e };
const juce::Colour panelTop   { 0xff2e2219 };
const juce::Colour panelBot   { 0xff1a120c };
const juce::Colour wood       { 0xff3a2414 };
const juce::Colour ink        { 0xffe3d3a6 };

constexpr float pi = juce::MathConstants<float>::pi;
}

//==============================================================================
juce::Font VintageLookAndFeel::serif (float h, bool bold)
{
    return juce::Font (juce::FontOptions ("Georgia", h, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font VintageLookAndFeel::label (float h, float kerning)
{
    return juce::Font (juce::FontOptions ("Futura", h, juce::Font::plain).withKerningFactor (kerning));
}

juce::Font VintageLookAndFeel::script (float h)
{
    return juce::Font (juce::FontOptions ("Snell Roundhand", h, juce::Font::bold));
}

//==============================================================================
void VintageLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle,
                                           juce::Slider& slider)
{
    const int steps = (int) slider.getProperties().getWithDefault ("steps", 0);
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto c = bounds.getCentre();
    const float r = 40.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // Scale ticks: 0..10 with numerals at 0, 5, 10 -- or one tick per step for stepped knobs
    const int numTicks = steps > 1 ? steps - 1 : 10;
    for (int i = 0; i <= numTicks; ++i)
    {
        const float a = startAngle + (float) i / (float) numTicks * (endAngle - startAngle);
        const float s = std::sin (a), co = -std::cos (a);
        const bool major = steps > 1 ? (i == 0 || i == numTicks || i == (int) std::round (pos * numTicks))
                                     : (i % 5 == 0);
        g.setColour (ink.withAlpha (major ? 0.95f : 0.6f));
        g.drawLine (c.x + s * (r + 7), c.y + co * (r + 7),
                    c.x + s * (r + (major ? 13.0f : 11.0f)), c.y + co * (r + (major ? 13.0f : 11.0f)),
                    major ? 1.6f : 1.0f);
        if (major && steps <= 1)
        {
            g.setFont (serif (10.5f, true));
            g.drawText (juce::String (i), juce::Rectangle<float> (22, 14).withCentre ({ c.x + s * (r + 20), c.y + co * (r + 20) }),
                        juce::Justification::centred);
        }
    }

    // Shadow under knob
    juce::Path shadow;
    shadow.addEllipse (c.x - r, c.y - r, r * 2, r * 2);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 10, { 3, 6 }).drawForPath (g, shadow);

    // Chrome skirt
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2efe6), c.x - r, c.y - r,
                                             juce::Colour (0xff3b3631), c.x + r, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.2f);

    // Cream body
    const float br = r * 0.84f;
    g.setGradientFill (juce::ColourGradient (cream.brighter (0.2f), c.x - br * 0.6f, c.y - br * 0.8f,
                                             creamDark.darker (0.3f), c.x + br * 0.7f, c.y + br, true));
    g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);

    // Chickenhead pointer
    juce::Path ptr;
    ptr.startNewSubPath (-br * 0.62f, br * 0.25f);
    ptr.lineTo (-br * 0.16f, -br * 1.18f);
    ptr.lineTo (br * 0.16f, -br * 1.18f);
    ptr.lineTo (br * 0.62f, br * 0.25f);
    ptr.closeSubPath();
    ptr = ptr.createPathWithRoundedCorners (5.0f);
    const auto xf = juce::AffineTransform::rotation (angle).translated (c.x, c.y);

    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 5, { 1, 3 }).drawForPath (g, [&] { auto p = ptr; p.applyTransform (xf); return p; }());
    g.setGradientFill (juce::ColourGradient (cream.brighter (0.35f), c.x - br, c.y - br,
                                             creamDark, c.x + br, c.y + br, false));
    g.fillPath (ptr, xf);
    g.setColour (juce::Colour (0xff3a2f1c).withAlpha (0.8f));
    g.strokePath (ptr, juce::PathStrokeType (1.1f), xf);

    // Pointer line
    juce::Path line;
    line.startNewSubPath (0, -br * 0.15f);
    line.lineTo (0, -br * 1.05f);
    g.setColour (juce::Colour (0xff201508));
    g.strokePath (line, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), xf);

    // Brass cap
    g.setGradientFill (juce::ColourGradient (brass.brighter (0.4f), c.x - 6, c.y - 6, brassDark, c.x + 6, c.y + 6, true));
    g.fillEllipse (c.x - 6, c.y - 6, 12, 12);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (c.x - 6, c.y - 6, 12, 12, 0.8f);
}

void VintageLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const auto area = b.getLocalBounds().toFloat();
    const auto c = area.getCentre();
    const bool vibrato = b.getToggleState();

    if (b.getProperties().contains ("pill"))
    {
        const bool on = b.getToggleState();
        auto r = area.reduced (1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0, 2), 9.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c140d), 0, r.getY(), juce::Colour (0xff0b0704), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (on ? brass : brassDark);
        g.drawRoundedRectangle (r, 9.0f, 1.2f);

        const juce::Point<float> led (r.getX() + 15.0f, r.getCentreY());
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffb347).withAlpha (0.55f), led.x, led.y,
                                                     juce::Colour (0xffffb347).withAlpha (0.0f), led.x + 11, led.y, true));
            g.fillEllipse (led.x - 11, led.y - 11, 22, 22);
        }
        g.setColour (on ? juce::Colour (0xffffd27a) : juce::Colour (0xff3a2a14));
        g.fillEllipse (led.x - 3.5f, led.y - 3.5f, 7, 7);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (led.x - 3.5f, led.y - 3.5f, 7, 7, 0.8f);

        g.setColour (on ? brass.brighter (0.5f) : ink.withAlpha (0.6f));
        g.setFont (label (11.0f, 0.3f));
        g.drawText ("SYNC", r.withTrimmedLeft (26).toNearestInt(), juce::Justification::centred);
        return;
    }

    // Hex nut / base plate
    juce::Path hex;
    hex.addPolygon (c, 6, 22.0f, pi / 6.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 8, { 2, 4 }).drawForPath (g, hex);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2efe6), c.x - 20, c.y - 20,
                                             juce::Colour (0xff3b3631), c.x + 20, c.y + 20, false));
    g.fillPath (hex);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (hex, juce::PathStrokeType (1.0f));

    g.setColour (juce::Colour (0xff15100b));
    g.fillEllipse (c.x - 11, c.y - 11, 22, 22);

    // Lever: up = chorus, down = vibrato
    const float dir = vibrato ? 1.0f : -1.0f;
    const float len = 36.0f;
    juce::Point<float> tip (c.x, c.y + dir * len);
    juce::Path lever;
    lever.startNewSubPath (c.x - 5.0f, c.y);
    lever.lineTo (tip.x - 3.2f, tip.y);
    lever.lineTo (tip.x + 3.2f, tip.y);
    lever.lineTo (c.x + 5.0f, c.y);
    lever.closeSubPath();
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 5, { 4, (int) (dir * 3.0f) }).drawForPath (g, lever);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff7f4ec), c.x - 6, c.y,
                                             juce::Colour (0xff6a645b), c.x + 6, c.y, false));
    g.fillPath (lever);
    g.setGradientFill (juce::ColourGradient (brass.brighter (0.5f), tip.x - 6, tip.y - 6, brassDark, tip.x + 6, tip.y + 6, true));
    g.fillEllipse (tip.x - 7, tip.y - 7, 14, 14);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (tip.x - 7, tip.y - 7, 14, 14, 0.8f);
}

//==============================================================================
SmittyVibeEditor::SmittyVibeEditor (SmittyVibeAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    setSize (kW, kH);

    auto setup = [this] (juce::Slider& s, const juce::String& suffix, int decimals)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s.setRotaryParameters (pi * 1.2f, pi * 2.8f, true);
        s.setTextValueSuffix (suffix);
        s.setNumDecimalPlacesToDisplay (decimals);
        s.setMouseDragSensitivity (180);
        s.setDoubleClickReturnValue (true, s.getValue());
        if (&s != &divisionKnob)
            addAndMakeVisible (s);
    };
    setup (speed, " Hz", 2);
    setup (divisionKnob, "", 0);
    divisionKnob.getProperties().set ("steps", univibe::kNumDivisions);
    divisionKnob.setMouseDragSensitivity (120);
    setup (intensity, "", 2);
    setup (stereo, juce::String::fromUTF8 ("\xC2\xB0"), 0);
    setup (volume, " dB", 1);

    modeSwitch.setClickingTogglesState (true);
    modeSwitch.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (modeSwitch);
    syncButton.setClickingTogglesState (true);
    syncButton.getProperties().set ("pill", true);
    syncButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (syncButton);
    addChildComponent (divisionKnob);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);
    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (+1); };

    auto& st = proc.apvts;
    speedAtt     = std::make_unique<SliderAtt> (st, "speed", speed);
    intensityAtt = std::make_unique<SliderAtt> (st, "intensity", intensity);
    stereoAtt    = std::make_unique<SliderAtt> (st, "stereo", stereo);
    volumeAtt    = std::make_unique<SliderAtt> (st, "volume", volume);
    modeAtt      = std::make_unique<ButtonAtt> (st, "mode", modeSwitch);
    divisionAtt  = std::make_unique<SliderAtt> (st, "division", divisionKnob);
    syncAtt      = std::make_unique<ButtonAtt> (st, "sync", syncButton);
    divisionKnob.setDoubleClickReturnValue (true, univibe::kDefaultDivision);

    // Double-click resets to each parameter's default
    speed.setDoubleClickReturnValue (true, 4.0);
    intensity.setDoubleClickReturnValue (true, 0.7);
    stereo.setDoubleClickReturnValue (true, 90.0);
    volume.setDoubleClickReturnValue (true, 0.0);

    startTimerHz (30);
}

SmittyVibeEditor::~SmittyVibeEditor()
{
    setLookAndFeel (nullptr);
}

void SmittyVibeEditor::resized()
{
    const float xs[] = { 235.0f, 355.0f, 475.0f, 595.0f };
    juce::Slider* ks[] = { &speed, &intensity, &stereo, &volume };
    for (int i = 0; i < 4; ++i)
        ks[i]->setBounds (juce::Rectangle<int> (136, 136).withCentre ({ (int) xs[i], (int) kKnobY }));
    divisionKnob.setBounds (speed.getBounds());
    syncButton.setBounds (juce::Rectangle<int> (76, 24).withCentre ({ 235, 140 }));

    modeSwitch.setBounds (juce::Rectangle<int> (60, 96).withCentre ({ 705, (int) kKnobY }));
    prevPreset.setBounds (presetPlate.getX() - 30, presetPlate.getY(), 26, presetPlate.getHeight());
    nextPreset.setBounds (presetPlate.getRight() + 4, presetPlate.getY(), 26, presetPlate.getHeight());
}

void SmittyVibeEditor::stepPreset (int delta)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
}

void SmittyVibeEditor::mouseDown (const juce::MouseEvent& e)
{
    if (! presetPlate.contains (e.getPosition()))
        return;

    juce::PopupMenu menu;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        menu.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (presetPlate)),
                        [this, safe = juce::Component::SafePointer<SmittyVibeEditor> (this)] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                proc.setCurrentProgram (result - 1);
                        });
}

void PresetArrow::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (4.0f);
    juce::Path tri;
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const float dx = isLeft ? -1.0f : 1.0f;
    tri.addTriangle (cx + dx * 6.0f, cy, cx - dx * 5.0f, cy - 8.0f, cx - dx * 5.0f, cy + 8.0f);
    g.setColour (down ? brass.brighter (0.8f) : over ? brass.brighter (0.4f) : brass);
    g.fillPath (tri);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (tri, juce::PathStrokeType (0.8f));
}

void SmittyVibeEditor::timerCallback()
{
    const float target = proc.getBulbLevel();
    displayedBulb += (target - displayedBulb) * 0.6f;

    const bool syncOn = syncButton.getToggleState();
    if (syncOn != syncShown)
    {
        syncShown = syncOn;
        speed.setVisible (! syncOn);
        divisionKnob.setVisible (syncOn);
    }
    repaint();
}

//==============================================================================
void SmittyVibeEditor::drawPanel (juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();

    // Walnut cabinet
    g.setGradientFill (juce::ColourGradient (wood.brighter (0.15f), 0, 0, wood.darker (0.5f), 0, full.getBottom(), false));
    g.fillAll();
    for (int i = 0; i < 70; ++i) // faint wood grain
    {
        const float yy = (float) i * full.getHeight() / 70.0f;
        g.setColour (juce::Colours::black.withAlpha ((i % 3 == 0) ? 0.14f : 0.06f));
        g.drawLine (0, yy, full.getRight(), yy + ((i % 5) - 2) * 1.5f, 1.0f);
    }

    // Faceplate
    const auto plate = full.reduced (16.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.75f), 14, { 0, 4 }).drawForPath (g, [&] { juce::Path p; p.addRoundedRectangle (plate, 8.0f); return p; }());
    g.setGradientFill (juce::ColourGradient (panelTop, 0, plate.getY(), panelBot, 0, plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 8.0f);
    g.setColour (brass.withAlpha (0.75f));
    g.drawRoundedRectangle (plate.reduced (8.0f), 5.0f, 1.4f);
    g.setColour (brassDark.withAlpha (0.8f));
    g.drawRoundedRectangle (plate.reduced (11.0f), 4.0f, 0.7f);

    // Screws
    for (auto pt : { juce::Point<float> (plate.getX() + 22, plate.getY() + 22),
                     juce::Point<float> (plate.getRight() - 22, plate.getY() + 22),
                     juce::Point<float> (plate.getX() + 22, plate.getBottom() - 22),
                     juce::Point<float> (plate.getRight() - 22, plate.getBottom() - 22) })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe9e4d6), pt.x - 5, pt.y - 5, juce::Colour (0xff4a443b), pt.x + 5, pt.y + 5, true));
        g.fillEllipse (pt.x - 6, pt.y - 6, 12, 12);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        const float a = (pt.x * 0.37f);
        g.drawLine (pt.x - std::cos (a) * 5, pt.y - std::sin (a) * 5, pt.x + std::cos (a) * 5, pt.y + std::sin (a) * 5, 1.3f);
    }
}

void SmittyVibeEditor::drawLamp (juce::Graphics& g, juce::Point<float> c, float r)
{
    const float b = juce::jlimit (0.0f, 1.0f, displayedBulb);
    const float glow = std::pow (b, 0.7f);

    // Halo on the panel
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffb347).withAlpha (0.38f * glow), c.x, c.y,
                                             juce::Colour (0xffffb347).withAlpha (0.0f), c.x, c.y + r * 2.1f, true));
    g.fillEllipse (c.x - r * 2.1f, c.y - r * 2.1f, r * 4.2f, r * 4.2f);

    // Chrome bezel
    juce::Path ring; ring.addEllipse (c.x - r - 9, c.y - r - 9, (r + 9) * 2, (r + 9) * 2);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 10, { 2, 4 }).drawForPath (g, ring);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f1e8), c.x - r, c.y - r, juce::Colour (0xff35302b), c.x + r, c.y + r, false));
    g.fillPath (ring);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (c.x - r - 2, c.y - r - 2, (r + 2) * 2, (r + 2) * 2);

    // Bulb glass lit by actual lamp state
    const auto hot  = juce::Colour (0xfffff3c4);
    const auto warm = juce::Colour (0xffff9a2e);
    const auto cold = juce::Colour (0xff2a1205);
    const auto core = cold.interpolatedWith (glow < 0.5f ? warm : hot, glow < 0.5f ? glow * 2.0f : (glow - 0.5f) * 2.0f);
    g.setGradientFill (juce::ColourGradient (core, c.x, c.y,
                                             cold.interpolatedWith (warm, glow * 0.7f).darker (0.5f), c.x, c.y + r, true));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);

    // Filament
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    juce::Path fil;
    fil.startNewSubPath (c.x - r * 0.32f, c.y + r * 0.35f);
    fil.lineTo (c.x - r * 0.32f, c.y - r * 0.15f);
    fil.quadraticTo (c.x, c.y - r * 0.5f, c.x + r * 0.32f, c.y - r * 0.15f);
    fil.lineTo (c.x + r * 0.32f, c.y + r * 0.35f);
    g.strokePath (fil, juce::PathStrokeType (1.4f));

    // Glass specular
    juce::Path spec;
    spec.addArc (c.x - r * 0.82f, c.y - r * 0.82f, r * 1.64f, r * 1.64f, -pi * 0.85f, -pi * 0.2f, true);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.strokePath (spec, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void SmittyVibeEditor::paint (juce::Graphics& g)
{
    drawPanel (g);

    // --- Title block
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.setFont (laf.script (60.0f));
    g.drawText ("SmittyVibe", 49, 33, 420, 70, juce::Justification::centredLeft);
    g.setColour (brass.brighter (0.25f));
    g.drawText ("SmittyVibe", 46, 30, 420, 70, juce::Justification::centredLeft);

    g.setColour (ink.withAlpha (0.85f));
    g.setFont (laf.label (11.5f, 0.32f));
    g.drawText ("PHOTOCELL PHASE MODULATOR", 52, 92, 420, 16, juce::Justification::centredLeft);

    g.setColour (brass.withAlpha (0.6f));
    g.drawLine (52, 114, kW - 52.0f, 114, 1.0f);

    // --- Preset bar
    g.setColour (ink);
    g.setFont (laf.label (10.5f, 0.3f));
    g.drawText ("PRESET", presetPlate.withY (presetPlate.getY() - 18).withHeight (16), juce::Justification::centred);
    g.setColour (juce::Colour (0xff0d0905));
    g.fillRoundedRectangle (presetPlate.toFloat(), 3.0f);
    g.setColour (brassDark);
    g.drawRoundedRectangle (presetPlate.toFloat(), 3.0f, 1.0f);
    g.setColour (juce::Colour (0xffffc86a));
    g.setFont (laf.serif (14.0f, true));
    g.drawText (proc.getProgramName (proc.getCurrentProgram()) + (proc.isPresetModified() ? " *" : ""),
                presetPlate.reduced (6, 0), juce::Justification::centred);

    // --- Lamp
    const juce::Point<float> lampC (100.0f, kKnobY - 2.0f);
    drawLamp (g, lampC, 36.0f);
    g.setColour (ink);
    g.setFont (laf.label (11.5f, 0.3f));
    g.drawText ("LAMP", juce::Rectangle<float> (120, 16).withCentre ({ lampC.x, 306.0f }).toNearestInt(), juce::Justification::centred);

    // --- Knob captions + readouts
    struct K { juce::Slider* s; const char* name; float x; };
    const bool syncOn = syncButton.getToggleState();
    for (auto k : { K { syncOn ? &divisionKnob : &speed, syncOn ? "RATE" : "SPEED", 235.0f },
                    K { &intensity, "INTENSITY", 355.0f },
                    K { &stereo, "STEREO", 475.0f }, K { &volume, "VOLUME", 595.0f } })
    {
        g.setColour (ink);
        g.setFont (laf.label (12.5f, 0.3f));
        g.drawText (k.name, juce::Rectangle<float> (120, 16).withCentre ({ k.x, 306.0f }).toNearestInt(), juce::Justification::centred);

        // readout plate
        const auto plate = juce::Rectangle<float> (78, 20).withCentre ({ k.x, 330.0f });
        g.setColour (juce::Colour (0xff0d0905));
        g.fillRoundedRectangle (plate, 3.0f);
        g.setColour (brassDark);
        g.drawRoundedRectangle (plate, 3.0f, 1.0f);
        g.setColour (juce::Colour (0xffffc86a));
        g.setFont (juce::Font (juce::FontOptions ("Menlo", 12.0f, juce::Font::plain)));
        // The slider text already carries its unit (Hz / dB / degree sign).
        const juce::String txt = k.s->getTextFromValue (k.s->getValue());
        g.drawText (txt, plate.toNearestInt(), juce::Justification::centred);
    }

    // --- Mode switch labels
    const bool vib = modeSwitch.getToggleState();
    g.setFont (laf.label (12.0f, 0.3f));
    g.setColour (vib ? ink.withAlpha (0.45f) : brass.brighter (0.5f));
    g.drawText ("CHORUS", juce::Rectangle<float> (100, 16).withCentre ({ 705.0f, 168.0f }).toNearestInt(), juce::Justification::centred);
    g.setColour (vib ? brass.brighter (0.5f) : ink.withAlpha (0.45f));
    g.drawText ("VIBRATO", juce::Rectangle<float> (100, 16).withCentre ({ 705.0f, 298.0f }).toNearestInt(), juce::Justification::centred);

    // --- Footer
    g.setColour (brass.withAlpha (0.6f));
    g.drawLine (52, 366, kW - 52.0f, 366, 1.0f);
    g.setColour (ink.withAlpha (0.75f));
    g.setFont (laf.serif (13.0f, false).italicised());
    g.drawText ("Smith Multimedia", 52, 372, 300, 20, juce::Justification::centredLeft);
    g.setFont (laf.label (10.5f, 0.3f));
    g.drawText ("MODEL SV-1  \xE2\x80\xA2  ALL-PASS x4  \xE2\x80\xA2  LDR SWEEP", juce::Rectangle<int> (kW - 52 - 380, 372, 380, 20),
                juce::Justification::centredRight);
}
