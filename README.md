# Ricochet — Physics-based drum machine and VST3 sequencer

Throw a ball to start a beat. Collisions trigger synthesized drums on a sixteenth-note grid. Add a trigger zone or change gravity to reshape the rhythm.

**[Play in your browser](https://bb82dabn.github.io/ricochet/)** · [Download VST3 for Windows or Linux](https://github.com/bb82dabn/ricochet/releases/latest) · [Build the plug-in](plugin/README.md)

[![Drag and release to launch](docs/play-guide.svg)](https://bb82dabn.github.io/ricochet/)

Other instruments by Brian Bouchard · [LaserHarp](https://github.com/bb82dabn/laserharp) · [Theremouse](https://github.com/bb82dabn/theremouse)

## Table of Contents

- [Install](#install)
- [Usage](#usage)
- [How to Play](#how-to-play)
- [VST3 Plugin](#vst3-plugin)
- [Features](#features)
- [Tech Stack](#tech-stack)
- [Contributing](#contributing)
- [License](#license)

## Install

Requires [Node.js](https://nodejs.org/) (v16 or later).

```bash
git clone https://github.com/bb82dabn/ricochet.git
cd ricochet
npm install
```

## Usage

```bash
npm start
```

Open [http://localhost:5963](http://localhost:5963) in a modern browser.

The port can be changed with the `PORT` environment variable:

```bash
PORT=3000 npm start
```

## VST3 Plugin

A native VST3 plugin source tree lives in [`plugin/`](plugin/) and is built with JUCE + CMake for Windows and Linux. See [`plugin/README.md`](plugin/README.md) for build instructions. The plugin runs a native physics engine, generates six synthesized drum voices, and quantizes collisions to either an internal BPM or the DAW transport.

## How to Play

1. **Throw balls** -- click and drag to slingshot a ball; release velocity sets the launch speed
2. **Place trigger zones** -- switch to Zone mode and drag to create rectangular regions that play a drum sound when a ball passes through
3. **Right-click** to remove balls or zones
4. **Adjust physics** -- use the gravity, bounce, and friction sliders to change ball behavior
5. **Change sounds** -- pick from kick, snare, hi-hat, clap, tom, or rimshot for new zones
6. **Randomize** -- one click generates a random arrangement of zones and balls for instant generative rhythms
7. **Set the tempo** -- BPM slider (60--200) controls the quantization grid
8. **Keep your setup** -- BPM, physics, sound, and mode settings persist across refreshes

## Features

- **Tempo-quantized collisions**: sounds snap to a 16th-note grid at the current BPM
- **6 synthesized drum sounds**: kick, snare, hi-hat, clap, tom, rimshot -- velocity-sensitive
- **Full physics simulation**: gravity, friction, elastic bounce, wall and ball-to-ball collisions
- **Trigger zones**: place rectangular regions that fire a specific sound on ball contact
- **Psychedelic visuals**: glowing radial-gradient balls, fading trail particles, expanding ripple rings on impact, slow global hue rotation, beat-synced background pulse
- **Real-time controls**: BPM, gravity, bounce, friction, sound type, interaction mode
- **Shared neon HUD interface** matching the Theremouse and LaserHarp creative-audio instruments
- **Settings persistence**: BPM, physics sliders, selected sound, and mode restore after refresh
- **Touch support**: works on mobile and tablet
- **Randomize button**: instant generative drum patterns

## Tech Stack

| Layer | Technology |
|-------|-----------|
| Server | Node.js, Express |
| Client | Vanilla JavaScript (no framework, no bundler) |
| Audio | Web Audio API (synthesized, no samples) |
| Visuals | Canvas 2D with composite blending |

## Contributing

This is a personal project. Not accepting contributions at this time.

## License

[MIT](https://opensource.org/licenses/MIT) &copy; Brian Bouchard
