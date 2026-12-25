# Sylve

A Windows app for playing electronic music live: 21 machines (drums, bass, chords, melody, drones, sampler, master effects,
modulation, visuals…) on one clock and one scale, with a mixer, scenes, an arrangement that keeps what you just played, and
recording machine by machine.

Play it with the mouse, an **Ableton Push 1** and a **Novation Launch Control XL 3**. No controller is required.

_En français : la notice et le guide sont aussi fournis en français (`LISEZMOI-FR.txt`, `Guide-FR.html`)._

## Install

1. Download `Sylve-1.0-windows.zip` and unzip all of it.
2. Open `Sylve.exe`. Nothing else to install.
3. No sound? `SETTINGS`, first line: choose the sound card.

You need 64-bit Windows 10 or 11 and a processor with AVX2 (Intel from 2013, AMD from 2015, or newer). The program is not
signed, so Windows may show a warning. `SHA256.txt` lets you check the file you downloaded.

- `README.txt`: the essentials on one page, with your first sound in a minute.
- `Guide.html`: every machine, its pages and its gestures.

Sessions, sounds and recordings go to `%LOCALAPPDATA%\Sylve`. To remove everything, delete the Sylve folder and that one.
Sylve sends nothing to the Internet; only Ableton Link sync, off by default, talks to the local network.

## Build

See [`app/BUILDING.md`](sylve/app/BUILDING.md). `Sylve-1.0-sources.zip` holds the exact sources of the published program.

## Licence

GNU GPL version 3, with no warranty. Sylve is made from the code of [VCV Rack](https://github.com/VCVRack/Rack) 2.6.6
(GPLv3, © 2016-2023 VCV), modified; it is neither made nor endorsed by VCV. No VCV artwork is included: the panels, knobs and
jacks are Sylve's own. The licences of all reused parts are in the `licences` folder.

The sounds supplied are synthesised by our own tools (`tools/`); no recording or ROM content of any instrument is included.
Instrument names and brands belong to their owners and only say what a sound is inspired by; none of these makers is
affiliated with Sylve. ASIO is a trademark and software of Steinberg Media Technologies GmbH.
