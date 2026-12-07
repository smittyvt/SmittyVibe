# SmittyVibe — Smith Multimedia

Vintage Uni-Vibe style photocell phase modulator (AU / VST3 / Standalone).
Controls: Speed, Intensity, Stereo Phase, Volume, Chorus/Vibrato lever. The lamp glows with the DSP's real bulb state. Double-click a knob to reset it.

## Build on macOS (Xcode command line tools + CMake: `brew install cmake`)
    cmake -B build -G Xcode
    cmake --build build --config Release
AU is copied to ~/Library/Audio/Plug-Ins/Components/SmittyVibe.component
Validate: `auval -v aufx Smvb Smmm`
Then in Logic: Audio FX > Audio Units > Smith Multimedia > SmittyVibe.

## Tempo sync
Click SYNC above the Speed knob: the knob becomes RATE and steps through note values
(2/1 down to 1/16T; "." = dotted, "T" = triplet). While the host is playing, the lamp
phase locks to the song position; when stopped it free-runs at the host tempo.

## License
SmittyVibe is free software: Copyright (C) 2026 Smith Multimedia, licensed under the
GNU Affero General Public License v3.0 (see `LICENSE`, SPDX: `AGPL-3.0-only`).

It is built with the [JUCE framework](https://juce.com), which is used here under its
AGPLv3 option and is downloaded at build time (it is not included in this repository).
Anyone who distributes a built plugin must make the complete corresponding source
available under the same license.

The "Uni-Vibe" name is a trademark of its respective owner; SmittyVibe is an independent
design inspired by the classic univibe effect and is not affiliated with or endorsed by
them. VST is a registered trademark of Steinberg Media Technologies GmbH. Audio Units is
a trademark of Apple Inc.
