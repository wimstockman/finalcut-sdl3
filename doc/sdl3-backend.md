SDL3 graphical backend
======================

FINAL CUT normally draws into a text terminal. The SDL3 backend opens a
normal desktop window instead (X11 or Wayland) and draws the same widgets
there with a TrueType font. Because the program now runs in a real window,
widgets can also show **pixel graphics** (`FSdlCanvas`).

Existing programs work without code changes. Start any FINAL CUT program with

```sh
./ui --sdl
# or
FINALCUT_BACKEND=sdl ./ui
```


How it works
------------

```
 widgets ──► FVTerm (virtual cell grid) ──► FOutput
                                              ├── FTermOutput  (terminal, unchanged)
                                              └── FSdlOutput   (SDL3 window, new)
```

* `FSdlOutput` is a second implementation of the existing `FOutput`
  interface. It renders the changed cells of the virtual terminal into a
  texture and shows it in an SDL window.
* SDL keyboard events become `FKey` values, injected with the new
  `FKeyboard::injectKey()`. Mouse events become xterm SGR mouse reports,
  passed to FINAL CUT's existing mouse parser, so double clicks, dragging
  and the wheel behave as in a terminal.
* Box drawing characters (U+2500–U+257F) and block elements
  (U+2580–U+259F) are drawn as rectangles, so frames, scroll bars and
  shadows join without gaps, whatever the font.
* Resizing the window resizes the virtual terminal, like resizing a
  terminal window.
* The FINAL CUT colour palette (`setColorPaletteTheme`) is applied, so
  programs look the way they do in a terminal with a redefinable palette.

Changes to existing files are small: two virtual hooks in `FOutput`
(`hasOwnEventSource()`, `processEvents()`), `FKeyboard::injectKey()`, the
backend choice in the `FVTerm` constructor, the `--sdl` option in
`FApplication` and the build files. Everything SDL-related is inside
`#if defined(F_HAVE_SDL3)`, and nothing changes when the option is not
used.


Building on Arch Linux / Artix
------------------------------

```sh
sudo pacman -S --needed base-devel autoconf-archive sdl3 sdl3_ttf ttf-dejavu
./build.sh            # or: autoreconf --install --force && ./configure && make -j$(nproc)
sudo make install     # optional
```

`configure` finds SDL3 automatically with pkg-config. At the end it prints

```
configure: SDL3 graphical backend: yes
```

Use `./configure --without-sdl3` to build without the backend. With
`--with-sdl3`, configure stops with an error if SDL3 is missing.


Running
-------

| Setting                         | Meaning                                           |
|---------------------------------|---------------------------------------------------|
| `--sdl`                         | Use the SDL3 window (command line option)         |
| `FINALCUT_BACKEND=sdl`          | Same, for all FINAL CUT programs                  |
| `FINALCUT_SDL_FONT=/path.ttf`   | Monospace font (default: `fc-match monospace`)    |
| `FINALCUT_SDL_FONT_BOLD=/path`  | Bold font (default: `fc-match monospace:bold`)    |
| `FINALCUT_SDL_FONT_SIZE=16`     | Font size in points (default: 14)                 |
| `FINALCUT_SDL_GEOMETRY=120x40`  | Start size in character cells (default: 80x25)   |
| `--sdl-font=FILE`               | Monospace font file (same as `FINALCUT_SDL_FONT`) |
| `--sdl-font-size=POINTS`        | Font size in points (same as `FINALCUT_SDL_FONT_SIZE`) |
| `--sdl-theme=NAME`, `FINALCUT_SDL_THEME=NAME` | Theme (see below)    |

The command line options override the environment variables, and the
environment variables override the theme file.

In program code, call `finalcut::FSdlOutput::enable()` **before** the
`FApplication` object is created.

HiDPI and desktop scaling are taken into account automatically. If a
character is not in the main font, SDL_ttf tries DejaVu Sans, Noto Sans
Symbols2 and Noto Sans CJK, if they are installed.


Themes
------

The look of the widgets in the window can be changed with a theme file
(Motif, GTK/Adwaita, Windows 95 and the original FINAL CUT look are
included):

```sh
./ui --sdl-theme=motif
```

See [sdl3-themes.md](sdl3-themes.md).


Application menu ("≡")
-----------------------

In the window, a small "≡" button sits at the top right of the first line.
The window draws and handles it itself, so it works with any program, also
with a program that has its own menu bar. Click it to open the menu:

| Entry        | What it does                                                   |
|--------------|----------------------------------------------------------------|
| `Theme ▸`    | The installed themes; the current one is marked with `●`        |
| `Font ▸`     | `Default` and the installed monospace fonts (from `fc-list`)   |
| `Size ▸`     | 10 to 28 points                                                |
| `Quit`       | Closes the main window (the program ends)                      |

A choice in `Theme ▸`, `Font ▸` or `Size ▸` applies at once. A submenu has a
`◂ Back` entry. Clicking anywhere else closes the menu.

The font and size change the whole window. The window keeps its size: the
number of columns and lines follows the new characters, and the layout of
the program adapts to it. The button uses the window font as well.

The menu exists only in the SDL window; in a terminal nothing changes.


Pixel graphics: FSdlCanvas
--------------------------

`FSdlCanvas` is a widget that reserves a rectangle of character cells and
fills it with your own drawing. Your draw function receives the
`SDL_Renderer` (already pointing to the canvas texture) and the size in
pixels:

```cpp
#include <SDL3/SDL.h>
#include <final/final.h>

finalcut::FSdlCanvas canvas{&dialog};
canvas.setGeometry (FPoint{2, 2}, FSize{40, 15});   // in cells
canvas.setDrawFunction
(
  [] (SDL_Renderer* renderer, int width, int height)
  {
    SDL_SetRenderDrawColor (renderer, 255, 200, 0, 255);
    SDL_RenderLine (renderer, 0, 0, float(width), float(height));
  }
);

// Later, e.g. from a timer, to animate:
canvas.updateCanvas();
```

The canvas lives in normal character cells of the virtual terminal. A menu,
dialog or window shadow that covers part of it hides (or darkens) exactly
those cells, and moving the dialog moves the picture with it.

Build a program that uses SDL calls with:

```sh
g++ -std=c++14 myprog.cpp -o myprog $(pkg-config --cflags --libs finalcut sdl3)
```

In a terminal, `FSdlCanvas` shows a placeholder text instead
(`setPlaceholderText()`). Use `FSdlCanvas::isGraphicsAvailable()` to check
which mode is active.

The example `examples/sdl-graphics.cpp` shows an animated canvas with a
second window you can drag over it:

```sh
cd examples && ./sdl-graphics --sdl
```


Known limitations (proof of concept)
------------------------------------

* Programs that call terminal functions of `FTerm` directly (for example
  `FTerm::setPalette()` in `background-color.cpp`) do not affect the SDL
  window. Use `FOutput`/`FVTerm::getFOutput()` instead.
* `--newfont` and `--vgafont` (special graphics fonts of the Linux
  console) are not supported in the window.
* No clipboard integration yet (FINAL CUT's internal clipboard works).
* The text cursor does not blink.
* The "≡" menu covers the top right of the first line, and it works with
  the mouse only.
* A larger font gives fewer columns and lines in the same window.
* Images: draw them with SDL (for example a texture from `SDL_LoadBMP()`,
  or `SDL_image` for PNG/JPEG) inside the canvas draw function.
* `final/Makefile.gcc` and `final/Makefile.clang` (hand-written makefiles)
  do not include the SDL files. Use the autotools build.
