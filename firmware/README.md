# Firmware

**English** · [Français](README.fr.md)

| Sketch | Use |
| --- | --- |
| `test-modules` | Check the Atom, screen, servo board and servos one at a time, before building |
| `sesame-spider` | The full robot |

## Arduino settings

Install the **esp32** boards by Espressif (built with 3.3.13) and the libraries **M5Unified** (0.3.2 or newer), **Adafruit SSD1306** and **Adafruit GFX**.

| Tools menu | Value |
| --- | --- |
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| Flash Size | 8MB (64Mb) |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) |
| PSRAM | OPI PSRAM |
| Erase All Flash Before Sketch Upload | Disabled, so the robot keeps its leg trim |

**Before uploading:** switch the robot off and unplug the battery, then plug in USB.

**First upload refused?** Hold the Atom's side button for about 3 seconds until the green light shows, then try again.

**Black screen, and the board keeps restarting?** If the Serial Monitor shows `exceeds flash chip size 0x400000`, Flash Size was on 4MB. Set it back to 8MB and upload again. Check the whole table after you choose the port, just before uploading.

## Test the modules

With `test-modules` running, open the Serial Monitor and type `etat` (status), `bip` (beep), `micro` (records and plays back), `demo` (moves the servos), `90` (sends every servo to 90 degrees) or `stop`.

## First start

1. The robot creates a Wi-Fi network called **Sesame**. Its random 10-character code scrolls on the screen.
2. Join it, then open `http://192.168.4.1`. The user name is `sesame`, the password is the same code.
3. In the settings (« Réglages »), connect it to your home Wi-Fi. The robot is then at `http://sesame-robot.local`.
4. Slight lean on one leg? Open « Pattes, servos et Wi-Fi », put the robot in Stand, and trim with + and −.

## Useful to know

- **Servo pulses** are 500 to 2500 µs, for Miuzei MF90 servos. For others, change `MIN_US` and `MAX_US` in `servo-unit.h`.
- **Moves are tuned for this body.** On the original body, check them with the robot held up first.
- **The web page is generated.** `page-sesame.h` is built from `android-app` and `web` by `python tools/build-robot-page.py`. Do not edit it by hand.
