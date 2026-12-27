# CHOW Tape Model

A WCLAP port of [CHOW Tape Model](https://github.com/jatinchowdhury18/AnalogTapeModel) by Jatin Chowdhury (GPL-3.0, release
v2.11.4). It is not an official build.

Build: `scripts/build-port.sh ../chow-tape-model` in `circuit-forge`. It needs the submodules `Plugin/modules/chowdsp_utils` and
`Plugin/modules/RTNeural`, the latter with its own submodule `modules/xsimd`.

## What works

Tried by script in the kit's test page:

- knobs, tabs, power buttons, the tape speeds, the sync menus, and the menus for oversampling, hysteresis mode and mix group
- the scope with its levels and the two lights for wow and flutter, which get the module's values
- presets: the arrows and the menu, saving, saving again, deleting, loading from a file and saving to one, also after reopening
  the editor
- resizing, and loading a state while a menu, a dialog or a text field is open or a knob is being dragged
- presets, menus, states and the size while the host has stopped the audio
- 398 damaged states: the sound stays finite, and a good state loaded afterwards plays as usual

The editor was compared with pictures that the unchanged original drew natively.

## Sound

The built module was compared with the unchanged original, built natively for x86-64 with its own JUCE, the random generator's seed
fixed in both: 662 renders, among them every parameter at several values and moving, all presets, all hysteresis modes and four
sample rates.

- Where wow or flutter and degradation don't work together, the difference is about -140 dB.
- Where they do, it is about -60 dB, at most -48 dB. The original itself is that sensitive there: with its input changed by one
  part in ten million it differs from itself by the same amount in the same renders.

The original loads the networks of the STN mode on several threads, which can give two of them each other's place, so its STN mode
isn't the same each time. It was compared with a build that loads them one after the other, as the port does.

## What doesn't

- Presets are kept in a folder of the plugin's own. They are only kept between sessions if the host gives the plugin such a
  folder (not tested). "Go to Preset Folder" and "Choose Preset Folder" are left out, "Save Current Preset To File" is new.
- "Load Preset From File" also stores the preset in that folder, where the original only loads it. It replaces none: if there is
  another preset of that name, it becomes "Name 2".
- A mix group connects the instances that share a module's memory. Whether the plugins of a host do is up to the host.
- There is no automatic update, no switch for OpenGL, which the original shows only where OpenGL is available, and no log file.
- "View Source Code", "View User Manual" and the link in the title open a new tab. A native host may ignore it.
- As in the original, a preset is marked as changed (`*`) after loading a state if the oversampling or the mix group was another.

- The hysteresis mode NR8 with 16x oversampling needs more time than there is at 192 kHz, and nearly all of it at lower rates.
  Moving the speed or the gap of "Loss" at 192 kHz can cause dropouts: its filter is calculated on the audio thread, as in the
  original.
- The oversampling for "Offline" has no effect: the module isn't told when a host renders.

Not tested: the page in a native host, two instances in one mix group, long sessions.

## What was changed

- `CHOWTAPE_HEADLESS` leaves out the editor, the log and the settings: `module.wasm` plays and has no editor, `ui.wasm` holds a
  second processor that is only edited and shown. For the module, `shim/headless` has a small stand-in for foleys_gui_magic.
- `MixGroupsController`: a parameter that changes on the audio thread only leaves a mark. The main thread does the rest, which
  takes a lock and compares strings. The original does it at once.
- `PresetManager` has a folder of its own in the web editor, as on iOS. Files with any case of the extension are found, broken
  ones and those of the author's other plugins are left out, and a preset gets a legal file name while the menu shows its real one.
- `WebPresetsComp.h` is the preset menu without dialogs that block.
- A value in a preset that is no finite number becomes the parameter's default. The original takes it as it is.
- `LossFilter` calculates the head bump's coefficients without allocating, `HysteresisSTN` loads its networks without threads.
- Fixed, as the original has them, too: `CompressionProcessor` wrote 8 bytes behind its buffers at odd block sizes. RTNeural
  read a sixth input and weight behind the five of the STN mode, which now are 0. `LossFilter` kept its filters' state when the
  sample rate or block size changed.
- A sample at the input that is no finite number counts as 0, and none is louder than 100 dBFS. In the original such a sample
  silences the plugin for good. `reset()` clears all filters. It leaves the delays, which hold more than 80 MB.
- The hysteresis is stopped when it runs away towards negative values, too. The original only looks for positive ones, and then
  stays at about +28 dBFS, also after its settings are back at their defaults.
- The menus of the bottom bar open above it, a page has no room below.
- The editor is built with a newer foleys_gui_magic, in `foleys_gui_magic`. Its `CHANGES.md` says what was changed there.
- `CMakeLists.txt` changes a few lines of chowdsp_utils in copies, for JUCE 8 and WebAssembly. xsimd uses its SSE4.1 code, with
  Emscripten's headers for it.

## Licences in the source tree

- The plugin is under GPL-3.0, and JUCE is under AGPL-3.0, so the bundle as a whole is too.
- The submodule `Plugin/modules/foleys_gui_magic` is free for non-commercial projects only and isn't used. The build has ffAudio's
  version of July 2023, which is under the BSD 3-clause licence, and nothing of the fork that CHOW Tape Model uses.
