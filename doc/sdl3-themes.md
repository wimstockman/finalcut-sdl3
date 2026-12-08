Themes for the SDL3 backend
===========================

In the SDL3 window, a theme file changes how FINAL CUT widgets look:
colors, 3D bevels, outlines, gradients, rounded corners, real check boxes
and radio buttons, and the font. Widgets keep their size and position on
the character grid; only the painting changes. Existing programs need no
code changes.

Four themes are included:

| Theme      | Look                                                  |
|------------|-------------------------------------------------------|
| `motif`    | Motif/CDE: grey-blue, raised and sunken bevels, black focus frame, diamond radio buttons |
| `gtk`      | GTK/Adwaita (light): flat, thin borders, rounded corners, blue focus |
| `win95`    | Windows 95: grey, two-line bevels, navy title bars, teal desktop |
| `finalcut` | The original FINAL CUT look; also a reference listing every color slot |


Using a theme
-------------

```sh
./ui --sdl-theme=motif                       # implies --sdl
FINALCUT_SDL_THEME=gtk ./ui --sdl
./ui --sdl-theme=/path/to/my-theme.ini
```

In program code, before the `FApplication` object is created:

```cpp
finalcut::FSdlOutput::setTheme("win95");
finalcut::FSdlOutput::enable();
```

A theme name is looked up as `<name>.ini` in

1. `$XDG_CONFIG_HOME/finalcut/themes/`
2. `~/.config/finalcut/themes/`
3. `<prefix>/share/finalcut/themes/` (installed by `make install`)
4. `themes/` and `../themes/` (source tree, for the examples)

Themes only affect the SDL window. In a terminal, FINAL CUT looks as before.


Switching themes while the program runs
---------------------------------------

Click the "≡" button at the top right of the window and choose `Theme ▸`.
The current theme is marked with `●`. The new theme applies at once.

A program can do the same itself:

```cpp
for (const auto& name : finalcut::FSdlOutput::getThemeNames())
  ...                                     // the names of the installed themes
finalcut::FSdlOutput::changeTheme("gtk");  // returns false if not found
finalcut::FSdlOutput::getInstance()->getThemeName();  // "gtk"
getRootWidget()->redraw();                 // widget shadows follow the theme
```

`getThemeNames()` lists the same theme files as the lookup above, without
duplicates. The `font` key of a theme sets the window font at start, unless
the command line, the environment or the menu chose another font.


How it works
------------

FINAL CUT already gives every widget part its own color slot in the color
theme (`button.bg`, `button.focus_bg`, `input_field.bg`, `title_bar.bg`,
`scroll_bar.fg`, ...). With a theme, the SDL backend assigns each slot its
own private palette entry (numbers 256 and up). The renderer therefore knows
which widget part every character cell belongs to, and paints it with the
style for that part. A bevel is drawn on each side where the neighbor cell
belongs to a different part.


File format
-----------

An INI file. `;` starts a comment (anywhere), `#` only at the start of a
line, so colors can be written as `#rrggbb`. Colors: `#rgb`, `#rrggbb` or
`r,g,b`.

### `[theme]`

| Key          | Values                        | Meaning |
|--------------|-------------------------------|---------|
| `name`       | text                          | Display name |
| `font`       | file path or fontconfig name  | Monospace font, e.g. `Liberation Mono` |
| `font_bold`  | file path or fontconfig name  | Bold font (default: `<font>:bold`) |
| `font_size`  | 4–200                         | Size in points |
| `shadows`    | `classic` / `none`            | FINAL CUT character shadows under windows and buttons |
| `frame`      | `line` / `etched` / `rounded` | How box-drawing frames (group boxes, lists, dialog borders) are drawn |
| `frame_color`| color                         | Color of frame lines (default: text color) |
| `frame_light`| color                         | Highlight line of `etched` frames |
| `indicators` | `classic` / `drawn`           | `drawn` replaces `[ ]` `[×]` `( )` `(●)` with real check boxes and radio buttons |
| `radio`      | `circle` / `diamond`          | Shape of drawn radio buttons |

The environment variables `FINALCUT_SDL_FONT`, `FINALCUT_SDL_FONT_BOLD` and
`FINALCUT_SDL_FONT_SIZE` override the theme.

