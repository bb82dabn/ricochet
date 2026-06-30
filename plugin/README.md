# Ricochet VST3

Native VST3-only port of the browser Ricochet instrument.

## Build

Requirements:

- CMake 3.22+
- C++17 compiler
- Internet access on the first configure so CMake FetchContent can clone JUCE

```bash
cmake -S plugin -B plugin/build -DCMAKE_BUILD_TYPE=Release
cmake --build plugin/build --config Release
```

Override the JUCE version with `-DJUCE_GIT_TAG=8.0.0` if you need a different commit.

## Controls

- Click and drag in the play area to throw balls that bounce and trigger drum sounds.
- Switch to Zone mode and drag to place rectangular trigger zones for a specific drum sound.
- Right-click to remove a ball or zone.
- BPM, gravity, bounce, friction, reverb, output gain, sound, and mode are DAW parameters.
- Use the "Use Host Tempo" toggle to lock the physics/drum grid to the DAW transport or run from the BPM slider.
