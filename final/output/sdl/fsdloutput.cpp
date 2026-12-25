/***********************************************************************
* fsdloutput.cpp - SDL3 graphical output backend                       *
*                                                                      *
* This file is part of the FINAL CUT widget toolkit                    *
*                                                                      *
* FINAL CUT is free software; you can redistribute it and/or modify    *
* it under the terms of the GNU Lesser General Public License as       *
* published by the Free Software Foundation; either version 3 of       *
* the License, or (at your option) any later version.                  *
*                                                                      *
* FINAL CUT is distributed in the hope that it will be useful, but     *
* WITHOUT ANY WARRANTY; without even the implied warranty of           *
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the        *
* GNU Lesser General Public License for more details.                  *
*                                                                      *
* You should have received a copy of the GNU Lesser General Public     *
* License along with this program.  If not, see                        *
* <http://www.gnu.org/licenses/>.                                      *
***********************************************************************/

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include "final/core/fapplication.h"
#include "final/core/fc.h"
#include "final/core/fobject.h"
#include "final/core/fstartoptions.h"
#include "final/core/ftypes.h"
#include "final/core/fwidget.h"
#include "final/input/fkeyboard.h"
#include "final/input/fkey_map.h"
#include "final/input/fmouse.h"
#include "final/output/fcolorpalette.h"
#include "final/output/sdl/fsdlboxdrawing.h"
#include "final/output/sdl/fsdlcanvas.h"
#include "final/output/sdl/fsdloutput.h"
#include "final/output/sdl/fsdltheme.h"
#include "final/output/tty/ftermdata.h"
#include "final/vterm/fvterm.h"
#include "final/widget/flineedit.h"
#include "final/widget/ftextedit.h"

// Touch devices: open the on-screen keyboard only for input fields
#if defined(__ANDROID__) && ! defined(F_SDL_SCREEN_KEYBOARD)
  #define F_SDL_SCREEN_KEYBOARD 1
#endif

