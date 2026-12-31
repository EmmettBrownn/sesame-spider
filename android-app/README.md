# Android app

Drives the robot, starts the moves and faces, and holds the voice conversation. The interface is in French. Android 11 or newer.

## Build it

You need JDK 17 and the Android SDK (platform 36). Open this folder in Android Studio, or run:

```sh
gradle assembleDebug
adb install app/build/outputs/apk/debug/app-debug.apk
```

For a signed release, create your own key and never commit it:

```sh
export SESAME_KEYSTORE=/path/to/your-key.p12
export SESAME_KEYSTORE_PASSWORD=...
export SESAME_KEY_ALIAS=sesame
gradle assembleRelease
```

## Use it

1. Put the phone on the same Wi-Fi as the robot.
2. In « Réglages », type the 10-character code that scrolls on the robot's screen.
3. To talk, add your own Google API key there too.

Both are encrypted on the phone. The robot itself uses plain HTTP, so keep it on a network you trust. Only one app or page can hold the conversation at a time.

## Edit the interface

The interface is plain HTML, CSS and JavaScript in `app/src/main/assets/www`. Open `index.html` in a browser to try it with a simulated robot. The robot's own web page uses the same files: after a change, run `python tools/build-robot-page.py` from the repository root and flash the firmware again.
