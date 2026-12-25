# FINAL CUT programs on Android

`new-app.sh` makes the Android files for a program that uses FINAL CUT. The
source code of the program needs no changes.

    cd my-program
    /path/to/finalcut-sdl3/android/new-app.sh -n "My Program" -i org.example.myprogram src/*.cpp
    ANDROID_HOME=/path/to/sdk sh android/build.sh

The result is `android/build/myprogram.apk`. `new-app.sh -h` shows the other
options, such as the icon and the orientation.

You need clang, cmake, ninja, a JDK, zip, git and the Android SDK with the NDK
(or the stand-in tools). The first build downloads SDL and SDL_ttf to
`~/.cache/finalcut-android`. With ccache installed, other apps build faster.

## After that

The folder `android` belongs to your program: change it and commit it.
`new-app.sh` is only needed once.

- `app.cmake`: source files, header folders, font size, orientation
- `AndroidManifest.xml`: name, version, permissions. Raise `versionCode` for
  every update.
- `data/`: make this folder for files that your program reads. They are copied
  to the folder where the program starts, unless they are already there.
- `res/mipmap-xxxhdpi/ic_launcher.png`: the icon

The program starts in its own private folder, which is also `$HOME`. What it
writes there stays until the app is removed.

## Signing key

The first build makes a key in `~/.config/finalcut-android` and uses it for all
your apps. Keep a copy: Android only accepts an update with the same key.

## Good to know

- A phone in portrait has about 35 to 50 columns. Use `getDesktopWidth()` to
  fit a dialog, or a smaller font size.
- The on-screen keyboard opens for FLineEdit and FTextEdit only. Give a program
  that uses single keys some buttons as well.
- The back button of Android works as Escape.
- Other libraries, such as curl or ncurses, are not available: add their source
  files, or use what Android has.
