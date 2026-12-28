# Retro Homebrew Prototypes

A collection of work-in-progress games and experiments for Sega retro hardware:
Sega Master System, Mega Drive / Genesis, and Sega 32X.

Most projects in this repository do not have their own GitHub repository or
itch.io page yet. Each prototype is kept here until it is ready for a proper
standalone release.

Prebuilt ROM images are included where available. Check each project for
controls, build instructions, known limitations, and emulator / hardware testing
status.

## Projects

| Project | Platform | Prototype |
| --- | --- | --- |
| [BOUNDWELL](bound-well-sms/) | Sega Master System | Bounce-exploration game with 16 rooms |
| [Brinewing](brine-wing-sms/) | Sega Master System | Vertical shooter with seven seas and bosses |
| [Cinderwell](cinder-well-sms/) | Sega Master System | Prerendered roguelite and choose-your-own-adventure |
| [Deep Vector 3-D](deep-vector-3D-sms/) | Sega Master System | 3-D tunnel shooter with stereoscopic 3-D modes |
| [EMBER SHELL](ember-shell-sms/) | Sega Master System | Prerendered 3-D platformer with stages and bosses |
| [HAVOC HELIX](havoc-helix-md/) | Mega Drive / Genesis | High-speed circuit racer built with SGDK |
| [Hollow Meridian 32X](hollow-meridian-32x/) | Sega 32X | Real-time 3-D hover-tank action |
| [Hollow Meridian](hollow-meridian-md/) | Mega Drive / Genesis | 16-bit hover-tank action remake |
| [KILNSTRIDERS](kiln-striders-sms/) | Sega Master System | Arena fighting with four mechs and a boss |
| [Leviadrift](leviadrift-sms/) | Sega Master System | Two-way scrolling shooter against drifting space beasts |
| [Monsoon Lance](monsoon-lance-sms/) | Sega Master System | 3-D polygon rotorcraft shooter |
| [STORMLAMP RUN](stormlamp-run-sms/) | Sega Master System | Interactive animated-film action game |
| [Tideline GT](tideline-gt-md/) | Mega Drive / Genesis | Streamed branching coastal racer |
| [Viaduct Zero](viaduct-zero-sms/) | Sega Master System | Vertical road shooter |
| [Volt Orchard](volt-orchard-pinball-sms/) | Sega Master System | Four-table pinball collection |
| [VOLTA GORGE 32X](volta-gorge-md/) | Sega 32X | Real-time 3-D air racer |

## Play a ROM

1. Choose a project and open its README.
2. Use the included `.sms`, `.md`, `.bin`, or `.32x` file with an emulator that
   supports that platform.
3. For Sega 32X projects, use an emulator or hardware setup with 32X support.
4. Follow the project-specific controls and testing notes.

ROMs are provided for experimentation and testing. They may contain incomplete
features, debug behavior, save-format changes, or limitations that are not
documented elsewhere.

## Build from source

Building requirements and commands differ significantly by project. Typical
toolchains include:

- SDCC and devkitSMS for Sega Master System projects
- SGDK for Mega Drive / Genesis projects
- 32XDK / Sega 32X toolchains for 32X projects
- GCC or G++, Python 3, and Python packages used by each project's asset pipeline

Run the build instructions in the individual project README. Do not assume a
single Makefile or dependency set applies to every project.

For example:

```sh
cd leviadrift-sms
make
```

## Repository layout

- `<project>-sms/` - Sega Master System prototypes
- `<project>-md/` - Mega Drive / Genesis prototypes
- `<project>-32x/` - Sega 32X prototypes
- `src/` - game code
- `tools/` - asset generators and build utilities
- `gen/`, `build/`, or `out/` - generated or build output, where used
- `tests/` - project-specific automated or emulator tests

Project layouts vary; individual READMEs describe the relevant source files,
ROM outputs, and rebuild process.

## Status and compatibility

These are prototypes. Testing is uneven and is documented independently in
each project. In particular:

- Many builds have been tested only in one emulator.
- Real-hardware compatibility is not guaranteed.
- PAL timing, audio, battery save behavior, and flash-cart support vary.
- ROM and save formats may change without migration support.

Read the "Build", "Test", or "Not verified" sections in a project before relying
on a prototype.

## License and attribution

Licensing and third-party assets are project-specific. Review the README and
source files for any credits or restrictions in the project you intend to use.
There is no single umbrella license for every ROM or asset in this repository
unless a project explicitly provides one.