namespace finalcut
{

namespace
{

//----------------------------------------------------------------------
auto runCommand (const std::string& cmd) -> std::string
{
  // Returns the first output line of a shell command

  std::string result{};
  FILE* pipe = popen(cmd.c_str(), "r");

  if ( ! pipe )
    return result;

  std::array<char, 1024> buffer{};

  if ( std::fgets(buffer.data(), int(buffer.size()), pipe) )
    result = buffer.data();

  pclose(pipe);

  while ( ! result.empty()
       && (result.back() == '\n' || result.back() == '\r') )
    result.pop_back();

  return result;
}

//----------------------------------------------------------------------
auto fileExists (const std::string& path) -> bool
{
  if ( path.empty() )
    return false;

  std::ifstream file(path);
  return file.good();
}

//----------------------------------------------------------------------
auto findFontFile (const char* env_name, const char* fc_pattern) -> std::string
{
  // 1. Environment variable
  const char* env = std::getenv(env_name);

  if ( env && fileExists(env) )
    return env;

  // 2. fontconfig
  std::string cmd = "fc-match -f '%{file}' '";
  cmd += fc_pattern;
  cmd += "' 2>/dev/null";
  auto path = runCommand(cmd);

  if ( fileExists(path) )
    return path;

  return {};
}

//----------------------------------------------------------------------
auto resolveFontSpec (const std::string& spec) -> std::string
{
  // A font file path or a fontconfig pattern like "Liberation Mono:bold"

  if ( spec.empty() || fileExists(spec) )
    return spec;

  std::string cmd = "fc-match -f '%{file}' '";
  cmd += spec;
  cmd += "' 2>/dev/null";
  auto path = runCommand(cmd);
  return fileExists(path) ? path : std::string{};
}

//----------------------------------------------------------------------
auto findRegularFont() -> std::string
{
  auto path = findFontFile ("FINALCUT_SDL_FONT", "monospace");

  if ( ! path.empty() )
    return path;

  // 3. Well-known locations (Arch/Artix, Debian/Ubuntu, Fedora)
  static const std::array<const char*, 6> known_fonts
  {{
    "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono.ttf",
    "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
    "/usr/share/fonts/noto/NotoSansMono-Regular.ttf"
  }};

  for (const auto& file : known_fonts)
    if ( fileExists(file) )
      return file;

  return {};
}

//----------------------------------------------------------------------
auto encodeUTF8 (char32_t cp, std::array<char, 8>& out) -> std::size_t
{
  std::size_t len{0};

  if ( cp < 0x80 )
  {
    out[len++] = char(cp);
  }
  else if ( cp < 0x800 )
  {
    out[len++] = char(0xc0 | (cp >> 6));
    out[len++] = char(0x80 | (cp & 0x3f));
  }
  else if ( cp < 0x10000 )
  {
    out[len++] = char(0xe0 | (cp >> 12));
    out[len++] = char(0x80 | ((cp >> 6) & 0x3f));
    out[len++] = char(0x80 | (cp & 0x3f));
  }
  else
  {
    out[len++] = char(0xf0 | (cp >> 18));
    out[len++] = char(0x80 | ((cp >> 12) & 0x3f));
    out[len++] = char(0x80 | ((cp >> 6) & 0x3f));
    out[len++] = char(0x80 | (cp & 0x3f));
  }

  out[len] = '\0';
  return len;
}

//----------------------------------------------------------------------
auto decodeUTF8 (const char* str) -> std::vector<char32_t>
{
  std::vector<char32_t> result{};
  const auto* s = reinterpret_cast<const unsigned char*>(str);

  while ( s && *s )
  {
    char32_t cp{0};
    int extra{0};

    if ( *s < 0x80 )
      cp = *s;
    else if ( (*s & 0xe0) == 0xc0 )
    {
      cp = *s & 0x1f;
      extra = 1;
    }
    else if ( (*s & 0xf0) == 0xe0 )
    {
      cp = *s & 0x0f;
      extra = 2;
    }
    else if ( (*s & 0xf8) == 0xf0 )
    {
      cp = *s & 0x07;
      extra = 3;
    }
    else
    {
      ++s;  // Invalid lead byte
      continue;
    }

    ++s;

    while ( extra > 0 && *s && (*s & 0xc0) == 0x80 )
    {
      cp = (cp << 6) | (*s & 0x3f);
      ++s;
      --extra;
    }

    if ( extra == 0 )
      result.push_back(cp);
  }

  return result;
}

//----------------------------------------------------------------------
auto parseGeometry (const char* str, int& cols, int& rows) -> bool
{
  if ( ! str )
    return false;

  int c{0};
  int r{0};

  if ( std::sscanf(str, "%dx%d", &c, &r) != 2 || c < 10 || r < 5 )
    return false;

  cols = c;
  rows = r;
  return true;
}

//----------------------------------------------------------------------
auto getProgramName() -> std::string
{
  std::ifstream comm("/proc/self/comm");
  std::string name{};

  if ( comm.good() )
    std::getline(comm, name);

  return name.empty() ? std::string("FINAL CUT") : name;
}

//----------------------------------------------------------------------
auto mapDecSpecialGraphics (wchar_t ch) -> wchar_t
{
  // VT100 alternate character set (DEC Special Graphics) to Unicode

  static constexpr std::array<wchar_t, 32> dec_graphics
  {{
    L' ',      L'\u25c6', L'\u2592', L'\u2409', L'\u240c', L'\u240d', L'\u240a', L'\u00b0',
    L'\u00b1', L'\u2424', L'\u240b', L'\u2518', L'\u2510', L'\u250c', L'\u2514', L'\u253c',
    L'\u23ba', L'\u23bb', L'\u2500', L'\u23bc', L'\u23bd', L'\u251c', L'\u2524', L'\u2534',
    L'\u252c', L'\u2502', L'\u2264', L'\u2265', L'\u03c0', L'\u2260', L'\u00a3', L'\u00b7'
  }};

  if ( ch >= 0x5f && ch <= 0x7e )
    return dec_graphics[std::size_t(ch - 0x5f)];

  return ch;
}

}  // anonymous namespace


//----------------------------------------------------------------------
// class FSdlOutput
//----------------------------------------------------------------------

// static class attributes
bool                                FSdlOutput::requested{false};
std::string                         FSdlOutput::theme_request{};
FSdlOutput*                         FSdlOutput::instance{nullptr};
std::array<FSdlOutput::RGB, 256>    FSdlOutput::palette{};
bool                                FSdlOutput::palette_changed{false};
constexpr wchar_t                   FSdlOutput::CANVAS_MARKER;

// constructors and destructor
//----------------------------------------------------------------------
FSdlOutput::FSdlOutput (const FVTerm& t)  // constructor
  : FOutput{t}
{
  instance = this;
  initXtermPalette();
  initSDL();
  initKeySequenceMap();

  if ( theme.isLoaded() )
  {
    // Set the theme colors before the first widget is created.
    // Every widget color slot gets a private palette index, so the
    // renderer knows which widget part a cell belongs to.
    FSdlThemeColors::theme = &theme;
    FWidget::setColorTheme<FSdlThemeColors>();
  }
}

//----------------------------------------------------------------------
FSdlOutput::~FSdlOutput() noexcept  // destructor
{
  releaseSDL();

  if ( instance == this )
    instance = nullptr;
}


// public methods of FSdlOutput
//----------------------------------------------------------------------
void FSdlOutput::enable (bool state) noexcept
{
  requested = state;
}

//----------------------------------------------------------------------
auto FSdlOutput::isEnabled() -> bool
{
  if ( requested )
    return true;

  const char* backend = std::getenv("FINALCUT_BACKEND");

  if ( ! backend )
    return false;

  const std::string value{backend};
  return value == "sdl" || value == "SDL" || value == "sdl3";
}

//----------------------------------------------------------------------
void FSdlOutput::setTheme (const std::string& theme_name)
{
  // Theme name or file; must be set before FApplication is created
  theme_request = theme_name;
}

//----------------------------------------------------------------------
auto FSdlOutput::getInstance() noexcept -> FSdlOutput*
{
  return instance;
}

//----------------------------------------------------------------------
auto FSdlOutput::getKeyName (FKey keynum) const -> FString
{
  return FKeyboard::getInstance().getKeyName(keynum);
}

//----------------------------------------------------------------------
void FSdlOutput::setCursor (FPoint p)
{
  cursor_pos = p;
}

//----------------------------------------------------------------------
void FSdlOutput::setCursor (CursorMode mode)
{
  if ( cursor_mode != mode )
    needs_present = true;

  cursor_mode = mode;
}

//----------------------------------------------------------------------
void FSdlOutput::hideCursor (bool state)
{
  if ( cursor_hidden != state )
    needs_present = true;

  cursor_hidden = state;
}

//----------------------------------------------------------------------
void FSdlOutput::setTerminalSize (FSize size)
{
  if ( ! window || size.getWidth() < 10 || size.getHeight() < 5 )
    return;

  const auto w = float(size.getWidth()) * float(cell_width) / pixel_density;
  const auto h = float(size.getHeight()) * float(cell_height) / pixel_density;
  SDL_SetWindowSize (window, int(std::lround(w)), int(std::lround(h)));
}

//----------------------------------------------------------------------
void FSdlOutput::setWindowTitle (const FString& title) const
{
  if ( window )
    SDL_SetWindowTitle (window, title.toString().c_str());
}

//----------------------------------------------------------------------
void FSdlOutput::initTerminal (FVTerm::FTermRegion* virtual_terminal)
{
  vterm = virtual_terminal;

  // The SDL window always speaks Unicode
  auto& fterm_data = FTermData::getInstance();
  fterm_data.setTermEncoding (Encoding::UTF8);
  fterm_data.setUTF8 (true);
  FKeyboard::getInstance().enableUTF8();

  auto& mouse = FMouseControl::getInstance();
  mouse.setMaxWidth (uInt16(columns));
  mouse.setMaxHeight (uInt16(lines));

  if ( theme.isLoaded() )
  {
    // Colors for slots that the theme file does not define
    theme.initFallbackColors(default16ColorTheme{});
  }

  redefineColorPalette();
  createScreenTexture();
  needs_present = true;
}

//----------------------------------------------------------------------
void FSdlOutput::finishTerminal()
{
  restoreColorPalette();

  if ( window )
    SDL_HideWindow (window);
}

//----------------------------------------------------------------------
auto FSdlOutput::updateTerminalBuffer() -> bool
{
  // Renders the changed cells of the virtual terminal

  if ( ! vterm || ! renderer || ! screen )
    return false;

  int changed_lines{0};
  const auto first_row = vterm->changes_in_row.ymin;
  const auto last_row  = vterm->changes_in_row.ymax;
  const auto max_row = uInt(std::min(vterm->size.height, lines));
  SDL_SetRenderTarget (renderer, screen);

  if ( full_redraw )  // e.g. after a window resize
  {
    full_redraw = false;
    const int max_x = std::min(vterm->size.width, columns) - 1;

    for (uInt y{0}; y < max_row; y++)
    {
      drawCellRange (0, max_x, int(y));
      vterm->changes_in_line[y].xmin = uInt(vterm->size.width);
      vterm->changes_in_line[y].xmax = 0;
    }

    changed_lines = int(max_row);
  }
  else
  {
    struct ChangedRange { int y; int xmin; int xmax; };
    std::vector<ChangedRange> changed{};

    for (uInt y{first_row}; y <= last_row && y < max_row; y++)
    {
      FVTerm::reduceTerminalLineUpdates(y);
      auto& line_changes = vterm->changes_in_line[y];

      if ( line_changes.xmin > line_changes.xmax )
        continue;  // No changes in this line

      drawCellRange (int(line_changes.xmin), int(line_changes.xmax), int(y));

      if ( theme.isLoaded() )
        changed.push_back({int(y), int(line_changes.xmin), int(line_changes.xmax)});

      line_changes.xmin = uInt(vterm->size.width);
      line_changes.xmax = 0;
      changed_lines++;
    }

    // Theme bevels depend on the neighbor cells: repaint them too
    const int max_x = std::min(vterm->size.width, columns) - 1;

    for (const auto& range : changed)
    {
      const int x0 = std::max(0, range.xmin - 1);
      const int x1 = std::min(max_x, range.xmax + 1);

      for (int dy{-1}; dy <= 1; dy++)
      {
        const int ny = range.y + dy;

        if ( ny < 0 || ny >= int(max_row) )
          continue;

        if ( dy == 0 )
        {
          drawCellRange (x0, x0, ny);
          drawCellRange (x1, x1, ny);
        }
        else
          drawCellRange (x0, x1, ny);
      }
    }
  }

  SDL_SetRenderTarget (renderer, nullptr);
  vterm->changes_in_row = {uInt(vterm->size.height), 0};  // Reset row changes
  FVTerm::setDirty (vterm, false);

  // Input cursor position
  bool cursor_changed{false};
  const FPoint new_cursor{vterm->input_cursor.x, vterm->input_cursor.y};
  const bool new_hidden = ! vterm->input_cursor_visible;

  if ( new_cursor != cursor_pos || new_hidden != cursor_hidden )
  {
    cursor_pos = new_cursor;
    cursor_hidden = new_hidden;
    cursor_changed = true;
  }

  if ( changed_lines > 0 || cursor_changed )
    needs_present = true;

  return changed_lines > 0 || cursor_changed;
}

//----------------------------------------------------------------------
void FSdlOutput::detectTerminalSize()
{
  // Takes over the size of the resized window

  if ( new_columns == columns && new_lines == lines )
    return;

  columns = new_columns;
  lines = new_lines;
  createScreenTexture();
}

//----------------------------------------------------------------------
void FSdlOutput::commitTerminalResize()
{
  if ( ! resize_pending )
    return;

  resize_pending = false;
  FTermData::getInstance().setTermResized(false);
  full_redraw = true;  // Repaint everything with the next update
}

//----------------------------------------------------------------------
auto FSdlOutput::clearTerminal (wchar_t) -> bool
{
  // Let FVTerm clear the screen by printing characters
  return false;
}

//----------------------------------------------------------------------
void FSdlOutput::flush()
{
  if ( ! renderer )
    return;

  if ( palette_changed && ! resize_pending )
  {
    palette_changed = false;
    redrawAllCells();
  }

  if ( full_redraw && ! resize_pending
    && ! FVTerm::hasPendingTerminalUpdates()
    && FVTerm::isDrawingFinished() )
  {
    // No further virtual terminal update is coming
    full_redraw = false;
    redrawAllCells();
  }

  if ( ! canvas_redraw_list.empty() )
    redrawCanvasCells();

  if ( needs_present )
    present();
}

//----------------------------------------------------------------------
void FSdlOutput::beep() const
{
  if ( window )
    SDL_FlashWindow (window, SDL_FLASH_BRIEFLY);
}

//----------------------------------------------------------------------
auto FSdlOutput::processEvents (uInt64 wait_us) -> bool
{
  // Waits for SDL events and feeds them to FINAL CUT's input queues

  if ( ! sdl_initialized )
    return false;

  bool queued{false};
  SDL_Event event{};
  const auto timeout_ms = Sint32(wait_us / 1000);

#if defined(F_SDL_SCREEN_KEYBOARD)
  updateScreenKeyboard();
#endif

  if ( timeout_ms > 0 && SDL_WaitEventTimeout(&event, timeout_ms) )
    queued = handleEvent(event) || queued;

  while ( SDL_PollEvent(&event) )
    queued = handleEvent(event) || queued;

  return queued;
}

//----------------------------------------------------------------------
void FSdlOutput::updateScreenKeyboard()
{
  // Shows the on-screen keyboard while an input field has the focus. After
  // the user has closed it, a tap on the field opens it again.

  if ( ! window )
    return;

  auto focus = FWidget::getFocusWidget();
  const auto line_edit = dynamic_cast<const FLineEdit*>(focus);
  const auto text_edit = dynamic_cast<const FTextEdit*>(focus);
  const bool editable = ( line_edit && ! line_edit->isReadOnly() )
                     || ( text_edit && ! text_edit->isReadOnly() );

  if ( ! editable || ! focus->isShown() )
  {
    if ( keyboard_widget )
      SDL_StopTextInput (window);

    keyboard_widget = nullptr;
    keyboard_tap = false;
    return;
  }

  const bool tapped = keyboard_tap
                   && focus->getTermGeometry()
                        .contains(FPoint{mouse_column, mouse_line});

  if ( (focus != keyboard_widget || tapped) && ! SDL_TextInputActive(window) )
  {
    // No suggestions: the keyboard would replace whole words, but it does
    // not know the cursor position and the text of the input field.
    // (TEXT | VISIBLE_PASSWORD | CAP_SENTENCES | NO_SUGGESTIONS)
    constexpr Sint64 android_input_type = 0x1 | 0x90 | 0x4000 | 0x80000;
    const auto props = SDL_CreateProperties();
    SDL_SetNumberProperty ( props, SDL_PROP_TEXTINPUT_ANDROID_INPUTTYPE_NUMBER
                          , android_input_type );
    SDL_StartTextInputWithProperties (window, props);
    SDL_DestroyProperties (props);
  }

  keyboard_widget = focus;
  keyboard_tap = false;
}

//----------------------------------------------------------------------
auto FSdlOutput::registerCanvas (FSdlCanvas* widget) -> uInt32
{
  const auto id = next_canvas_id++;
  Canvas canvas{};
  canvas.widget = widget;
  canvas_list[id] = std::move(canvas);
  return id;
}

//----------------------------------------------------------------------
void FSdlOutput::unregisterCanvas (uInt32 id)
{
  auto iter = canvas_list.find(id);

  if ( iter == canvas_list.end() )
    return;

  if ( iter->second.texture )
    SDL_DestroyTexture (iter->second.texture);

  canvas_list.erase(iter);
  canvas_redraw_list.erase(id);
}

//----------------------------------------------------------------------
void FSdlOutput::setCanvasDrawFunction (uInt32 id, DrawFunction&& fn)
{
  auto iter = canvas_list.find(id);

  if ( iter == canvas_list.end() )
    return;

  iter->second.draw_function = std::move(fn);
  requestCanvasRedraw(id);
}

//----------------------------------------------------------------------
void FSdlOutput::requestCanvasRedraw (uInt32 id)
{
  auto iter = canvas_list.find(id);

  if ( iter == canvas_list.end() )
    return;

  iter->second.needs_redraw = true;
  canvas_redraw_list.insert(id);
}


// private methods of FSdlOutput
//----------------------------------------------------------------------
auto FSdlOutput::getFSetPaletteRef() const & -> const FSetPalette&
{
  static const FSetPalette& f = &FSdlOutput::setPaletteColor;
  return f;
}

//----------------------------------------------------------------------
auto FSdlOutput::getStartOptions() -> FStartOptions&
{
  return FStartOptions::getInstance();
}

//----------------------------------------------------------------------
auto FSdlOutput::isDefaultPaletteTheme() const -> bool
{
  const FStringList default_themes
  {
    "default8ColorPalette",
    "default16ColorPalette",
    "default16DarkColorPalette"
  };

  const auto iter = std::find ( default_themes.cbegin()
                              , default_themes.cend()
                              , FColorPalette::getInstance()->getClassName() );
  return iter != default_themes.cend();  // Default theme found
}

//----------------------------------------------------------------------
void FSdlOutput::redefineColorPalette()
{
  if ( ! getStartOptions().bits.color_change )
    return;

  if ( FColorPalette::getInstance().use_count() > 0
    && ! isDefaultPaletteTheme() )
  {
    // A user color palette theme is in use
    FColorPalette::getInstance()->setColorPalette();
    return;
  }

  if ( getStartOptions().bits.dark_theme )
    setColorPaletteTheme<default16DarkColorPalette>();
  else
    setColorPaletteTheme<default16ColorPalette>();

  // Base colors that the theme redefines (palette.N = #rrggbb)
  for (const auto& entry : theme.getPaletteEntries())
    if ( entry.first < 256 )
      setPaletteColor (FColor(entry.first), entry.second.r
                      , entry.second.g, entry.second.b);
}

//----------------------------------------------------------------------
void FSdlOutput::restoreColorPalette()
{
  initXtermPalette();
}

//----------------------------------------------------------------------
void FSdlOutput::setPaletteColor (FColor index, int r, int g, int b)
{
  const auto i = std::size_t(index);

  if ( i >= palette.size() )
    return;

  palette[i] = { uInt8(std::max(0, std::min(255, r)))
               , uInt8(std::max(0, std::min(255, g)))
               , uInt8(std::max(0, std::min(255, b))) };
  palette_changed = true;
}

//----------------------------------------------------------------------
void FSdlOutput::initXtermPalette()
{
  // Colors 0-15 in FINAL CUT (VGA) order
  static constexpr std::array<std::array<uInt8, 3>, 16> base
  {{
    {{0x00, 0x00, 0x00}}, {{0x00, 0x00, 0xaa}}, {{0x00, 0xaa, 0x00}},
    {{0x00, 0xaa, 0xaa}}, {{0xaa, 0x00, 0x00}}, {{0xaa, 0x00, 0xaa}},
    {{0xaa, 0x55, 0x00}}, {{0xaa, 0xaa, 0xaa}}, {{0x55, 0x55, 0x55}},
    {{0x55, 0x55, 0xff}}, {{0x55, 0xff, 0x55}}, {{0x55, 0xff, 0xff}},
    {{0xff, 0x55, 0x55}}, {{0xff, 0x55, 0xff}}, {{0xff, 0xff, 0x55}},
    {{0xff, 0xff, 0xff}}
  }};

  for (std::size_t i{0}; i < 16; i++)
    palette[i] = {base[i][0], base[i][1], base[i][2]};

  // 6x6x6 color cube
  static constexpr std::array<uInt8, 6> level{{0, 95, 135, 175, 215, 255}};

  for (std::size_t i{0}; i < 216; i++)
    palette[16 + i] = {level[i / 36], level[(i / 6) % 6], level[i % 6]};

  // Grayscale ramp
  for (std::size_t i{0}; i < 24; i++)
  {
    const auto v = uInt8(8 + 10 * i);
    palette[232 + i] = {v, v, v};
  }

  palette_changed = true;
}

//----------------------------------------------------------------------
void FSdlOutput::initSDL()
{
  // Keep the default behavior of SIGINT and SIGTERM
  SDL_SetHint (SDL_HINT_NO_SIGNAL_HANDLERS, "1");

  if ( ! SDL_Init(SDL_INIT_VIDEO) )
  {
    std::cerr << "FINAL CUT: SDL_Init failed: " << SDL_GetError() << "\n";
    std::exit(EXIT_FAILURE);
  }

  if ( ! TTF_Init() )
  {
    std::cerr << "FINAL CUT: TTF_Init failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    std::exit(EXIT_FAILURE);
  }

  sdl_initialized = true;
  parseGeometry (std::getenv("FINALCUT_SDL_GEOMETRY"), columns, lines);
  new_columns = columns;
  new_lines = lines;
  loadTheme();

  if ( theme.getFontSize() > 0.0F )
    font_size = theme.getFontSize();

  if ( const char* size = std::getenv("FINALCUT_SDL_FONT_SIZE") )
  {
    const auto value = float(std::atof(size));

    if ( value >= 4.0F && value <= 200.0F )
      font_size = value;
  }

  createWindow();
}

//----------------------------------------------------------------------
void FSdlOutput::createWindow()
{
  auto flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#if !defined(__ANDROID__)
  // On Android SDL discards everything that is drawn while the window is
  // hidden (also into textures), so the first screen would stay black
  flags |= SDL_WINDOW_HIDDEN;
#endif
  const auto title = getProgramName();
  window = SDL_CreateWindow (title.c_str(), 640, 480, flags);

  if ( ! window )
  {
    std::cerr << "FINAL CUT: SDL_CreateWindow failed: "
              << SDL_GetError() << "\n";
    releaseSDL();
    std::exit(EXIT_FAILURE);
  }

  pixel_density = SDL_GetWindowPixelDensity(window);

  if ( pixel_density <= 0.0F )
    pixel_density = 1.0F;

  openFonts();
  calculateCellSize();

  renderer = SDL_CreateRenderer (window, nullptr);

  if ( ! renderer )
  {
    std::cerr << "FINAL CUT: SDL_CreateRenderer failed: "
              << SDL_GetError() << "\n";
    releaseSDL();
    std::exit(EXIT_FAILURE);
  }

  SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_BLEND);
#if defined(__ANDROID__)
  // The window always fills the screen: fit the text grid to it
  int screen_width{0};
  int screen_height{0};
  SDL_GetWindowSizeInPixels (window, &screen_width, &screen_height);
  columns = std::max(10, screen_width / cell_width);
  lines = std::max(5, screen_height / cell_height);
  new_columns = columns;
  new_lines = lines;
#else
  const auto w = float(columns * cell_width) / pixel_density;
  const auto h = float(lines * cell_height) / pixel_density;
  SDL_SetWindowSize (window, int(std::lround(w)), int(std::lround(h)));
#endif
  SDL_SetWindowMinimumSize ( window
                           , int(float(10 * cell_width) / pixel_density)
                           , int(float(5 * cell_height) / pixel_density) );
#if !defined(F_SDL_SCREEN_KEYBOARD)
  SDL_StartTextInput (window);  // See also updateScreenKeyboard()
#endif
}

