![FINAL CUT](misc/logo/svg/finalcut-logo.svg)

# FINAL CUT with SDL3: text and graphical widgets

FINAL CUT is a C++ widget library. The same widgets run in two ways:

- **In a terminal** (TUI), as FINAL CUT always has.
- **In a desktop window** (GUI), with the SDL3 graphical backend. Start any program with `--sdl` and it opens a window instead.

Existing programs need no changes. The window uses a TrueType font, and it has themes that look like Motif, GTK, Windows 95, or the original FINAL CUT look. Themes can be switched while the program runs.

This repository is a fork of [wimstockman/finalcut](https://github.com/wimstockman/finalcut), which is based on [gansm/finalcut](https://github.com/gansm/finalcut). The terminal library is unchanged.

## Screenshots

The same program (the `ui` example) in the four included themes:

| finalcut | gtk |
|:--:|:--:|
| ![finalcut theme](doc/screenshots/theme-finalcut.png) | ![gtk theme](doc/screenshots/theme-gtk.png) |
| **motif** | **win95** |
| ![motif theme](doc/screenshots/theme-motif.png) | ![win95 theme](doc/screenshots/theme-win95.png) |

The `≡` menu at the top right of the window lists the installed themes. The current one is marked with `●`:

![Theme list in the menu](doc/screenshots/menu-theme-list.png)

## Features

- **Two outputs, one API:** terminal output and an SDL3 window, selected at start or with `FINALCUT_BACKEND=sdl`.
- **Themes:** four included themes, plus your own INI files. Each theme sets colors, bevels, frames, shadows, check boxes and radio buttons, and the font.
- **Switch at runtime:** choose a theme from the `≡` menu while the program runs.
- **Font and size:** a font file and size for the window, from the command line or from the menu. The window keeps its size; the number of columns and lines follows the new font.
- **Application menu (`≡`):** drawn by the backend at the top right of the window. It works with any program, including programs with their own menu bar. It offers Theme, Font, Size, and Quit.
- **Pixel graphics:** `FSdlCanvas` lets a widget draw with SDL inside its character cells.
- **Mouse and keyboard:** mouse clicks, drag, and wheel work as in the terminal. Keys come from the window.
- **Unicode:** UTF-8, full-width characters, and combining characters, as in the terminal library.

## Quick start

```sh
./ui --sdl                              # open the window
./ui --sdl --sdl-theme=motif            # with a theme
./ui --sdl --sdl-font-size=18           # a larger font
./ui --sdl --sdl-font=/path/font.ttf    # a font file
FINALCUT_BACKEND=sdl ./ui               # the same, from the environment
./ui                                    # the terminal, as before
```

| Option | Meaning |
|---|---|
| `--sdl` | Open the SDL3 window instead of using the terminal |
| `--sdl-theme=NAME` | Theme: `motif`, `gtk`, `win95`, `finalcut`, or a file |
| `--sdl-font=FILE` | Monospace font file of the window |
| `--sdl-font-size=POINTS` | Font size of the window |

The environment variables `FINALCUT_SDL_THEME`, `FINALCUT_SDL_FONT`, `FINALCUT_SDL_FONT_SIZE`, and `FINALCUT_SDL_GEOMETRY` do the same. The command line takes precedence over the environment, and the environment over the theme file.

## The `≡` menu

Click the `≡` at the top right of the window:

| Entry | What it does |
|---|---|
| `Theme ▸` | The installed themes. The current one is marked with `●` |
| `Font ▸` | `Default` and the installed monospace fonts |
| `Size ▸` | 10 to 28 points |
| `Quit` | Closes the main window (ends the program) |

A choice applies at once. The menu only works with the mouse.

## Themes

A theme is an INI file. The included themes are in `themes/`. A program can switch themes with `finalcut::FSdlOutput::changeTheme("gtk")` and list them with `getThemeNames()`. To make your own theme, copy one of the files, edit it, and put it in `~/.config/finalcut/themes/`. Then use `--sdl-theme=mytheme`.

See [the themes](doc/sdl3-themes.md) for the file format.

## Building

The SDL3 backend needs SDL3 and SDL3_ttf (3.2.0 or later). On Arch Linux or Artix:

```sh
sudo pacman -S --needed base-devel autoconf-archive sdl3 sdl3_ttf ttf-dejavu
autoreconf --install --force
./configure
make
sudo make install
```

`configure` reports `SDL3 graphical backend: yes` when it finds SDL3. Use `./configure --without-sdl3` for a terminal-only build, or `./configure --with-sdl3` to require SDL3.

## Documentation

- [The SDL3 backend](doc/sdl3-backend.md): how it works, options, the menu, limitations.
- [The SDL3 themes](doc/sdl3-themes.md): theme files, colors, styles, and switching themes.
- [FINAL CUT introduction](doc/introduction.md): how to use the widget library.
- [FAQ](doc/faq.md): common questions.

## Terminal library

FINAL CUT is a powerful and lightweight C++ library for [terminal-based applications (TUI)](https://en.wikipedia.org/wiki/Text-based_user_interface). It does not need external libraries such as [ncurses](https://invisible-island.net/ncurses/ncurses.html) and still offers [mouse](doc/mouse-control.md#title-bar-actions-on-mouse-clicks) support, [UTF-8](https://en.wikipedia.org/wiki/UTF-8) characters, full-width characters, and combining characters. Its class design was inspired by Qt. It has dialog boxes, push buttons, check boxes, radio buttons, input lines, list boxes, and status bars.

![Architecture of the sub-systems of a FINAL CUT application](doc/subsystem-architecture.svg)

## Upstream and contributing

Original FINAL CUT: [gansm/finalcut](https://github.com/gansm/finalcut). Report issues there for the terminal library. For the SDL3 backend, open an issue in this repository. [Contributing guidelines](Contributing.md).

## License

FINAL CUT is licensed under the GNU Lesser General Public License v3.0. See the [LGPL v3.0 license page](https://www.gnu.org/licenses/lgpl-3.0-standalone.html) for more details.
