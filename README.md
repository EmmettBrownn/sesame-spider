# Sesame Spider

**English** · [Français](README.fr.md)

A little white and black jumping spider that walks, dances to your music and talks with you. It is a modified version of the [Sesame Robot](https://github.com/dorianborian/sesame-robot) by [Dorian Todd](https://www.doriantodd.com/), with a new body, plug-in electronics and a voice.

<p align="center">
  <img src="docs/images/front.jpg" width="49%" alt="The robot from the front, face lit on its small screen">
  <img src="docs/images/walking.gif" width="45%" alt="The robot walking on a carpet">
</p>

## What is different from the original Sesame

| | Original Sesame | Sesame Spider |
| --- | --- | --- |
| **Body** | Cat-like cover, or the other covers | New spider shell and cover, battery hatch with one screw |
| **Electronics** | Hand-wired board or custom PCB | M5Stack modules that plug together, 5 solder joints on the converter |
| **Voice** | Voice control through a separate Python app | Microphone and speaker inside the robot, live conversation with Google Gemini |
| **Dance** | Fixed dance | Listens to the music, finds the tempo, dances until the music stops |
| **Moves** | Walking and emotes | The same, plus menace, stalk, wave, moonwalk, drum roll and hip sway |
| **Control** | Web page on the robot | New web page, and an Android app with the same interface |
| **Safety** | Shared default Wi-Fi password | Random code created by each robot, a STOP that interrupts every move, walking that stops by itself |

The legs, the faces and the walking gait come from the original project.

## Status

This is one person's hobby build, shared as is. There is one robot so far.

| Part | State |
| --- | --- |
| Body, legs, walking, original moves | Built and working on the real robot |
| Voice conversation | Working on the real robot |
| Dancing to music | First version tried on the real robot. The continuous version in this repository is **not yet confirmed on hardware** |
| New moves, choice of voices, new web page, Android app 1.1 | Tested on a computer only, **not yet confirmed on hardware** |
| Battery level | An estimate, never compared with a real measurement |

The interface, the voice instructions and the code comments are in **French**. Translations are welcome.

## Build one

1. **Buy the parts:** [parts list and wiring](hardware/README.md).
2. **Print the body:** 9 files for the spider and 8 legs from the original project, [settings here](hardware/README.md#printing).
3. **Flash the firmware:** [Arduino settings](firmware/README.md). Do this before you mount the legs.
4. **Assemble it:** [illustrated build guide](docs/build-guide.md), 13 steps. There is also an [interactive 3D guide](docs/guide-3d/index.html) in French: download the repository and open the file in a browser.
5. **Optional:** [build the Android app](android-app/README.md).

> [!WARNING]
> This robot uses a lithium battery. Never connect the 7.4 V battery directly to the servo board or to the Atom: it must go through the 5 V converter. Never plug in USB and the battery at the same time. Take the battery out to charge it, and stay in the room.

## Talking with Sesame

Conversation uses the Gemini Live API, so it needs an internet connection and **your own Google API key**. Google's prices and limits apply, and what the microphone hears during a conversation is sent to Google. The key is typed in the app or the web page and stays on your device. It is never stored in the robot or in this repository.

<p align="center"><img src="docs/images/app.png" width="90%" alt="Four screens of the app: drive, moves, talk and voices"></p>

## What is in this repository

| Folder | Contents |
| --- | --- |
| [`firmware/`](firmware/README.md) | Robot firmware, and a small sketch to test the modules one by one |
| [`hardware/`](hardware/README.md) | Parts list, wiring, STL files, parametric source of the body |
| [`android-app/`](android-app/README.md) | Android app. Its web files are also the robot's web page |
| `web/` | Extra files used only by the robot's web page |
| `tools/` | Script that packs the web page into the firmware |
| `docs/` | Build guides and pictures |

## Credits and license

- **Original robot:** [Sesame Robot Project](https://github.com/dorianborian/sesame-robot) by Dorian Todd, Apache License 2.0. If you like this robot, go and star the original.
- **Spider body, M5Stack version, voice, dance and app:** [EmmettBrownn](https://github.com/EmmettBrownn), made with the help of Claude (Anthropic).

Released under the [Apache License 2.0](LICENSE), like the original. [NOTICE](NOTICE) lists what comes from where and what was changed. This is an unofficial project, not affiliated with Dorian Todd, M5Stack, Google or Bambu Lab.
