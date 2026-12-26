# Sylve

**A room full of hardware, in one free Windows app.** Drums, bass, chords, melody, drones, a sampler, master effects, modulation and visuals: 21 machines that play together, on one clock and one scale.

You play it like hardware: the machines have their own knobs, patterns and scenes, and you build the track live, by hand, with an Ableton Push 1, a Launch Control XL 3, or just the mouse.

![Sylve with a session playing](sylve/app/images/sylve.png)

### [Download Sylve for Windows](https://github.com/W33DPurple/sylve/releases/latest)

Take the file that ends in `-windows.zip`. Free, open source, no account, nothing to install.

[Watch it play](https://www.youtube.com/@sylvemachines) · [The 21 machines, one by one](sylve/app/MACHINES.md) · [Lire en français](sylve/app/README-FR.md)

## Your first sound, in one minute

1. Unzip the whole folder and open `Sylve.exe`.
2. Click **FORÊT** on the left, then **KIT** > **Kit + pattern**, and pick one.
3. Press **Space**. The drums play.
4. Click **RACINE**, then **GEN**: a bass line. Click GEN again for another one.
5. Click **CANOPÉE**, then **GEN**: chords. Then **CHANT**, **GEN**: a melody over them.

Then mute something, wait eight bars, and bring it back. You are playing live.

No sound? `SETTINGS`, first line: choose your sound card. The `Guide.html` in the folder begins with ten short lessons made for the mouse, and has a chapter for every machine: how to start, and a few things to try.

## If Windows shows a blue warning

"Windows protected your PC" appears because the program is not signed: a signing certificate costs money every year, and Sylve is free. Click **More info**, then **Run anyway**. If you would rather check first: `SHA256.txt` on the download page lets you verify your file, and all the source code is here.

## What is in the room

| | |
| --- | --- |
| **FORÊT** | Drums: eight tracks, kits with their patterns, probability, fills |
| **RACINE**, **SPORE** | Basses, from sub to acid |
| **CANOPÉE** | Two polyphonic synths and the morph between them, chords, arpeggios |
| **CHANT** | Writes melodies that follow the chords |
| **ROSÉE**, **POLLEN**, **SOURCE**, **BRUME**, **FRICHE**, **LIANE**, **ÉPINE** | Percussion that never quite repeats, grains, voices, drones, textures |
| **ATELIER**, **LISIÈRE** | Wavetable sound design, and four tracks to play what you made |
| **RÉCOLTE**, **GRAINE** | Live looping and sampling |
| **ORAGE**, **ÉCORCE** | Effects and transitions on the whole mix, mastering |
| **SÈVE**, **SENTIER** | What moves the rest: modulation, and the shape of the evening |
| **LUCIOLE** | Visuals that follow the music |

![The drum machine](sylve/app/images/foret.png)

- **Everything stays in time and in key.** You cannot fall out of the scale by accident.
- **GEN and MUTATE** write a pattern, then variations of it. ANCHOR takes you back.
- **What you play is kept.** The last twenty minutes can be replayed, edited and turned into a song. `K` saves what you have just played, even if you were not recording.
- **Recording machine by machine**, one WAV each, lined up.
- **Any machine can move another one**: click LINKS, choose a source, click a setting.

![A link between two machines](sylve/app/images/links.png)

## What you need

- Windows 10 or 11, 64-bit.
- A processor with AVX2: Intel since 2013, AMD since 2015.
- No controller. An Ableton Push 1 and a Novation Launch Control XL 3 are recognised when plugged in.

Not in Sylve: it does not load VST plugins, and there is no Mac or Linux version.

## How AI was used

Sylve was vibe-coded: more than half a million lines of C++, written with Claude, Anthropic's AI model, on top of VCV Rack's open engine (another 600,000 lines, with its libraries, written by people). I choose what the machines do, play them on real controllers, and send back what sounds wrong until it is right. The sounds supplied are synthesised by our own tools; the music in the videos is played with Sylve.

If that bothers you, now you know. If you are curious, the code is all here.

## Privacy

Sylve sends nothing by itself. The FEEDBACK window sends what you wrote in it, the version and the machine on screen to a Google form that the author reads, and only when you click SEND. Ableton Link, off by default, talks to your local network.

Sessions, sounds and recordings are in `%LOCALAPPDATA%\Sylve`. To remove everything, delete the Sylve folder and that one.

## Tell me what is wrong

The **FEEDBACK** button at the top of the app (in the session menu on a small screen) needs no account. Or start [a discussion](https://github.com/W33DPurple/sylve/discussions) to talk about it, or [open an issue](https://github.com/W33DPurple/sylve/issues) for something broken. "I did not understand this screen" is a useful report.

## Build

See [`app/BUILDING.md`](sylve/app/BUILDING.md). The `-sources.zip` file of each release holds the exact sources of that program.

## Licence

GNU GPL version 3, with no warranty. Sylve is made from the code of [VCV Rack](https://github.com/VCVRack/Rack) 2.6.6 (GPLv3, © 2016-2023 VCV), modified; it is neither made nor endorsed by VCV. No VCV artwork is included: the panels, knobs and jacks are Sylve's own. The licences of all reused parts are in the `licences` folder.

No recording or ROM content of any instrument is included. Instrument names and brands belong to their owners and only say what a sound is inspired by; none of these makers is affiliated with Sylve. ASIO is a trademark and software of Steinberg Media Technologies GmbH.