### `[colors]`

`<slot> = <color>` for any FINAL CUT widget color slot. `themes/finalcut.ini`
lists all 92 slots with their default values. Slots you leave out keep the
default FINAL CUT color.

`palette.N = <color>` (N = 0–255) redefines one of the 256 base colors, which
programs may use directly.

### Style sections

Each widget part can have a section. Parts and the color slots they come from:

| Section              | Widget part (background color slot)                     |
|----------------------|---------------------------------------------------------|
| `[desktop]`          | Desktop (`term.bg`)                                     |
| `[window]`           | Dialog face, labels, check box/radio labels (`dialog.bg`, `label.*bg`, `toggle_button.bg`, `error_box.bg`) |
| `[title]`, `[title_inactive]` | Window title bar                               |
| `[title_button]`, `[title_button_focus]` | Window menu and close buttons       |
| `[button]`, `[button_focus]`, `[button_inactive]` | Push buttons               |
| `[input]`, `[input_focus]`, `[input_inactive]` | Line edits, spin boxes, combo boxes |
| `[list]`, `[text]`   | List boxes and list views; text views                   |
| `[selection]`, `[selection_focus]` | Current/selected list entries and text    |
| `[toggle_focus]`     | Focused check box or radio button label                 |
| `[trough]`, `[slider]`, `[scroll_button]` | Scroll bars                        |
| `[menu]`, `[menu_selected]` | Menu bar and drop-down menus; selected entry     |
| `[statusbar]`, `[statusbar_focus]` | Status bar                                |
| `[tooltip]`          | Tool tips                                               |
| `[progress]`, `[progress_fill]` | Progress bars                                |
| `[shadow]`           | Window shadows (with `shadows = classic`)               |
| `[indicator]`        | Drawn check boxes and radio buttons (`indicators = drawn`) |

Keys of a style section (all optional):

| Key                  | Values                                    | Meaning |
|----------------------|-------------------------------------------|---------|
| `face`               | color                                     | Fill color (default: the slot color from `[colors]`) |
| `gradient`           | color                                     | Fill is a gradient from `face` to this color across the whole part |
| `gradient_direction` | `vertical` / `horizontal`                 | |
| `bevel`              | `none` / `raised` / `sunken` / `etched`   | 3D edge |
| `bevel_width`        | 1–8 pixels                                | |
| `light`, `dark`      | color                                     | Outer bevel line, top-left and bottom-right (default: derived from the face color) |
| `light2`, `dark2`    | color                                     | Inner bevel line (for two-tone Windows 95 bevels) |
| `outline`            | color                                     | Line around the part (drawn outside the bevel) |
| `outline_width`      | 1–8 pixels                                |  |
| `radius`             | 0–32 pixels                               | Rounded corners |
| `edges`              | `own` / `outer`                           | `outer`: no edges toward other parts of the same group, e.g. one bevel around a whole dialog instead of around every label |
| `mark`               | color                                     | `[indicator]` only: check mark and radio dot |

Groups used by `edges = outer`: window parts (window, title, buttons, inputs,
lists, scroll bars, ...), menu parts (`menu`, `menu_selected`) and status bar
parts.

### `[roles]` (advanced)

Assigns a color slot to a different style section, e.g.
`current_element.bg = list`.


Making your own theme
---------------------

```sh
mkdir -p ~/.config/finalcut/themes
cp themes/motif.ini ~/.config/finalcut/themes/mytheme.ini
./ui --sdl-theme=mytheme
```

Problems in a theme file (unknown keys, invalid colors) are reported on
stderr with the line number.


Limitations
-----------

* Widgets stay on the character grid. A theme cannot change widget sizes,
  spacing or proportional text.
* Colors that a program sets directly (e.g. `setColor(FColor::Blue, ...)`)
  are not part of the theme and are drawn flat.
* A pressed push button is shown the FINAL CUT way (shifted by one cell),
  not as a sunken bevel.
* Two parts with the same style that touch each other share one bevel.
* With `indicators = drawn`, any `[ ]`, `[×]`, `( )` or `(●)` text is drawn
  as a check box or radio button, also in plain text such as list entries.