//----------------------------------------------------------------------
void FSdlOutput::openFonts()
{
  std::string regular_path{};

  if ( ! main_font_path.empty() && fileExists(main_font_path) )
    regular_path = main_font_path;  // chosen in the menu

  const char* env_font = std::getenv("FINALCUT_SDL_FONT");

  if ( regular_path.empty() && ! (env_font && fileExists(env_font))
    && ! theme.getFont().empty() )
    regular_path = resolveFontSpec(theme.getFont());

  if ( regular_path.empty() )
    regular_path = findRegularFont();

  if ( regular_path.empty() )
  {
    std::cerr << "FINAL CUT: No monospace font found. "
                 "Set FINALCUT_SDL_FONT to a .ttf/.otf file.\n";
    releaseSDL();
    std::exit(EXIT_FAILURE);
  }

  // Scale the font to the display (HiDPI and desktop scaling)
  auto scale = SDL_GetWindowDisplayScale(window);

  if ( scale <= 0.0F )
    scale = pixel_density;

  const float size = font_size * scale;
  font = TTF_OpenFont (regular_path.c_str(), size);

  if ( ! font )
  {
    std::cerr << "FINAL CUT: Cannot open font " << regular_path
              << ": " << SDL_GetError() << "\n";
    releaseSDL();
    std::exit(EXIT_FAILURE);
  }

  TTF_SetFontHinting (font, TTF_HINTING_LIGHT);
  std::string bold_path{};
  const char* env_bold = std::getenv("FINALCUT_SDL_FONT_BOLD");

  if ( ! (env_bold && fileExists(env_bold)) && ! theme.getFont().empty() )
  {
    bold_path = theme.getBoldFont().empty()
              ? resolveFontSpec(theme.getFont() + ":bold")
              : resolveFontSpec(theme.getBoldFont());
  }

  if ( bold_path.empty() )
    bold_path = findFontFile ("FINALCUT_SDL_FONT_BOLD", "monospace:bold");

  if ( ! bold_path.empty() && bold_path != regular_path )
  {
    bold_font = TTF_OpenFont (bold_path.c_str(), size);

    if ( bold_font )
      TTF_SetFontHinting (bold_font, TTF_HINTING_LIGHT);
  }

  // Fallback fonts for symbols and CJK characters
  static const std::array<const char*, 3> fallback_patterns
  {{
    "DejaVu Sans",
    "Noto Sans Symbols2",
    "Noto Sans CJK JP"
  }};

  for (const auto& pattern : fallback_patterns)
  {
    const auto path = findFontFile ("FINALCUT_SDL_FONT_FALLBACK", pattern);

    if ( path.empty() || path == regular_path || path == bold_path )
      continue;

    auto fallback = TTF_OpenFont (path.c_str(), size);

    if ( ! fallback )
      continue;

    fallback_fonts.push_back(fallback);
    TTF_AddFallbackFont (font, fallback);

    if ( bold_font )
      TTF_AddFallbackFont (bold_font, fallback);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::calculateCellSize()
{
  int minx{0};
  int maxx{0};
  int miny{0};
  int maxy{0};
  int advance{0};

  if ( TTF_GetGlyphMetrics (font, 'M', &minx, &maxx, &miny, &maxy, &advance)
    && advance > 0 )
    cell_width = advance;

  const int height = TTF_GetFontHeight(font);

  if ( height > 0 )
    cell_height = height;
}

//----------------------------------------------------------------------
void FSdlOutput::createScreenTexture()
{
  if ( ! renderer )
    return;

  if ( screen )
    SDL_DestroyTexture (screen);

  screen = SDL_CreateTexture ( renderer
                             , SDL_PIXELFORMAT_RGBA8888
                             , SDL_TEXTUREACCESS_TARGET
                             , columns * cell_width
                             , lines * cell_height );

  if ( ! screen )
  {
    std::cerr << "FINAL CUT: SDL_CreateTexture failed: "
              << SDL_GetError() << "\n";
    return;
  }

  SDL_SetTextureScaleMode (screen, SDL_SCALEMODE_NEAREST);
  SDL_SetRenderTarget (renderer, screen);
  const auto& bg = palette[0];
  SDL_SetRenderDrawColor (renderer, bg.r, bg.g, bg.b, 255);
  SDL_RenderClear (renderer);
  SDL_SetRenderTarget (renderer, nullptr);
  needs_present = true;
}

//----------------------------------------------------------------------
void FSdlOutput::destroyGlyphCache()
{
  for (auto& entry : glyph_cache)
    if ( entry.second.texture )
      SDL_DestroyTexture (entry.second.texture);

  glyph_cache.clear();
}

//----------------------------------------------------------------------
void FSdlOutput::releaseSDL() noexcept
{
  destroyGlyphCache();

  for (auto& entry : canvas_list)
  {
    if ( entry.second.texture )
      SDL_DestroyTexture (entry.second.texture);

    entry.second.texture = nullptr;
  }

  if ( screen )
    SDL_DestroyTexture (screen);

  screen = nullptr;

  if ( font )
    TTF_CloseFont (font);

  if ( bold_font )
    TTF_CloseFont (bold_font);

  for (auto fallback : fallback_fonts)
    TTF_CloseFont (fallback);

  fallback_fonts.clear();
  font = nullptr;

  if ( appmenu_glyph )
    SDL_DestroyTexture (appmenu_glyph);

  appmenu_glyph = nullptr;
  appmenu_font_dirty = true;
  bold_font = nullptr;

  if ( renderer )
    SDL_DestroyRenderer (renderer);

  renderer = nullptr;

  if ( window )
    SDL_DestroyWindow (window);

  window = nullptr;

  if ( sdl_initialized )
  {
    TTF_Quit();
    SDL_Quit();
  }

  sdl_initialized = false;
}

//----------------------------------------------------------------------
auto FSdlOutput::getCellColors (const FChar& fchar) const -> CellColors
{
  const auto fg_color = fchar.color.getFgColor();
  const auto bg_color = fchar.color.getBgColor();
  CellColors colors{};
  colors.fg = resolveColor (fg_color, palette[std::size_t(FColor::LightGray)]);
  colors.bg = resolveColor (bg_color, palette[std::size_t(FColor::Black)]);

  if ( fchar.isBitSet(FAttribute::set::reverse)
    || fchar.isBitSet(FAttribute::set::standout) )
    std::swap (colors.fg, colors.bg);

  if ( fchar.isBitSet(FAttribute::set::dim) )
  {
    colors.fg.r = uInt8((colors.fg.r * 2 + colors.bg.r) / 3);
    colors.fg.g = uInt8((colors.fg.g * 2 + colors.bg.g) / 3);
    colors.fg.b = uInt8((colors.fg.b * 2 + colors.bg.b) / 3);
  }

  if ( fchar.isBitSet(FAttribute::set::invisible) )
    colors.fg = colors.bg;

  return colors;
}

//----------------------------------------------------------------------
void FSdlOutput::drawCellRange (int xmin, int xmax, int y)
{
  if ( ! vterm )
    return;

  const int max_x = std::min(vterm->size.width, columns) - 1;

  // Start at the full-width character of a padding cell
  if ( xmin > 0 && xmin <= max_x
    && vterm->getFChar(xmin, y).isBitSet(FAttribute::set::fullwidth_padding) )
    xmin--;

  for (int x{xmin}; x <= std::min(xmax, max_x); x++)
  {
    drawCell (x, y);
    auto& fchar = vterm->getFChar(x, y);
    fchar.setBit(FAttribute::set::printed);
    fchar.unsetBit(FAttribute::unset::no_changes);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawCell (int x, int y)
{
  const auto& fchar = vterm->getFChar(x, y);

  if ( fchar.isBitSet(FAttribute::set::fullwidth_padding) )
  {
    // Padding cell without a full-width character in front of it
    if ( x == 0
      || vterm->getFChar(x - 1, y).getCharWidth() != 2 )
      fillRect ( x * cell_width, y * cell_height, cell_width
               , cell_height, getCellColors(fchar).bg );

    return;
  }

  int span = ( fchar.getCharWidth() == 2 && x + 1 < columns ) ? 2 : 1;
  const auto colors = getCellColors(fchar);
  const int px = x * cell_width;
  const int py = y * cell_height;
  const int pw = span * cell_width;
  auto code = fchar.ch[0];

  if ( code == CANVAS_MARKER )
  {
    fillRect (px, py, pw, cell_height, colors.bg);
    drawCanvasCell (fchar, px, py);
    return;
  }

  // Widget style of the theme (bevels, gradients, ...)
  const Style* style = theme.isLoaded() ? styleAt(x, y) : nullptr;

  if ( style )
    fillStyledFace (x, y, span, style, colors.bg);
  else
    fillRect (px, py, pw, cell_height, colors.bg);

  if ( fchar.isBitSet(FAttribute::set::alt_charset) )
    code = mapDecSpecialGraphics(code);

  const bool bold = fchar.isBitSet(FAttribute::set::bold);
  const bool italic = fchar.isBitSet(FAttribute::set::italic);

  if ( ! fchar.isBitSet(FAttribute::set::invisible)
    && code != L'\0' && code != L' '
    && ! (theme.hasDrawnIndicators() && drawIndicator(x, y, colors))
    && ! drawBoxCharacter(code, px, py, pw, colors.fg, colors.bg)
    && ! drawBlockCharacter(code, px, py, pw, colors.fg, colors.bg) )
  {
    drawGlyph (code, px, py, pw, colors.fg, bold, italic);

    // Combining characters
    for (std::size_t i{1}; i < UNICODE_MAX && fchar.ch[i] != L'\0'; i++)
      drawGlyph (fchar.ch[i], px, py, pw, colors.fg, bold, italic);
  }
  else if ( theme.hasDrawnIndicators() && code == L' ' )
    drawIndicator (x, y, colors);  // Empty check box: "[ ]"

  const int line_thickness = std::max(1, cell_height / 16);

  if ( fchar.isBitSet(FAttribute::set::underline) )
    fillRect ( px, py + cell_height - 2 * line_thickness, pw
             , line_thickness, colors.fg );

  if ( fchar.isBitSet(FAttribute::set::dbl_underline) )
  {
    fillRect ( px, py + cell_height - 3 * line_thickness, pw
             , line_thickness, colors.fg );
    fillRect ( px, py + cell_height - line_thickness, pw
             , line_thickness, colors.fg );
  }

  if ( fchar.isBitSet(FAttribute::set::crossed_out) )
    fillRect ( px, py + cell_height / 2, pw, line_thickness, colors.fg );

  if ( style )
    drawStyleEdges (x, y, span, style, colors.bg);
}

//----------------------------------------------------------------------
void FSdlOutput::redrawAllCells()
{
  if ( ! vterm || ! screen )
    return;

  const int max_y = std::min(vterm->size.height, lines);
  const int max_x = std::min(vterm->size.width, columns);

  if ( max_x <= 0 || max_y <= 0 )
    return;

  SDL_SetRenderTarget (renderer, screen);

  for (int y{0}; y < max_y; y++)
    drawCellRange (0, max_x - 1, y);

  SDL_SetRenderTarget (renderer, nullptr);
  needs_present = true;
}

//----------------------------------------------------------------------
void FSdlOutput::redrawCanvasCells()
{
  // Redraws all cells that show one of the changed canvases

  if ( ! vterm || ! screen )
  {
    canvas_redraw_list.clear();
    return;
  }

  const int max_y = std::min(vterm->size.height, lines);
  const int max_x = std::min(vterm->size.width, columns);
  SDL_SetRenderTarget (renderer, screen);

  for (int y{0}; y < max_y; y++)
  {
    for (int x{0}; x < max_x; x++)
    {
      const auto& fchar = vterm->getFChar(x, y);

      if ( fchar.ch[0] == CANVAS_MARKER
        && canvas_redraw_list.count(uInt32(fchar.ch[1])) > 0 )
      {
        drawCell (x, y);
        needs_present = true;
      }
    }
  }

  SDL_SetRenderTarget (renderer, nullptr);
  canvas_redraw_list.clear();
}

//----------------------------------------------------------------------
void FSdlOutput::drawGlyph ( wchar_t code, int px, int py, int span
                           , const RGB& fg, bool bold, bool italic )
{
  const auto* glyph = getGlyph(code, bold, italic);

  if ( ! glyph || ! glyph->texture )
    return;

  SDL_FRect dst{};

  if ( glyph->width <= span )
  {
    dst.x = float(px + (span - glyph->width) / 2);
    dst.y = float(py);
    dst.w = float(glyph->width);
    dst.h = float(glyph->height);
  }
  else  // Shrink glyphs that are wider than their cells
  {
    const float scale = float(span) / float(glyph->width);
    dst.w = float(span);
    dst.h = float(glyph->height) * scale;
    dst.x = float(px);
    dst.y = float(py) + (float(cell_height) - dst.h) / 2.0F;
  }

  SDL_SetTextureColorMod (glyph->texture, fg.r, fg.g, fg.b);
  SDL_RenderTexture (renderer, glyph->texture, nullptr, &dst);
}

//----------------------------------------------------------------------
auto FSdlOutput::getGlyph (wchar_t code, bool bold, bool italic) -> const Glyph*
{
  const auto key = (uInt64(uInt32(code)) << 2)
                 | (uInt64(bold) << 1)
                 | uInt64(italic);
  const auto iter = glyph_cache.find(key);

  if ( iter != glyph_cache.end() )
    return &iter->second;

  Glyph glyph{};
  TTF_Font* f = ( bold && bold_font ) ? bold_font : font;
  TTF_FontStyleFlags style = TTF_STYLE_NORMAL;

  if ( bold && ! bold_font )
    style |= TTF_STYLE_BOLD;

  if ( italic )
    style |= TTF_STYLE_ITALIC;

  TTF_SetFontStyle (f, style);
  std::array<char, 8> utf8{};
  const auto len = encodeUTF8(char32_t(code), utf8);
  SDL_Surface* surface = TTF_RenderText_Blended ( f, utf8.data(), len
                                                , SDL_Color{255, 255, 255, 255} );
  TTF_SetFontStyle (f, TTF_STYLE_NORMAL);

  if ( surface )
  {
    glyph.texture = SDL_CreateTextureFromSurface (renderer, surface);
    glyph.width = surface->w;
    glyph.height = surface->h;
    SDL_DestroySurface (surface);

    if ( glyph.texture )
      SDL_SetTextureBlendMode (glyph.texture, SDL_BLENDMODE_BLEND);
  }

  auto result = glyph_cache.emplace(key, glyph);
  return &result.first->second;
}

//----------------------------------------------------------------------
auto FSdlOutput::drawBoxCharacter ( wchar_t code, int px, int py, int
                                  , const RGB& fg, const RGB& bg ) -> bool
{
  if ( code >= 0x23ba && code <= 0x23bd )  // ⎺ ⎻ ⎼ ⎽ horizontal scan lines
  {
    static constexpr std::array<int, 4> scan_line{{1, 3, 7, 9}};
    const int t = std::max(1, int(std::lround(double(cell_width) / 8.0)));
    const int y = py + cell_height * scan_line[std::size_t(code - 0x23ba)] / 10;
    fillRect (px, y - t / 2, cell_width, t, fg);
    return true;
  }

  if ( code < 0x2500 || code > 0x257f )
    return false;

  const auto& table = sdl::box_drawing_table;
  const auto iter = std::lower_bound ( table.cbegin(), table.cend(), char32_t(code)
                                     , [] (const sdl::BoxDrawingEntry& entry, char32_t c)
                                       {
                                         return entry.code < c;
                                       } );

  if ( iter == table.cend() || iter->code != char32_t(code) )
    return false;  // e.g. diagonal lines - use the font

  const auto arms = iter->arms;

  if ( theme.isLoaded() )
  {
    const RGB frame = theme.getFrameColor()
                    ? RGB{ theme.getFrameColor()->r, theme.getFrameColor()->g
                         , theme.getFrameColor()->b }
                    : fg;
    // Only light lines (weight 1) get the special frame styles
    const bool light_only = ( (arms & 0xaa) == 0 );
    const auto frame_style = theme.getFrameStyle();

    if ( light_only && frame_style == FSdlTheme::FrameStyle::Etched )
    {
      const auto* l = theme.getFrameLight();
      const RGB light = l ? RGB{l->r, l->g, l->b}
                          : toRGB(FSdlTheme::deriveColor(fromRGB(bg), 1.7F));
      drawEtchedArms (arms, px, py, frame, light);
      return true;
    }

    if ( light_only && frame_style == FSdlTheme::FrameStyle::Rounded
      && (arms == 0x14 || arms == 0x50 || arms == 0x05 || arms == 0x41) )
    {
      drawRoundedFrameCorner (arms, px, py, frame);
      return true;
    }

    drawBoxArms (arms, px, py, cell_width, frame);
    return true;
  }

  drawBoxArms (arms, px, py, cell_width, fg);
  return true;
}

//----------------------------------------------------------------------
void FSdlOutput::drawBoxArms (uInt8 arms, int x0, int y0, int, const RGB& fg)
{
  const int w = cell_width;
  const int h = cell_height;
  const int up    = arms & 3;
  const int right = (arms >> 2) & 3;
  const int down  = (arms >> 4) & 3;
  const int left  = (arms >> 6) & 3;
  const int t = std::max(1, int(std::lround(double(w) / 8.0)));  // light
  const int heavy = std::max(t * 2, t + 2);
  const int g = std::max(t + 1, w / 5);  // double line offset
  const int mx = x0 + w / 2;
  const int my = y0 + h / 2;

  auto thickness = [t, heavy] (int weight)
  {
    return ( weight == 2 ) ? heavy : t;
  };

  // Thickness of the perpendicular single/heavy lines
  const int kv = std::max( (up == 1 || up == 2) ? thickness(up) : 0
                         , (down == 1 || down == 2) ? thickness(down) : 0 );
  const int kh = std::max( (left == 1 || left == 2) ? thickness(left) : 0
                         , (right == 1 || right == 2) ? thickness(right) : 0 );
  const bool v_double = (up == 3 || down == 3);
  const bool h_double = (left == 3 || right == 3);

  auto hline = [this, &fg] (int xa, int xb, int yc, int k)
  {
    if ( xb > xa )
      fillRect (xa, yc - k / 2, xb - xa, k, fg);
  };

  auto vline = [this, &fg] (int ya, int yb, int xc, int k)
  {
    if ( yb > ya )
      fillRect (xc - k / 2, ya, k, yb - ya, fg);
  };

  // Start/end positions of lines that meet the center
  const int h_start = v_double ? mx + g - t / 2 : ( kv ? mx - kv / 2 : mx );
  const int h_end   = v_double ? mx - g - t / 2 + t : ( kv ? mx - kv / 2 + kv : mx );
  const int v_start = h_double ? my + g - t / 2 : ( kh ? my - kh / 2 : my );
  const int v_end   = h_double ? my - g - t / 2 + t : ( kh ? my - kh / 2 + kh : my );

  // Single and heavy arms
  if ( right == 1 || right == 2 )
    hline (h_start, x0 + w, my, thickness(right));

  if ( left == 1 || left == 2 )
    hline (x0, h_end, my, thickness(left));

  if ( down == 1 || down == 2 )
    vline (v_start, y0 + h, mx, thickness(down));

  if ( up == 1 || up == 2 )
    vline (y0, v_end, mx, thickness(up));

  // Double arms
  const int top = my - g;
  const int bottom = my + g;
  const int lx = mx - g;
  const int rx = mx + g;
  const int vk = ( kv ? kv : 0 );
  const int hk = ( kh ? kh : 0 );

  if ( right == 3 )
  {
    const int top_start = ( up == 3 ) ? rx - t / 2
                        : ( down == 3 ) ? lx - t / 2
                        : ( vk ? mx - vk / 2 : mx );
    const int bottom_start = ( down == 3 ) ? rx - t / 2
                           : ( up == 3 ) ? lx - t / 2
                           : ( vk ? mx - vk / 2 : mx );
    hline (top_start, x0 + w, top, t);
    hline (bottom_start, x0 + w, bottom, t);
  }

  if ( left == 3 )
  {
    const int top_end = ( up == 3 ) ? lx - t / 2 + t
                      : ( down == 3 ) ? rx - t / 2 + t
                      : ( vk ? mx - vk / 2 + vk : mx );
    const int bottom_end = ( down == 3 ) ? lx - t / 2 + t
                         : ( up == 3 ) ? rx - t / 2 + t
                         : ( vk ? mx - vk / 2 + vk : mx );
    hline (x0, top_end, top, t);
    hline (x0, bottom_end, bottom, t);
  }

  if ( down == 3 )
  {
    const int left_start = ( left == 3 ) ? bottom - t / 2
                         : ( right == 3 ) ? top - t / 2
                         : ( hk ? my - hk / 2 : my );
    const int right_start = ( right == 3 ) ? bottom - t / 2
                          : ( left == 3 ) ? top - t / 2
                          : ( hk ? my - hk / 2 : my );
    vline (left_start, y0 + h, lx, t);
    vline (right_start, y0 + h, rx, t);
  }

  if ( up == 3 )
  {
    const int left_end = ( left == 3 ) ? top - t / 2 + t
                       : ( right == 3 ) ? bottom - t / 2 + t
                       : ( hk ? my - hk / 2 + hk : my );
    const int right_end = ( right == 3 ) ? top - t / 2 + t
                        : ( left == 3 ) ? bottom - t / 2 + t
                        : ( hk ? my - hk / 2 + hk : my );
    vline (y0, left_end, lx, t);
    vline (y0, right_end, rx, t);
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::drawBlockCharacter ( wchar_t code, int px, int py, int
                                    , const RGB& fg, const RGB& bg ) -> bool
{
  if ( code < 0x2580 || code > 0x259f )
    return false;

  (void)bg;
  const int w = cell_width;
  const int h = cell_height;
  const int hw = w / 2;
  const int hh = h / 2;

  auto upper = [h] (int eighths) { return h * eighths / 8; };
  auto leftw = [w] (int eighths) { return w * eighths / 8; };

  // Quadrant bits: 1 = upper left, 2 = upper right, 4 = lower left, 8 = lower right
  auto quadrants = [this, px, py, w, h, hw, hh, &fg] (int bits)
  {
    if ( bits & 1 ) fillRect (px, py, hw, hh, fg);
    if ( bits & 2 ) fillRect (px + hw, py, w - hw, hh, fg);
    if ( bits & 4 ) fillRect (px, py + hh, hw, h - hh, fg);
    if ( bits & 8 ) fillRect (px + hw, py + hh, w - hw, h - hh, fg);
  };

  if ( code == 0x2580 )  // ▀ upper half
    fillRect (px, py, w, upper(4), fg);
  else if ( code >= 0x2581 && code <= 0x2588 )  // ▁ .. █ lower eighths
  {
    const int n = int(code - 0x2580);
    const int y = upper(8 - n);
    fillRect (px, py + y, w, h - y, fg);
  }
  else if ( code >= 0x2589 && code <= 0x258f )  // ▉ .. ▏ left eighths
    fillRect (px, py, leftw(8 - int(code - 0x2588)), h, fg);
  else if ( code == 0x2590 )  // ▐ right half
    fillRect (px + hw, py, w - hw, h, fg);
  else if ( code >= 0x2591 && code <= 0x2593 )  // ░ ▒ ▓ shades
    fillRect (px, py, w, h, fg, uInt8(64 * int(code - 0x2590)));
  else if ( code == 0x2594 )  // ▔ upper eighth
    fillRect (px, py, w, upper(1), fg);
  else if ( code == 0x2595 )  // ▕ right eighth
    fillRect (px + w - leftw(1), py, leftw(1), h, fg);
  else
  {
    static constexpr std::array<int, 10> quadrant_bits
    {{ 4, 8, 1, 1 | 4 | 8, 1 | 8, 1 | 2 | 4, 1 | 2 | 8, 2, 2 | 4, 2 | 4 | 8 }};
    quadrants (quadrant_bits[std::size_t(code - 0x2596)]);
  }

  return true;
}

//----------------------------------------------------------------------
void FSdlOutput::drawCanvasCell (const FChar& fchar, int px, int py)
{
  const auto id = uInt32(fchar.ch[1]);
  const int column = int(fchar.ch[2]) - 1;
  const int line = int(fchar.ch[3]) - 1;
  auto iter = canvas_list.find(id);

  if ( iter == canvas_list.end() || column < 0 || line < 0 )
    return;

  auto& canvas = iter->second;

  if ( ! canvas.widget )
    return;

  const int width = int(canvas.widget->getWidth()) * cell_width;
  const int height = int(canvas.widget->getHeight()) * cell_height;

  if ( width <= 0 || height <= 0 )
    return;

  // (Re)create the canvas texture when its size has changed
  if ( ! canvas.texture || canvas.width != width || canvas.height != height )
  {
    if ( canvas.texture )
      SDL_DestroyTexture (canvas.texture);

    canvas.texture = SDL_CreateTexture ( renderer
                                       , SDL_PIXELFORMAT_RGBA8888
                                       , SDL_TEXTUREACCESS_TARGET
                                       , width, height );
    canvas.width = width;
    canvas.height = height;
    canvas.needs_redraw = true;

    if ( ! canvas.texture )
      return;

    SDL_SetTextureBlendMode (canvas.texture, SDL_BLENDMODE_BLEND);
  }

  if ( canvas.needs_redraw )
  {
    canvas.needs_redraw = false;
    SDL_Texture* previous_target = SDL_GetRenderTarget(renderer);
    SDL_SetRenderTarget (renderer, canvas.texture);
    SDL_SetRenderDrawColor (renderer, 0, 0, 0, 0);
    SDL_RenderClear (renderer);

    if ( canvas.draw_function )
      canvas.draw_function (renderer, width, height);

    SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderTarget (renderer, previous_target);
  }

  const SDL_FRect src{ float(column * cell_width), float(line * cell_height)
                     , float(cell_width), float(cell_height) };
  const SDL_FRect dst{ float(px), float(py)
                     , float(cell_width), float(cell_height) };
  SDL_RenderTexture (renderer, canvas.texture, &src, &dst);

  // Darken the cell if it is covered by a window shadow
  if ( fchar.color.getFgColor() != FColor::Default
    || fchar.color.getBgColor() != FColor::Default )
    fillRect (px, py, cell_width, cell_height, getCellColors(fchar).bg, 170);
}

//----------------------------------------------------------------------
void FSdlOutput::drawCursor()
{
  if ( cursor_hidden || ! vterm )
    return;

  const int x = cursor_pos.getX();
  const int y = cursor_pos.getY();

  if ( x < 0 || y < 0 || x >= columns || y >= lines
    || x >= vterm->size.width || y >= vterm->size.height )
    return;

  const auto colors = getCellColors(vterm->getFChar(x, y));
  const int px = x * cell_width;
  const int py = y * cell_height;

  if ( cursor_mode == CursorMode::Overwrite )  // Block cursor
    fillRect (px, py, cell_width, cell_height, colors.fg, 160);
  else  // Underline cursor
  {
    const int k = std::max(2, cell_height / 8);
    fillRect (px, py + cell_height - k, cell_width, k, colors.fg);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::fillRect ( int x, int y, int w, int h
                          , const RGB& color, uInt8 alpha ) const
{
  if ( w <= 0 || h <= 0 )
    return;

  const SDL_FRect rect{float(x), float(y), float(w), float(h)};
  SDL_SetRenderDrawColor (renderer, color.r, color.g, color.b, alpha);
  SDL_RenderFillRect (renderer, &rect);
}

//----------------------------------------------------------------------
namespace
{

auto themeNameOf (const std::string& path) -> std::string
{
  // "/path/to/motif.ini" -> "motif"
  auto name = path.substr(path.find_last_of('/') + 1);  // npos + 1 == 0

  if ( name.size() > 4 && name.compare(name.size() - 4, 4, ".ini") == 0 )
    name.resize(name.size() - 4);

  return name;
}

}  // namespace

//----------------------------------------------------------------------
void FSdlOutput::loadTheme()
{
  std::string request = theme_request;

  if ( request.empty() )
    if ( const char* env = std::getenv("FINALCUT_SDL_THEME") )
      request = env;

  if ( request.empty() )
    return;

  const auto path = FSdlTheme::findThemeFile(request);

  if ( path.empty() )
  {
    std::cerr << "FINAL CUT: Theme \"" << request << "\" not found\n";
    return;
  }

  applyTheme (path, themeNameOf(path));
}

//----------------------------------------------------------------------
auto FSdlOutput::applyTheme (const std::string& path, const std::string& name)
    -> bool
{
  // Loads a theme file and makes it the active theme. The widget colors
  // and the style table are rebuilt; the palette and the screen are
  // updated by the caller (see changeTheme).
  FSdlTheme new_theme{};

  if ( ! new_theme.load(path) )
    return false;

  theme = new_theme;
  theme_name = name;

  // Fast lookup: private palette index -> style
  const auto slot_count = FSdlTheme::getSlots().size();
  style_by_index.assign(slot_count, nullptr);

  for (std::size_t i{0}; i < slot_count; i++)
    style_by_index[i] = theme.getStyleForColor(FSdlTheme::SLOT_COLOR_BASE + int(i));

  return true;
}

//----------------------------------------------------------------------
auto FSdlOutput::changeTheme (const std::string& name) -> bool
{
  // Switches the theme of the running window. The caller should redraw
  // the widgets afterwards (e.g. getRootWidget()->redraw()), because
  // widget shadows and indicators depend on the theme as well.
  const auto path = FSdlTheme::findThemeFile(name);

  if ( path.empty() )
    return false;

  theme_request = name;  // used if the window is not open yet

  if ( ! instance )
    return true;

  if ( ! instance->applyTheme(path, name) )
    return false;

  // The window is running: set up the widget colors of the new theme
  // (at startup this is done by the constructor and initTerminal)
  instance->theme.initFallbackColors(default16ColorTheme{});
  FSdlThemeColors::theme = &instance->theme;
  FWidget::setColorTheme<FSdlThemeColors>();

  // The palette entries of the new theme (palette.N) replace the old ones
  instance->redefineColorPalette();
  instance->full_redraw = true;  // repaint every cell with the new style
  instance->needs_present = true;
  return true;
}

//----------------------------------------------------------------------
auto FSdlOutput::getThemeNames() -> std::vector<std::string>
{
  return FSdlTheme::getThemeNames();
}

//----------------------------------------------------------------------
auto FSdlOutput::toRGB (const FSdlTheme::RGB& c) -> RGB
{
  return {c.r, c.g, c.b};
}

//----------------------------------------------------------------------
auto FSdlOutput::fromRGB (const RGB& c) -> FSdlTheme::RGB
{
  return {c.r, c.g, c.b};
}

//----------------------------------------------------------------------
auto FSdlOutput::resolveColor (FColor color, const RGB& default_rgb) const -> RGB
{
  if ( color == FColor::Default )
    return default_rgb;

  const auto index = int(color);

  if ( index < 256 )
    return palette[std::size_t(index)];

  // Private theme color of a widget color slot
  const auto& entries = theme.getPaletteEntries();
  const auto iter = entries.find(index);

  if ( iter != entries.end() )
    return toRGB(iter->second);

  const auto fallback = theme.getFallbackColor(index);

  if ( fallback == FColor::Default )
    return default_rgb;

  return palette[std::size_t(fallback) & 0xff];
}

//----------------------------------------------------------------------
auto FSdlOutput::getEffectiveBgIndex (const FChar& fchar) const -> int
{
  const bool swapped = fchar.isBitSet(FAttribute::set::reverse)
                    || fchar.isBitSet(FAttribute::set::standout);
  const auto color = swapped ? fchar.color.getFgColor()
                             : fchar.color.getBgColor();
  return ( color == FColor::Default ) ? -1 : int(color);
}

//----------------------------------------------------------------------
auto FSdlOutput::styleAt (int x, int y) const -> const Style*
{
  if ( ! vterm || x < 0 || y < 0
    || x >= std::min(vterm->size.width, columns)
    || y >= std::min(vterm->size.height, lines) )
    return nullptr;

  const auto& fchar = vterm->getFChar(x, y);

  if ( fchar.ch[0] == CANVAS_MARKER )
    return nullptr;

  const int slot = getEffectiveBgIndex(fchar) - FSdlTheme::SLOT_COLOR_BASE;

  if ( slot < 0 || slot >= int(style_by_index.size()) )
    return nullptr;

  return style_by_index[std::size_t(slot)];
}

//----------------------------------------------------------------------
auto FSdlOutput::belongsTo (const Style* style, const Style* other) const -> bool
{
  if ( style == other )
    return true;

  if ( ! style || ! other || ! style->outer_edges )
    return false;

  const int group = FSdlTheme::getGroup(style->name);
  return group != 0 && FSdlTheme::getGroup(other->name) == group;
}

//----------------------------------------------------------------------
auto FSdlOutput::getStyleEdges (int x, int y, const Style* style) const -> Edges
{
  const auto& fchar = vterm->getFChar(x, y);
  const int span = ( fchar.getCharWidth() == 2 ) ? 2 : 1;
  Edges edges{};
  edges.top    = ! belongsTo(style, styleAt(x, y - 1));
  edges.bottom = ! belongsTo(style, styleAt(x, y + 1));
  edges.left   = ! belongsTo(style, styleAt(x - 1, y));
  edges.right  = ! belongsTo(style, styleAt(x + span, y));
  return edges;
}

//----------------------------------------------------------------------
void FSdlOutput::fillStyledFace (int x, int y, int span, const Style* style, const RGB& bg)
{
  const int px = x * cell_width;
  const int py = y * cell_height;
  const int pw = span * cell_width;
  const RGB face = style->has_face ? toRGB(style->face) : bg;

  if ( ! style->has_gradient )
  {
    fillRect (px, py, pw, cell_height, face);
    return;
  }

  // Find the extent of the widget part in gradient direction
  int first{0};
  int last{0};
  int pos{0};

  if ( style->gradient_horizontal )
  {
    first = last = pos = x;

    while ( first > 0 && styleAt(first - 1, y) == style )
      first--;

    while ( styleAt(last + 1, y) == style )
      last++;
  }
  else
  {
    first = last = pos = y;

    while ( first > 0 && styleAt(x, first - 1) == style )
      first--;

    while ( styleAt(x, last + 1) == style )
      last++;
  }

  const float count = float(last - first + 1);
  const float t0 = float(pos - first) / count;
  const float t1 = float(pos - first + 1) / count;
  const RGB end = toRGB(style->gradient);

  auto mix = [&face, &end] (float t)
  {
    return SDL_FColor{ (float(face.r) + (float(end.r) - float(face.r)) * t) / 255.0F
                     , (float(face.g) + (float(end.g) - float(face.g)) * t) / 255.0F
                     , (float(face.b) + (float(end.b) - float(face.b)) * t) / 255.0F
                     , 1.0F };
  };

  const auto c0 = mix(t0);
  const auto c1 = mix(t1);
  const float fx0 = float(px);
  const float fy0 = float(py);
  const float fx1 = float(px + pw);
  const float fy1 = float(py + cell_height);
  const bool hz = style->gradient_horizontal;
  std::array<SDL_Vertex, 4> quad
  {{
    { {fx0, fy0}, c0,             {0.0F, 0.0F} },
    { {fx1, fy0}, hz ? c1 : c0,   {0.0F, 0.0F} },
    { {fx0, fy1}, hz ? c0 : c1,   {0.0F, 0.0F} },
    { {fx1, fy1}, c1,             {0.0F, 0.0F} }
  }};
  const std::array<int, 6> indices{{0, 1, 2, 2, 1, 3}};
  SDL_RenderGeometry ( renderer, nullptr, quad.data(), 4
                     , indices.data(), 6 );
}

//----------------------------------------------------------------------
void FSdlOutput::drawStyleEdges (int x, int y, int span, const Style* style, const RGB& bg)
{
  if ( style->bevel == FSdlTheme::Bevel::None && ! style->has_outline
    && style->radius == 0 )
    return;

  const auto edges = getStyleEdges(x, y, style);

  if ( ! (edges.top || edges.right || edges.bottom || edges.left) )
    return;

  const RGB face = style->has_face ? toRGB(style->face) : bg;
  const int px = x * cell_width;
  const int py = y * cell_height;
  const int pw = span * cell_width;
  drawBevelRect (px, py, pw, cell_height, edges, style, face);

  if ( style->radius > 0 )
    drawRoundedCorners (px, py, pw, cell_height, edges, style, face, x, y);
}

//----------------------------------------------------------------------
void FSdlOutput::drawBevelRect ( int rx, int ry, int rw, int rh
                               , const Edges& edges, const Style* style
                               , const RGB& face )
{
  // Draws outline and bevel lines on the given sides of a rectangle

  auto drawFrameLine = [this, rx, ry, rw, rh, &edges] ( int o
                                                      , const RGB& top_left
                                                      , const RGB& bottom_right )
  {
    if ( edges.top )
    {
      const int x0 = rx + (edges.left ? o : 0);
      const int x1 = rx + rw - (edges.right ? o + 1 : 0);
      fillRect (x0, ry + o, x1 - x0, 1, top_left);
    }

    if ( edges.left )
    {
      const int y0 = ry + (edges.top ? o : 0);
      const int y1 = ry + rh - (edges.bottom ? o + 1 : 0);
      fillRect (rx + o, y0, 1, y1 - y0, top_left);
    }

    if ( edges.bottom )
    {
      const int x0 = rx + (edges.left ? o : 0);
      const int x1 = rx + rw - (edges.right ? o : 0);
      fillRect (x0, ry + rh - 1 - o, x1 - x0, 1, bottom_right);
    }

    if ( edges.right )
    {
      const int y0 = ry + (edges.top ? o : 0);
      const int y1 = ry + rh - (edges.bottom ? o : 0);
      fillRect (rx + rw - 1 - o, y0, 1, y1 - y0, bottom_right);
    }
  };

  int inset{0};

  if ( style->has_outline )
  {
    const RGB outline = toRGB(style->outline);

    for (int o{0}; o < style->outline_width; o++)
      drawFrameLine (o, outline, outline);

    inset = style->outline_width;
  }

  if ( style->bevel == FSdlTheme::Bevel::None )
    return;

  const RGB light  = style->has_light ? toRGB(style->light)
                                      : toRGB(FSdlTheme::deriveColor(fromRGB(face), 1.6F));
  const RGB dark   = style->has_dark ? toRGB(style->dark)
                                     : toRGB(FSdlTheme::deriveColor(fromRGB(face), 0.5F));
  const RGB light2 = style->has_light2 ? toRGB(style->light2) : light;
  const RGB dark2  = style->has_dark2 ? toRGB(style->dark2) : dark;
  int width = style->bevel_width;

  for (int i{0}; i < width || (style->bevel == FSdlTheme::Bevel::Etched && i < 2); i++)
  {
    RGB top_left{};
    RGB bottom_right{};
    const bool outer = ( i == 0 );

    switch ( style->bevel )
    {
      case FSdlTheme::Bevel::Raised:
        top_left = outer ? light : light2;
        bottom_right = outer ? dark : dark2;
        break;

      case FSdlTheme::Bevel::Sunken:
        top_left = outer ? dark2 : dark;
        bottom_right = outer ? light : light2;
        break;

      case FSdlTheme::Bevel::Etched:
        top_left = outer ? dark : light;
        bottom_right = outer ? light : dark;
        width = 2;
        break;

      default:
        return;
    }

    drawFrameLine (inset + i, top_left, bottom_right);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawRoundedCorners ( int rx, int ry, int rw, int rh
                                    , const Edges& edges, const Style* style
                                    , const RGB& face, int x, int y )
{
  const int r = std::min(style->radius, std::min(rw, rh) / 2);

  if ( r <= 0 )
    return;

  const int ow = style->has_outline ? style->outline_width : 0;
  const RGB border = style->has_outline ? toRGB(style->outline) : face;

  // Color outside the rounded corner = background of the neighbor cell
  auto outsideColor = [this, x, y] (int dx)
  {
    const int nx = x + dx;

    if ( ! vterm || nx < 0 || nx >= std::min(vterm->size.width, columns) )
      return palette[0];

    return getCellColors(vterm->getFChar(nx, y)).bg;
  };

  struct Corner
  {
    bool active;
    int  ox;   // corner box origin
    int  oy;
    int  cx2;  // circle center (doubled coordinates)
    int  cy2;
    int  side;
  };

  const std::array<Corner, 4> corners
  {{
    { edges.top && edges.left,     rx,          ry,          2 * (rx + r),      2 * (ry + r),      -1 },
    { edges.top && edges.right,    rx + rw - r, ry,          2 * (rx + rw - r), 2 * (ry + r),      +1 },
    { edges.bottom && edges.left,  rx,          ry + rh - r, 2 * (rx + r),      2 * (ry + rh - r), -1 },
    { edges.bottom && edges.right, rx + rw - r, ry + rh - r, 2 * (rx + rw - r), 2 * (ry + rh - r), +1 }
  }};

  for (const auto& corner : corners)
  {
    if ( ! corner.active )
      continue;

    const RGB outside = outsideColor(corner.side);
    std::vector<SDL_FPoint> outside_points{};
    std::vector<SDL_FPoint> border_points{};

    for (int j{0}; j < r; j++)
    {
      for (int i{0}; i < r; i++)
      {
        const int px = corner.ox + i;
        const int py = corner.oy + j;
        const float dx = float(2 * px + 1 - corner.cx2) / 2.0F;
        const float dy = float(2 * py + 1 - corner.cy2) / 2.0F;
        const float d = std::sqrt(dx * dx + dy * dy);

        if ( d > float(r) )
          outside_points.push_back({float(px), float(py)});
        else if ( ow > 0 && d > float(r - ow) )
          border_points.push_back({float(px), float(py)});
      }
    }

    SDL_SetRenderDrawColor (renderer, outside.r, outside.g, outside.b, 255);
    SDL_RenderPoints (renderer, outside_points.data(), int(outside_points.size()));
    SDL_SetRenderDrawColor (renderer, border.r, border.g, border.b, 255);
    SDL_RenderPoints (renderer, border_points.data(), int(border_points.size()));
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::drawIndicator (int x, int y, const CellColors& colors) -> bool
{
  // Replaces "[ ]", "[×]", "( )" and "(●)" with drawn check boxes
  // and radio buttons

  const int max_x = std::min(vterm->size.width, columns);

  auto charAt = [this, y, max_x] (int cx) -> wchar_t
  {
    if ( cx < 0 || cx >= max_x )
      return L'\0';

    return vterm->getFChar(cx, y).ch[0];
  };

  const wchar_t ch = charAt(x);
  int mid = x;

  if ( ch == L'[' || ch == L'(' )
    mid = x + 1;
  else if ( ch == L']' || ch == L')' )
    mid = x - 1;

  const wchar_t left = charAt(mid - 1);
  const wchar_t center = charAt(mid);
  const wchar_t right = charAt(mid + 1);
  const bool is_checkbox = left == L'[' && right == L']'
                        && (center == L' ' || center == 0x00d7 || center == 0x221a);
  const bool is_radio = left == L'(' && right == L')'
                     && (center == L' ' || center == 0x25cf || center == 0x2022);

  if ( ! is_checkbox && ! is_radio )
    return false;

  // Draw the whole indicator, clipped to the current cell
  const SDL_Rect clip{x * cell_width, y * cell_height, cell_width, cell_height};
  SDL_SetRenderClipRect (renderer, &clip);
  const int mid_px = mid * cell_width;
  const int py = y * cell_height;

  if ( is_checkbox )
    drawCheckBox (mid_px, py, cell_height, center != L' ', colors);
  else
    drawRadioButton (mid_px, py, cell_height, center != L' ', colors);

  SDL_SetRenderClipRect (renderer, nullptr);
  return true;
}

//----------------------------------------------------------------------
void FSdlOutput::drawCheckBox ( int mid_px, int py, int, bool checked
                              , const CellColors& colors )
{
  const auto* style = theme.getIndicatorStyle();
  const int size = std::max(8, std::min(cell_height * 7 / 10, 3 * cell_width - 2));
  const int x0 = mid_px + cell_width / 2 - size / 2;
  const int y0 = py + (cell_height - size) / 2;
  const RGB face = style->has_face ? toRGB(style->face) : colors.bg;
  fillRect (x0, y0, size, size, face);
  Edges all{true, true, true, true};

  if ( style->bevel == FSdlTheme::Bevel::None && ! style->has_outline )
  {
    Style outline_style{};
    outline_style.has_outline = true;
    outline_style.outline = fromRGB(colors.fg);
    drawBevelRect (x0, y0, size, size, all, &outline_style, face);
  }
  else
    drawBevelRect (x0, y0, size, size, all, style, face);

  if ( ! checked )
    return;

  const RGB mark = style->has_mark ? toRGB(style->mark) : colors.fg;
  const int thickness = std::max(2, size / 6);
  SDL_SetRenderDrawColor (renderer, mark.r, mark.g, mark.b, 255);
  const float s = float(size);

  for (int t{0}; t < thickness; t++)
  {
    const float o = float(t) - float(thickness) / 2.0F;
    const std::array<SDL_FPoint, 3> check
    {{
      { float(x0) + 0.22F * s, float(y0) + 0.50F * s + o },
      { float(x0) + 0.42F * s, float(y0) + 0.70F * s + o },
      { float(x0) + 0.80F * s, float(y0) + 0.28F * s + o }
    }};
    SDL_RenderLines (renderer, check.data(), 3);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawRadioButton ( int mid_px, int py, int, bool checked
                                 , const CellColors& colors )
{
  const auto* style = theme.getIndicatorStyle();
  const int size = std::max(8, std::min(cell_height * 7 / 10, 3 * cell_width - 2));
  const float radius = float(size) / 2.0F;
  const float cx = float(mid_px) + float(cell_width) / 2.0F;
  const float cy = float(py) + float(cell_height) / 2.0F;
  const RGB face = style->has_face ? toRGB(style->face) : colors.bg;
  const RGB mark = style->has_mark ? toRGB(style->mark) : colors.fg;
  const RGB light = style->has_light ? toRGB(style->light)
                                     : toRGB(FSdlTheme::deriveColor(fromRGB(face), 1.6F));
  const RGB dark = style->has_dark ? toRGB(style->dark)
                                   : toRGB(FSdlTheme::deriveColor(fromRGB(face), 0.5F));
  const bool sunken = ( style->bevel != FSdlTheme::Bevel::Raised );

  if ( theme.getRadioShape() == FSdlTheme::RadioShape::Diamond )
  {
    // Motif style diamond
    const RGB fill = checked ? mark : face;
    const SDL_FColor fc{ float(fill.r) / 255.0F, float(fill.g) / 255.0F
                       , float(fill.b) / 255.0F, 1.0F };
    const std::array<SDL_Vertex, 4> diamond
    {{
      { {cx, cy - radius}, fc, {0.0F, 0.0F} },
      { {cx + radius, cy}, fc, {0.0F, 0.0F} },
      { {cx, cy + radius}, fc, {0.0F, 0.0F} },
      { {cx - radius, cy}, fc, {0.0F, 0.0F} }
    }};
    const std::array<int, 6> indices{{0, 1, 2, 0, 2, 3}};
    SDL_RenderGeometry (renderer, nullptr, diamond.data(), 4, indices.data(), 6);
    const RGB top_left = sunken ? dark : light;
    const RGB bottom_right = sunken ? light : dark;

    for (int t{0}; t < 2; t++)
    {
      const float r = radius - float(t);
      SDL_SetRenderDrawColor (renderer, top_left.r, top_left.g, top_left.b, 255);
      SDL_RenderLine (renderer, cx - r, cy, cx, cy - r);
      SDL_RenderLine (renderer, cx, cy - r, cx + r, cy);
      SDL_SetRenderDrawColor (renderer, bottom_right.r, bottom_right.g, bottom_right.b, 255);
      SDL_RenderLine (renderer, cx + r, cy, cx, cy + r);
      SDL_RenderLine (renderer, cx, cy + r, cx - r, cy);
    }

    return;
  }

  // Round radio button
  const RGB ring = style->has_outline ? toRGB(style->outline) : colors.fg;
  const bool bevel_ring = ! style->has_outline
                       && style->bevel != FSdlTheme::Bevel::None;
  const float ring_width = style->has_outline ? float(style->outline_width) : 1.5F;
  const int x0 = int(cx - radius) - 1;
  const int y0 = int(cy - radius) - 1;
  const int box = size + 2;

  for (int j{0}; j < box; j++)
  {
    for (int i{0}; i < box; i++)
    {
      const float dx = float(x0 + i) + 0.5F - cx;
      const float dy = float(y0 + j) + 0.5F - cy;
      const float d = std::sqrt(dx * dx + dy * dy);

      if ( d > radius )
        continue;

      RGB color = face;

      if ( d > radius - ring_width )
      {
        if ( bevel_ring )
          color = ( (dx + dy < 0.0F) == sunken ) ? dark : light;
        else
          color = ring;
      }
      else if ( checked && d <= radius * 0.45F )
        color = mark;

      fillRect (x0 + i, y0 + j, 1, 1, color);
    }
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawEtchedArms ( uInt8 arms, int px, int py
                                , const RGB& dark, const RGB& light )
{
  // Draws light box drawing lines as an etched groove

  const int w = cell_width;
  const int h = cell_height;
  const bool up    = (arms & 0x03) != 0;
  const bool right = (arms & 0x0c) != 0;
  const bool down  = (arms & 0x30) != 0;
  const bool left  = (arms & 0xc0) != 0;
  const int mx = px + w / 2;
  const int my = py + h / 2;

  // Dark lines
  if ( right )
    fillRect (mx, my, px + w - mx, 1, dark);

  if ( left )
    fillRect (px, my, mx + 1 - px, 1, dark);

  if ( down )
    fillRect (mx, my, 1, py + h - my, dark);

  if ( up )
    fillRect (mx, py, 1, my + 1 - py, dark);

  // Light lines (one pixel below or right of the dark lines)
  if ( right )
  {
    const int x0 = down ? mx + 1 : mx;
    fillRect (x0, my + 1, px + w - x0, 1, light);
  }

  if ( left )
  {
    const int x1 = down ? mx : mx + 2;
    fillRect (px, my + 1, x1 - px, 1, light);
  }

  if ( down )
  {
    const int y0 = right ? my + 1 : my;
    fillRect (mx + 1, y0, 1, py + h - y0, light);
  }

  if ( up )
  {
    const int y1 = right ? my : my + 2;
    fillRect (mx + 1, py, 1, y1 - py, light);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawRoundedFrameCorner (uInt8 arms, int px, int py, const RGB& color)
{
  // Draws ┌ ┐ └ ┘ as rounded corners

  const int w = cell_width;
  const int h = cell_height;
  const int mx = px + w / 2;
  const int my = py + h / 2;
  const int r = std::max(2, std::min(w - w / 2, h - h / 2) - 1);
  const bool right = (arms & 0x0c) != 0;
  const bool down  = (arms & 0x30) != 0;
  const int cx = right ? mx + r : mx - r;
  const int cy = down ? my + r : my - r;

  // Straight parts from the end of the arc to the cell border
  if ( right )
    fillRect (mx + r, my, px + w - (mx + r), 1, color);
  else
    fillRect (px, my, mx - r - px + 1, 1, color);

  if ( down )
    fillRect (mx, my + r, 1, py + h - (my + r), color);
  else
    fillRect (mx, py, 1, my - r - py + 1, color);

  // Quarter circle
  std::vector<SDL_FPoint> points{};
  const int steps = 8 * r;

  for (int i{0}; i <= steps; i++)
  {
    const double a = (M_PI / 2.0) * double(i) / double(steps);
    const double dx = double(r) * std::cos(a);
    const double dy = double(r) * std::sin(a);
    const float x = float(cx + (right ? -1 : 1) * int(std::lround(dx)));
    const float y = float(cy + (down ? -1 : 1) * int(std::lround(dy)));
    points.push_back({x, y});
  }

  SDL_SetRenderDrawColor (renderer, color.r, color.g, color.b, 255);
  SDL_RenderPoints (renderer, points.data(), int(points.size()));
}

//----------------------------------------------------------------------
void FSdlOutput::present()
{
  if ( ! renderer || ! screen )
    return;

  SDL_SetRenderTarget (renderer, nullptr);
  const auto& bg = palette[0];
  SDL_SetRenderDrawColor (renderer, bg.r, bg.g, bg.b, 255);
  SDL_RenderClear (renderer);
  const SDL_FRect dst{ 0.0F, 0.0F
                     , float(columns * cell_width)
                     , float(lines * cell_height) };
  SDL_RenderTexture (renderer, screen, nullptr, &dst);
  drawCursor();
  drawAppMenu();
  SDL_RenderPresent (renderer);
  needs_present = false;

  if ( window && (SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN) )
    SDL_ShowWindow (window);
}

//----------------------------------------------------------------------
auto FSdlOutput::handleEvent (const SDL_Event& event) -> bool
{
  switch ( event.type )
  {
    case SDL_EVENT_KEY_DOWN:
      return handleKeyDown(event);

    case SDL_EVENT_TEXT_INPUT:
      return handleTextInput(event);

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
      return handleMouseButton(event);

    case SDL_EVENT_MOUSE_MOTION:
      return handleMouseMotion(event);

    case SDL_EVENT_MOUSE_WHEEL:
      return handleMouseWheel(event);

    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_RESIZED:
      handleWindowResize();
      return false;

    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
      pixel_density = SDL_GetWindowPixelDensity(window);
      handleWindowResize();
      return false;

    case SDL_EVENT_WINDOW_EXPOSED:
    case SDL_EVENT_WINDOW_SHOWN:
    case SDL_EVENT_WINDOW_RESTORED:
      needs_present = true;
      return false;

    case SDL_EVENT_RENDER_TARGETS_RESET:
    case SDL_EVENT_RENDER_DEVICE_RESET:
      redrawAllCells();
      return false;

    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      handleCloseRequest();
      return true;

    default:
      return false;
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::handleKeyDown (const SDL_Event& event) -> bool
{
  skip_text_input = false;
  auto key = event.key.key;
  // Shift+Tab can arrive with a keysym that is not SDLK_TAB (X11 ISO_Left_Tab);
  // the physical key is still the Tab key
  if ( event.key.scancode == SDL_SCANCODE_TAB )
    key = SDLK_TAB;
  const auto mod = event.key.mod;
  const bool shift = (mod & SDL_KMOD_SHIFT) != 0;
  const bool ctrl  = (mod & SDL_KMOD_CTRL) != 0;
  const bool alt   = (mod & SDL_KMOD_LALT) != 0;  // AltGr stays text input
  const int  modifier = 1 + (shift ? 1 : 0) + (alt ? 2 : 0) + (ctrl ? 4 : 0);

  struct SpecialKey
  {
    SDL_Keycode sdl_key;
    FKey        plain;
    const char* csi_number;  // "1" for letter keys
    char        final_char;
  };

  static const std::array<SpecialKey, 22> special_keys
  {{
    { SDLK_UP,       FKey::Up,        "1",  'A' },
    { SDLK_DOWN,     FKey::Down,      "1",  'B' },
    { SDLK_RIGHT,    FKey::Right,     "1",  'C' },
    { SDLK_LEFT,     FKey::Left,      "1",  'D' },
    { SDLK_HOME,     FKey::Home,      "1",  'H' },
    { SDLK_END,      FKey::End,       "1",  'F' },
    { SDLK_INSERT,   FKey::Insert,    "2",  '~' },
    { SDLK_DELETE,   FKey::Del_char,  "3",  '~' },
    { SDLK_PAGEUP,   FKey::Page_up,   "5",  '~' },
    { SDLK_PAGEDOWN, FKey::Page_down, "6",  '~' },
    { SDLK_F1,       FKey::F1,        "1",  'P' },
    { SDLK_F2,       FKey::F2,        "1",  'Q' },
    { SDLK_F3,       FKey::F3,        "1",  'R' },
    { SDLK_F4,       FKey::F4,        "1",  'S' },
    { SDLK_F5,       FKey::F5,        "15", '~' },
    { SDLK_F6,       FKey::F6,        "17", '~' },
    { SDLK_F7,       FKey::F7,        "18", '~' },
    { SDLK_F8,       FKey::F8,        "19", '~' },
    { SDLK_F9,       FKey::F9,        "20", '~' },
    { SDLK_F10,      FKey::F10,       "21", '~' },
    { SDLK_F11,      FKey::F11,       "23", '~' },
    { SDLK_F12,      FKey::F12,       "24", '~' }
  }};

  for (const auto& special : special_keys)
  {
    if ( special.sdl_key != key )
      continue;

    FKey fkey = special.plain;

    if ( modifier > 1 )
    {
      // Find the modified key with its xterm escape sequence
      std::string seq = "\033[";
      seq += special.csi_number;
      seq += ';';
      seq += std::to_string(modifier);
      seq += special.final_char;
      const auto found = lookupKeySequence(seq);

      if ( found != FKey::None )
        fkey = found;
    }

    injectKey (fkey);
    skip_text_input = true;
    return true;
  }

  FKey fkey{FKey::None};

  switch ( key )
  {
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      fkey = alt ? FKey::Meta_enter : FKey::Return;
      break;

    case SDLK_TAB:
      fkey = shift ? FKey::Back_tab : ( alt ? FKey::Meta_tab : FKey::Tab );
      break;

    case SDLK_BACKSPACE:
      fkey = FKey::Backspace;
      break;

    case SDLK_ESCAPE:
    case SDLK_AC_BACK:  // The back button of Android
      fkey = FKey::Escape;
      break;

    case SDLK_SPACE:
      if ( ctrl )
        fkey = FKey::Ctrl_space;
      else if ( alt )
        fkey = FKey::Meta_space;
      break;

    default:
      break;
  }

  if ( fkey == FKey::None && (ctrl || alt) && key >= 0x21 && key <= 0x7e )
  {
    if ( ctrl && key >= 'a' && key <= 'z' )
    {
      fkey = FKey(key - 'a' + 1);  // Ctrl-a ... Ctrl-z
    }
    else if ( alt && ! ctrl )
    {
      // Meta + character (with shift applied)
      auto shifted = SDL_GetKeyFromScancode ( event.key.scancode
                                            , SDL_Keymod(mod & SDL_KMOD_SHIFT)
                                            , false );

      if ( shifted < 0x21 || shifted > 0x7e )
        shifted = key;

      fkey = FKey(0x020000e0 + uInt32(shifted));
    }
  }

  if ( fkey == FKey::None )
    return false;  // A printable key arrives as SDL_EVENT_TEXT_INPUT

  injectKey (fkey);
  skip_text_input = true;
  return true;
}

//----------------------------------------------------------------------
auto FSdlOutput::handleTextInput (const SDL_Event& event) -> bool
{
#if defined(F_SDL_SCREEN_KEYBOARD)
  // An on-screen keyboard sends no text event for Backspace and Return, and
  // no key event for characters like "é": the next text is always new
  skip_text_input = false;
#endif

  if ( skip_text_input )  // Already handled as a key press
  {
    skip_text_input = false;
    return false;
  }

  bool queued{false};

  for (const auto ch : decodeUTF8(event.text.text))
  {
    injectKey (FKey(ch));
    queued = true;
  }

  return queued;
}

//----------------------------------------------------------------------
auto FSdlOutput::handleMouseButton (const SDL_Event& event) -> bool
{
  int column{0};
  int line{0};

  if ( ! pixelToCell(event.button.x, event.button.y, column, line) )
    return false;

  if ( handleAppMenuClick ( column, line
                          , event.type == SDL_EVENT_MOUSE_BUTTON_DOWN
                          , event.button.button ) )
  {
    // The menu changes only its own cells: show them now, because no
    // other change may follow that would make FINAL CUT repaint
    if ( needs_present )
      present();

    return true;
  }

  int code{-1};

  if ( event.button.button == SDL_BUTTON_LEFT )
    code = 0;
  else if ( event.button.button == SDL_BUTTON_MIDDLE )
    code = 1;
  else if ( event.button.button == SDL_BUTTON_RIGHT )
    code = 2;

  if ( code < 0 )
    return false;

  const bool pressed = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;

  if ( pressed )
    mouse_buttons |= (1 << code);
  else
    mouse_buttons &= ~(1 << code);

  mouse_column = column;
  mouse_line = line;
  injectSgrMouse (code, column, line, pressed);

  if ( pressed )
    keyboard_press = FPoint{column, line};

  // A swipe is no tap
  keyboard_tap = ! pressed && keyboard_press == FPoint{column, line};
  return true;
}

//----------------------------------------------------------------------
auto FSdlOutput::handleMouseMotion (const SDL_Event& event) -> bool
{
  int column{0};
  int line{0};

  if ( ! pixelToCell(event.motion.x, event.motion.y, column, line) )
    return false;

  handleAppMenuHover (column, line);

  if ( needs_present )
    present();

  if ( column == mouse_column && line == mouse_line )
    return false;  // Still the same cell

  mouse_column = column;
  mouse_line = line;

  if ( mouse_buttons == 0 )
    return false;  // FINAL CUT only needs movements with pressed buttons

  int code = ( mouse_buttons & 1 ) ? 0 : ( mouse_buttons & 2 ) ? 1 : 2;
  injectSgrMouse (32 + code, column, line, true);
  return true;
}

//----------------------------------------------------------------------
auto FSdlOutput::handleMouseWheel (const SDL_Event& event) -> bool
{
  int column{0};
  int line{0};

  if ( event.wheel.y == 0.0F
    || ! pixelToCell(event.wheel.mouse_x, event.wheel.mouse_y, column, line) )
    return false;

  auto direction = event.wheel.y;

  if ( event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED )
    direction = -direction;

  injectSgrMouse ((direction > 0.0F) ? 64 : 65, column, line, true);
  return true;
}

//----------------------------------------------------------------------
void FSdlOutput::handleWindowResize()
{
  if ( ! window )
    return;

  int width{0};
  int height{0};
  SDL_GetWindowSizeInPixels (window, &width, &height);
  const int cols = std::max(10, width / cell_width);
  const int rows = std::max(5, height / cell_height);
  needs_present = true;

  if ( cols == new_columns && rows == new_lines )
    return;

  new_columns = cols;
  new_lines = rows;

  if ( new_columns == columns && new_lines == lines )
    return;

  if ( ! resize_pending )
  {
    resize_pending = true;
    FTermData::getInstance().setTermResized(true);  // Calls FApplication
  }
}

//----------------------------------------------------------------------
void FSdlOutput::handleCloseRequest() const
{
  auto main_widget = FWidget::getMainWidget();

  if ( main_widget )
    main_widget->close();
  else if ( auto app = FApplication::getApplicationObject() )
    app->quit();
}

//----------------------------------------------------------------------
void FSdlOutput::initKeySequenceMap()
{
  // Builds a lookup table: escape sequence -> FKey

  for (const auto& entry : FKeyMap::getKeyMap())
  {
    if ( entry.length > 0 && entry.num != FKey::None )
    {
      std::string seq(entry.string.data(), std::size_t(entry.length));
      key_sequence_map.emplace(seq, entry.num);
    }
  }

  for (const auto& entry : FKeyMap::getKeyCapMap())
  {
    if ( entry.string && entry.length > 0 && entry.num != FKey::None )
    {
      std::string seq(entry.string, std::size_t(entry.length));
      key_sequence_map.emplace(seq, entry.num);
    }
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::lookupKeySequence (const std::string& seq) const -> FKey
{
  const auto iter = key_sequence_map.find(seq);
  return ( iter != key_sequence_map.end() ) ? iter->second : FKey::None;
}

//----------------------------------------------------------------------
void FSdlOutput::injectKey (FKey fkey) const
{
  FKeyboard::getInstance().injectKey(fkey);
}

//----------------------------------------------------------------------
void FSdlOutput::injectSgrMouse (int code, int column, int line, bool pressed)
{
  // Creates an xterm SGR mouse report and passes it
  // to the mouse parser of FINAL CUT

  const auto mod = SDL_GetModState();

  if ( mod & SDL_KMOD_SHIFT )
    code += 4;

  if ( mod & SDL_KMOD_LALT )
    code += 8;

  if ( mod & SDL_KMOD_CTRL )
    code += 16;

  std::string report = "\033[<";
  report += std::to_string(code);
  report += ';';
  report += std::to_string(column + 1);
  report += ';';
  report += std::to_string(line + 1);
  report += pressed ? 'M' : 'm';

  FKeyboard::keybuffer buffer{};

  for (const auto ch : report)
    buffer.push(ch);

  auto& mouse = FMouseControl::getInstance();
  mouse.setRawData (FMouse::MouseType::Sgr, buffer);
  mouse.processEvent (FObjectTimer::getCurrentTime());
  mouse.clearEvent();
}

//----------------------------------------------------------------------
//----------------------------------------------------------------------
// Application menu: a fixed "≡" at the top right of the window. A click on
// it opens a menu with the themes, the font and size of the button, and
// Quit. The backend draws it on top of the screen and handles its mouse
// events; the widgets of the program are not involved.

namespace
{

enum AppMenuKind { KindPage, KindTheme, KindFont, KindSize, KindBack
                 , KindSeparator, KindQuit };

auto appMenuMarker (bool active) -> std::string
{
  return active ? "● " : "  ";  // "●" marks the current choice
}

auto utf8ToWide (const std::string& text) -> std::wstring
{
  // Decodes UTF-8 (the characters of the menu labels are in the BMP)
  std::wstring out{};

  for (std::size_t i{0}; i < text.size(); )
  {
    const auto c = static_cast<unsigned char>(text[i]);
    char32_t code{c};
    std::size_t length{1};

    if ( c >= 0xF0 )
    {
      code = c & 0x07;
      length = 4;
    }
    else if ( c >= 0xE0 )
    {
      code = c & 0x0F;
      length = 3;
    }
    else if ( c >= 0xC0 )
    {
      code = c & 0x1F;
      length = 2;
    }

    for (std::size_t k{1}; k < length && i + k < text.size(); k++)
      code = (code << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);

    out.push_back(wchar_t(code));
    i += length;
  }

  return out;
}

auto labelWidth (const std::string& label) -> std::size_t
{
  // Number of characters (continuation bytes of UTF-8 are not counted)
  std::size_t width{0};

  for (const auto ch : label)
    if ( (static_cast<unsigned char>(ch) & 0xC0) != 0x80 )
      width++;

  return width;
}

auto listMonoFonts() -> std::vector<std::pair<std::string, std::string>>
{
  // Monospace fonts from fontconfig: (family name, file path)
  std::vector<std::pair<std::string, std::string>> fonts{};
  FILE* pipe = popen("fc-list :spacing=mono file family 2>/dev/null", "r");

  if ( ! pipe )
    return fonts;

  std::array<char, 1024> buffer{};

  while ( std::fgets(buffer.data(), int(buffer.size()), pipe) )
  {
    std::string line{buffer.data()};

    while ( ! line.empty() && (line.back() == '\n' || line.back() == '\r') )
      line.pop_back();

    // "/path/to/font.ttf: Family Name:style=Regular"
    const auto colon = line.find(": ");

    if ( colon == std::string::npos )
      continue;

    const std::string path = line.substr(0, colon);
    auto family = line.substr(colon + 2);
    const auto end = family.find_first_of(",:");

    if ( end != std::string::npos )
      family.resize(end);

    // One entry per family (the same family may have several files)
    const bool known = std::any_of ( fonts.cbegin(), fonts.cend()
                                   , [&path, &family] (const auto& f)
                                     { return f.second == path
                                           || f.first == family; } );

    if ( ! known && fileExists(path) && ! family.empty() )
      fonts.emplace_back(family, path);

    if ( fonts.size() >= 12 )
      break;
  }

  pclose(pipe);
  std::sort ( fonts.begin(), fonts.end()
            , [] (const auto& a, const auto& b) { return a.first < b.first; } );
  return fonts;
}

}  // namespace

//----------------------------------------------------------------------
void FSdlOutput::buildAppMenu (int page)
{
  // The entries of the main page (0), the theme list (1), the font list (2)
  // or the size list (3)
  appmenu_page = page;
  appmenu_items.clear();
  appmenu_hover = -1;

  auto add = [this] (const std::string& label, int kind,
                     const std::string& value = {})
  {
    appmenu_items.push_back({label, kind, value});
  };

  if ( page == 0 )
  {
    add ("Theme ▸", KindPage, "theme");
    add ("Font ▸", KindPage, "font");
    add ("Size ▸", KindPage, "size");
    add ("", KindSeparator);
    add ("Quit", KindQuit);
    return;
  }

  add ("◂ Back", KindBack);

  if ( page == 1 )
  {
    for (const auto& name : getThemeNames())
      add (appMenuMarker(name == theme_name) + name, KindTheme, name);
  }
  else if ( page == 2 )
  {
    add (appMenuMarker(main_font_path.empty()) + "Default", KindFont, "");

    for (const auto& font : listMonoFonts())
      add ( appMenuMarker(font.second == main_font_path) + font.first
          , KindFont, font.second );
  }
  else
  {
    for (const int size : {10, 12, 14, 16, 18, 20, 24, 28})
      add ( appMenuMarker(int(font_size) == size)
          + std::to_string(size) + " pt", KindSize, std::to_string(size) );
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::appMenuWidth() const -> int
{
  // Wide enough for the longest label, and for "Quit"
  std::size_t width{12};

  for (const auto& entry : appmenu_items)
    width = std::max(width, labelWidth(entry.label) + 4);

  return int(width);
}

//----------------------------------------------------------------------
auto FSdlOutput::appMenuItemAt (int column, int line) const -> int
{
  // The entries are one line each, below the button
  if ( ! appmenu_open || line < 1 )
    return -1;

  const int width = appMenuWidth();

  if ( column < std::max(0, columns - width) || column >= columns )
    return -1;

  const int item = line - 1;

  if ( item >= int(appmenu_items.size()) )
    return -1;

  return item;
}

//----------------------------------------------------------------------
void FSdlOutput::closeAppMenu()
{
  appmenu_open = false;
  appmenu_hover = -1;
  needs_present = true;
}

//----------------------------------------------------------------------
auto FSdlOutput::activateAppMenuItem (int item) -> bool
{
  // Returns true if the menu closes
  if ( item < 0 || item >= int(appmenu_items.size()) )
    return false;

  const auto entry = appmenu_items[std::size_t(item)];

  switch ( entry.kind )
  {
    case KindPage:
    {
      const int page = entry.value == "theme" ? 1
                     : entry.value == "font" ? 2 : 3;
      buildAppMenu (page);
      return false;
    }

    case KindBack:
      buildAppMenu (0);
      return false;

    case KindTheme:
      if ( changeTheme(entry.value) )
      {
        if ( auto* main = FWidget::getMainWidget() )
          main->redraw();  // widget shadows and indicators follow the theme
      }

      return true;

    case KindFont:
      setWindowFont (entry.value);
      return true;

    case KindSize:
      setWindowFontSize (std::stof(entry.value));
      return true;

    case KindQuit:
      // The same as closing the main window
      if ( auto* main = FWidget::getMainWidget() )
        main->close();
      else if ( auto* app = FApplication::getApplicationObject() )
        app->quit();

      return true;

    default:  // separator
      return false;
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::handleAppMenuClick (int column, int line, bool pressed
                                    , int button) -> bool
{
  // Returns true if the click belongs to the menu, so that it does not
  // reach the program. A press that is consumed also consumes its release.
  if ( ! pressed )
  {
    if ( appmenu_press )
    {
      appmenu_press = false;
      return true;
    }

    return false;
  }

  if ( button != SDL_BUTTON_LEFT )
    return false;

  if ( line == 0 && column >= columns - 3 )  // the "≡" button
  {
    appmenu_open = ! appmenu_open;

    if ( appmenu_open )
      buildAppMenu(0);

    appmenu_hover = -1;
    appmenu_press = true;
    needs_present = true;
    return true;
  }

  if ( ! appmenu_open )
    return false;

  // A click on an entry runs it; a click anywhere else closes the menu
  appmenu_press = true;
  const int item = appMenuItemAt(column, line);

  if ( item < 0 )
  {
    closeAppMenu();
    return true;
  }

  if ( activateAppMenuItem(item) )
    closeAppMenu();
  else
    needs_present = true;

  return true;
}

//----------------------------------------------------------------------
void FSdlOutput::handleAppMenuHover (int column, int line)
{
  if ( ! appmenu_open )
    return;

  const int item = appMenuItemAt(column, line);

  if ( item != appmenu_hover )
  {
    appmenu_hover = item;
    needs_present = true;
  }
}

//----------------------------------------------------------------------
void FSdlOutput::setWindowFont (const std::string& path)
{
  // The font of the window (a file); an empty path is the default font
  if ( instance )
  {
    instance->main_font_path = path;
    instance->applyFont();
  }
}

//----------------------------------------------------------------------
void FSdlOutput::setWindowFontSize (float size)
{
  // The font size of the window in points
  if ( instance && size > 0.0F )
  {
    instance->font_size = size;
    instance->applyFont();
  }
}

//----------------------------------------------------------------------
void FSdlOutput::applyFont()
{
  // Opens the chosen font again. The window keeps its size; the number of
  // columns and lines changes to fit the new character cells
  if ( ! window || ! renderer )
    return;

  if ( font )
    TTF_CloseFont (font);

  if ( bold_font )
    TTF_CloseFont (bold_font);

  for (auto fallback : fallback_fonts)
    TTF_CloseFont (fallback);

  font = nullptr;
  bold_font = nullptr;
  fallback_fonts.clear();
  destroyGlyphCache();
  openFonts();
  calculateCellSize();
  createScreenTexture();
  full_redraw = true;
  appmenu_font_dirty = true;
  // The window keeps its size: the columns and lines follow the new cells
  handleWindowResize();
  SDL_SetWindowMinimumSize ( window
                           , int(float(10 * cell_width) / pixel_density)
                           , int(float(5 * cell_height) / pixel_density) );
  needs_present = true;
}

//----------------------------------------------------------------------
void FSdlOutput::updateAppMenuFont()
{
  // Renders the "≡" of the button with the window font, once for each
  // font change (it is colored on each frame)
  if ( ! appmenu_font_dirty || ! renderer || ! font )
    return;

  appmenu_font_dirty = false;

  if ( appmenu_glyph )
  {
    SDL_DestroyTexture (appmenu_glyph);
    appmenu_glyph = nullptr;
  }

  static const char menu_char[] = "\xE2\x89\xA1";  // "≡" in UTF-8
  SDL_Surface* surface = TTF_RenderText_Blended ( font, menu_char, 0
                                                , SDL_Color{255, 255, 255, 255} );

  if ( surface )
  {
    appmenu_glyph = SDL_CreateTextureFromSurface (renderer, surface);
    appmenu_glyph_w = surface->w;
    appmenu_glyph_h = surface->h;
    SDL_DestroySurface (surface);

    if ( appmenu_glyph )
      SDL_SetTextureBlendMode (appmenu_glyph, SDL_BLENDMODE_BLEND);
  }
}

//----------------------------------------------------------------------
void FSdlOutput::drawAppMenu()
{
  if ( ! renderer || columns < 4 || cell_width <= 0 || cell_height <= 0 )
    return;

  const RGB face = palette[7];  // light grey
  const RGB ink = palette[0];   // black
  const RGB select_bg = palette[4];
  const RGB select_fg = palette[15];
  const int cw = cell_width;
  const int ch = cell_height;

  // Draws a text, one character per cell
  auto text = [this, cw, ch] (const std::wstring& str, int col, int row
                             , const RGB& fg)
  {
    for (std::size_t i{0}; i < str.size(); i++)
      drawGlyph (str[i], (col + int(i)) * cw, row * ch, cw, fg, false, false);
  };

  // The button at the right end of the first line takes the colors of the
  // menu bar it sits on, and is a little shorter than the bar
  const int bx = columns - 3;
  const int bh = std::max(1, ch * 3 / 4);
  const int by = (ch - bh) / 2;
  RGB bar_bg = face;
  RGB bar_fg = ink;

  if ( vterm && bx < int(vterm->size.width) )
  {
    const auto& fchar = vterm->getFChar(bx, 0);
    bar_bg = resolveColor(fchar.color.getBgColor(), face);
    bar_fg = resolveColor(fchar.color.getFgColor(), ink);
  }

  const RGB button_bg = appmenu_open ? bar_fg : bar_bg;
  const RGB button_fg = appmenu_open ? bar_bg : bar_fg;
  fillRect (bx * cw, by, 3 * cw, bh, button_bg);
  updateAppMenuFont();

  if ( appmenu_glyph )
  {
    // The glyph in the button font, centered in the button
    SDL_SetTextureColorMod (appmenu_glyph, button_fg.r, button_fg.g, button_fg.b);
    const SDL_FRect dst{ float(bx * cw) + float(3 * cw - appmenu_glyph_w) / 2.0F
                       , float(by) + float(bh - appmenu_glyph_h) / 2.0F
                       , float(appmenu_glyph_w), float(appmenu_glyph_h) };
    SDL_RenderTexture (renderer, appmenu_glyph, nullptr, &dst);
  }
  else
  {
    text (L"≡", bx + 1, 0, button_fg);
  }

  if ( ! appmenu_open )
    return;

  // The popup under the button: one line per entry
  const int count = int(appmenu_items.size());
  const int width = appMenuWidth();
  const int x0 = std::max(0, columns - width);
  fillRect (x0 * cw, ch, width * cw, count * ch, face);

  for (int i{0}; i < count; i++)
  {
    const auto& entry = appmenu_items[std::size_t(i)];
    const int row = i + 1;

    if ( entry.kind == KindSeparator )
    {
      for (int x{x0 + 1}; x < x0 + width - 1; x++)
        text (L"─", x, row, ink);

      continue;
    }

    const bool selected = (i == appmenu_hover);

    if ( selected )
      fillRect (x0 * cw, row * ch, width * cw, ch, select_bg);

    text (utf8ToWide(entry.label), x0 + 1, row, selected ? select_fg : ink);
  }
}

//----------------------------------------------------------------------
auto FSdlOutput::pixelToCell (float x, float y, int& column, int& line) const -> bool
{
  if ( cell_width <= 0 || cell_height <= 0 )
    return false;

  const auto px = x * pixel_density;
  const auto py = y * pixel_density;
  column = std::max(0, std::min(columns - 1, int(px) / cell_width));
  line = std::max(0, std::min(lines - 1, int(py) / cell_height));
  return true;
}

}  // namespace finalcut
