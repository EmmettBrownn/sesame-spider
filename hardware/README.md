# Hardware

**English** · [Français](README.fr.md)

## Parts list

| Part | Qty | Notes |
| --- | --- | --- |
| M5Stack Atom EchoS3R / VoiceS3R (C126-ECHO) | 1 | Brain, microphone, speaker, Wi-Fi |
| M5Stack Unit 8Servos (U165) | 1 | Its Grove cable and screw terminal are included |
| 5 V 8 A converter, DFRobot DFR0753 | 1 | 6 to 14 V input. The cradle is made for its exact size |
| MG90 type servo, 180 degrees | 8 | This robot uses Miuzei MF90. Must be the 180 degree version |
| 0.96 inch SSD1306 I2C OLED screen, 128 x 64 | 1 | Pins in the order GND, VCC, SCL, SDA |
| KCD1 rocker switch | 1 |  |
| Bambu Lab 14500 battery, 7.4 V 800 mAh, and its charger | 1 |  |
| XH2.54 lead that fits the battery plug | 1 | Never cut the battery's own plug |
| Male to female jumper wires, 10 cm | 4 | Screen to Atom |
| M2 x 6 mm self-tapping screws | about 40 | 4 in M2 x 8 are better for the cover clamps |
| Short screws from the servo bags, or M2.5 x 5 | 8 | Center of the servo shafts |
| Cyanoacrylate glue, thin wire, heat-shrink tubing |  |  |

The body fits these exact parts. Another board, converter or battery needs changes to the 3D source.

## Wiring

```
battery (7.4 V) -> plug -> switch -> converter VIN
battery (-)     -> plug -----------> converter GND
converter VOUT (5 V) -> servo board, 5 V input of the screw terminal
converter GND        -> servo board, GND of the screw terminal
servo board --- Grove cable --- Atom
screen --- 4 jumper wires --- Atom, sockets underneath
```

The servo board powers the Atom through the Grove cable. The screw terminal also has a 9 to 24 V input: **leave it empty, and never put 7.4 V on it or on the 5 V input.**

**Solder joints:** VIN, VOUT and two GND on the converter, plus the red wire between the battery plug and the switch. Measure 5 V at the converter output **before** you connect the servo board.

| Screen | Atom | |
| --- | --- | --- |
| VCC | 3V3 | 5-hole row, hole 1 |
| SDA | G5 | 5-hole row, hole 2 |
| SCL | G6 | 5-hole row, hole 3 |
| GND | GND | 4-hole row, last hole |

Count the holes from the side **opposite** the USB port. The names on the label do not line up with the holes. The hole next to GND is 5 V: nothing goes there.

**Servos on the board,** brown wire on the G side:

| CH0 | CH1 | CH2 | CH3 | CH4 | CH5 | CH6 | CH7 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| R1 | R2 | L1 | L2 | R4 | R3 | L3 | L4 |

L is the robot's left, R its right, seen from behind. 1 is a front shoulder, 2 a rear shoulder, 3 a front foot, 4 a rear foot.

## Printing

PLA, 15 % honeycomb infill, no brim. Printed on a Bambu Lab P1S. The file names give the color used here. For the cover, turn on "Avoid crossing walls" to limit strings.

| File | Part | Layer (mm) | Walls | Supports |
| --- | --- | --- | --- | --- |
| `body-shell_black.stl` | Body, with 3 support blocks built in | 0.20 | 3 | None. Pull the 3 blocks out of the battery bay with pliers |
| `cover_white.stl` | Cover | 0.16 | 3 | Tree, on build plate only, threshold 30 |
| `battery-hatch_white.stl` | Battery hatch | 0.20 | 3 | None |
| `cover-clamps-x2_white.stl` | 2 cover clamps | 0.20 | 6 | None |
| `atom-bridge_black.stl` | Atom bridge | 0.20 | 3 | None |
| `converter-cradle_black.stl` | Converter cradle | 0.20 | 3 | None |
| `servo-board-clamp.stl` | Servo board clamp | 0.20 | 3 | None |
| `eyes-and-spots_black.stl` | 4 eyes, 8 spots | 0.12 | 3 | None |
| `fangs_white.stl` | 2 fangs | 0.12 | 4 | None |
| `L1..L4, R1..R4 -v117.stl` | 8 leg parts, original project | see original | see original | [Original guide](https://github.com/dorianborian/sesame-robot/blob/main/hardware/printing/README.md) |

The shell still has four screw holes for the cover, in the tunnels underneath. They did not print cleanly and are not used: the two clamps hold the cover instead.

## Change the body

[`cad/spider_body.py`](cad/spider_body.py) draws every spider part except the converter cradle and the servo board clamp. Dimensions are at the top of each section, comments are in French.

```sh
pip install numpy scipy trimesh manifold3d shapely networkx
python spider_body.py out
```

The CAD files of the original robot, legs included, are in the [original repository](https://github.com/dorianborian/sesame-robot/tree/main/hardware/cad).
