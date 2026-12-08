/***********************************************************************
* fsdltheme.cpp - Theme files for the SDL3 graphical backend           *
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

#include <dirent.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

#include "final/core/fwidgetcolors.h"
#include "final/output/sdl/fsdltheme.h"

#ifndef FINALCUT_THEME_DIR
  #define FINALCUT_THEME_DIR "/usr/local/share/finalcut/themes"
#endif

namespace finalcut
{

namespace
{

//----------------------------------------------------------------------
auto trim (const std::string& str) -> std::string
{
  const auto first = str.find_first_not_of(" \t\r\n");

  if ( first == std::string::npos )
    return {};

  const auto last = str.find_last_not_of(" \t\r\n");
  return str.substr(first, last - first + 1);
}

//----------------------------------------------------------------------
auto toLower (std::string str) -> std::string
{
  std::transform ( str.begin(), str.end(), str.begin()
                 , [] (unsigned char c) { return char(std::tolower(c)); } );
  return str;
}

//----------------------------------------------------------------------
auto fileExists (const std::string& path) -> bool
{
  std::ifstream file(path);
  return file.good();
}

//----------------------------------------------------------------------
auto parseInt (const std::string& value, int min, int max, int& result) -> bool
{
  char* end{nullptr};
  const long number = std::strtol(value.c_str(), &end, 10);

  if ( end == value.c_str() || *end != '\0' || number < min || number > max )
    return false;

  result = int(number);
  return true;
}

}  // anonymous namespace

#define FC_SLOT(group, field, style) \
  { #group "." #field \
  , [] (FWidgetColors& c) -> FColor& { return c.group.field; } \
  , style }

//----------------------------------------------------------------------
// class FSdlTheme
//----------------------------------------------------------------------

// public methods of FSdlTheme
//----------------------------------------------------------------------
auto FSdlTheme::getSlots() -> const std::vector<Slot>&
{
  // All FINAL CUT widget color slots and the style that is used
  // for cells with this background color

  static const std::vector<Slot> slots
  {
    FC_SLOT(term, fg, ""),
    FC_SLOT(term, bg, "desktop"),
    FC_SLOT(dialog, fg, ""),
    FC_SLOT(dialog, bg, "window"),
    FC_SLOT(dialog, resize_fg, ""),
    FC_SLOT(dialog, emphasis_fg, ""),
    FC_SLOT(text, fg, ""),
    FC_SLOT(text, bg, "text"),
    FC_SLOT(text, selected_fg, ""),
    FC_SLOT(text, selected_bg, "selection"),
    FC_SLOT(text, selected_focus_fg, ""),
    FC_SLOT(text, selected_focus_bg, "selection_focus"),
    FC_SLOT(error_box, fg, ""),
    FC_SLOT(error_box, bg, "window"),
    FC_SLOT(error_box, emphasis_fg, ""),
    FC_SLOT(tooltip, fg, ""),
    FC_SLOT(tooltip, bg, "tooltip"),
    FC_SLOT(shadow, fg, ""),
    FC_SLOT(shadow, bg, "shadow"),
    FC_SLOT(current_element, fg, ""),
    FC_SLOT(current_element, bg, "selection"),
    FC_SLOT(current_element, focus_fg, ""),
    FC_SLOT(current_element, focus_bg, "selection_focus"),
    FC_SLOT(current_element, inc_search_fg, ""),
    FC_SLOT(current_element, selected_fg, ""),
    FC_SLOT(current_element, selected_bg, "selection"),
    FC_SLOT(current_element, selected_focus_fg, ""),
    FC_SLOT(current_element, selected_focus_bg, "selection_focus"),
    FC_SLOT(list, fg, ""),
    FC_SLOT(list, bg, "list"),
    FC_SLOT(list, selected_fg, ""),
    FC_SLOT(list, selected_bg, "selection"),
    FC_SLOT(label, fg, ""),
    FC_SLOT(label, bg, "window"),
    FC_SLOT(label, inactive_fg, ""),
    FC_SLOT(label, inactive_bg, "window"),
    FC_SLOT(label, hotkey_fg, ""),
    FC_SLOT(label, hotkey_bg, "window"),
    FC_SLOT(label, emphasis_fg, ""),
    FC_SLOT(label, ellipsis_fg, ""),
    FC_SLOT(input_field, fg, ""),
    FC_SLOT(input_field, bg, "input"),
    FC_SLOT(input_field, focus_fg, ""),
    FC_SLOT(input_field, focus_bg, "input_focus"),
    FC_SLOT(input_field, inactive_fg, ""),
    FC_SLOT(input_field, inactive_bg, "input_inactive"),
    FC_SLOT(toggle_button, fg, ""),
    FC_SLOT(toggle_button, bg, "window"),
    FC_SLOT(toggle_button, focus_fg, ""),
    FC_SLOT(toggle_button, focus_bg, "toggle_focus"),
    FC_SLOT(toggle_button, inactive_fg, ""),
    FC_SLOT(toggle_button, inactive_bg, "window"),
    FC_SLOT(button, fg, ""),
    FC_SLOT(button, bg, "button"),
    FC_SLOT(button, focus_fg, ""),
    FC_SLOT(button, focus_bg, "button_focus"),
    FC_SLOT(button, inactive_fg, ""),
    FC_SLOT(button, inactive_bg, "button_inactive"),
    FC_SLOT(button, hotkey_fg, ""),
    FC_SLOT(title_bar, fg, ""),
    FC_SLOT(title_bar, bg, "title"),
    FC_SLOT(title_bar, inactive_fg, ""),
    FC_SLOT(title_bar, inactive_bg, "title_inactive"),
    FC_SLOT(title_bar, button_fg, ""),
    FC_SLOT(title_bar, button_bg, "title_button"),
    FC_SLOT(title_bar, button_focus_fg, ""),
    FC_SLOT(title_bar, button_focus_bg, "title_button_focus"),
    FC_SLOT(menu, fg, ""),
    FC_SLOT(menu, bg, "menu"),
    FC_SLOT(menu, focus_fg, ""),
    FC_SLOT(menu, focus_bg, "menu_selected"),
    FC_SLOT(menu, inactive_fg, ""),
    FC_SLOT(menu, inactive_bg, "menu"),
    FC_SLOT(menu, hotkey_fg, ""),
    FC_SLOT(menu, hotkey_bg, "menu"),
    FC_SLOT(status_bar, fg, ""),
    FC_SLOT(status_bar, bg, "statusbar"),
    FC_SLOT(status_bar, focus_fg, ""),
    FC_SLOT(status_bar, focus_bg, "statusbar_focus"),
    FC_SLOT(status_bar, separator_fg, ""),
    FC_SLOT(status_bar, hotkey_fg, ""),
    FC_SLOT(status_bar, hotkey_bg, "statusbar"),
    FC_SLOT(status_bar, focus_hotkey_fg, ""),
    FC_SLOT(status_bar, focus_hotkey_bg, "statusbar_focus"),
    FC_SLOT(scroll_bar, fg, "slider"),  // The slider uses fg as background
    FC_SLOT(scroll_bar, bg, "trough"),
    FC_SLOT(scroll_bar, button_fg, ""),
    FC_SLOT(scroll_bar, button_bg, "scroll_button"),
    FC_SLOT(scroll_bar, button_inactive_fg, ""),
    FC_SLOT(scroll_bar, button_inactive_bg, "scroll_button"),
    FC_SLOT(progress_bar, fg, "progress_fill"),
    FC_SLOT(progress_bar, bg, "progress")
  };

  return slots;
}

#undef FC_SLOT

//----------------------------------------------------------------------
auto FSdlTheme::getGroup (const std::string& style) -> int
{
  // Styles of one group do not get edges between each other
  // when a style uses "edges = outer"

  static const std::map<std::string, int> groups
  {
    {"window", 1}, {"title", 1}, {"title_inactive", 1},
    {"title_button", 1}, {"title_button_focus", 1},
    {"input", 1}, {"input_focus", 1}, {"input_inactive", 1},
    {"button", 1}, {"button_focus", 1}, {"button_inactive", 1},
    {"list", 1}, {"text", 1}, {"selection", 1}, {"selection_focus", 1},
    {"trough", 1}, {"slider", 1}, {"scroll_button", 1},
    {"toggle_focus", 1}, {"progress", 1}, {"progress_fill", 1},
    {"menu", 2}, {"menu_selected", 2},
    {"statusbar", 3}, {"statusbar_focus", 3}
  };

  const auto iter = groups.find(style);
  return ( iter != groups.end() ) ? iter->second : 0;
}

//----------------------------------------------------------------------
auto FSdlTheme::getStyleForColor (int index) const -> const Style*
{
  const auto slot_iter = slot_style.find(index);

  if ( slot_iter == slot_style.end() || slot_iter->second.empty() )
    return nullptr;

  const auto style_iter = styles.find(slot_iter->second);
  return ( style_iter != styles.end() ) ? &style_iter->second : nullptr;
}

//----------------------------------------------------------------------
auto FSdlTheme::findThemeFile (const std::string& theme) -> std::string
{
  // Accepts a file path or a theme name like "motif"

  if ( theme.empty() )
    return {};

  if ( theme.find('/') != std::string::npos && fileExists(theme) )
    return theme;

  if ( fileExists(theme) && theme.size() > 4
    && theme.compare(theme.size() - 4, 4, ".ini") == 0 )
    return theme;

  const std::string file = theme + ".ini";

  for (const auto& dir : getThemeDirectories())
    if ( fileExists(dir + file) )
      return dir + file;

  return {};
}

//----------------------------------------------------------------------
auto FSdlTheme::getThemeDirectories() -> std::vector<std::string>
{
  // Directories searched for theme files, in order of precedence
  std::vector<std::string> dirs{};

  if ( const char* xdg = std::getenv("XDG_CONFIG_HOME") )
    dirs.emplace_back(std::string(xdg) + "/finalcut/themes/");

  if ( const char* home = std::getenv("HOME") )
    dirs.emplace_back(std::string(home) + "/.config/finalcut/themes/");

  dirs.emplace_back(std::string(FINALCUT_THEME_DIR) + "/");
  dirs.emplace_back("themes/");     // Source tree
  dirs.emplace_back("../themes/");  // Source tree (examples directory)
  return dirs;
}

//----------------------------------------------------------------------
auto FSdlTheme::getThemeNames() -> std::vector<std::string>
{
  // Names of all installed themes (file names without ".ini"), sorted
  // and without duplicates
  std::set<std::string> names{};

  for (const auto& dir : getThemeDirectories())
  {
    DIR* handle = opendir(dir.c_str());

    if ( ! handle )
      continue;

    while ( const dirent* entry = readdir(handle) )
    {
      const std::string file{entry->d_name};

      if ( file.size() > 4 && file.compare(file.size() - 4, 4, ".ini") == 0 )
        names.insert(file.substr(0, file.size() - 4));
    }

    closedir(handle);
  }

  return {names.cbegin(), names.cend()};
}

//----------------------------------------------------------------------
auto FSdlTheme::load (const std::string& path) -> bool
{
  std::ifstream file(path);

  if ( ! file.good() )
  {
    std::cerr << "FINAL CUT: Cannot open theme file " << path << "\n";
    return false;
  }

  file_name = path;
  std::string section{};
  std::string line{};
  int line_number{0};

  while ( std::getline(file, line) )
  {
    line_number++;
    parseLine (line, section, line_number);
  }

  // Default style mapping for all slots
  const auto& slots = getSlots();

  for (std::size_t i{0}; i < slots.size(); i++)
  {
    const int index = SLOT_COLOR_BASE + int(i);

    if ( slot_style.find(index) == slot_style.end() )
      slot_style[index] = slots[i].style;
  }

  finalizeStyles();
  loaded = true;
  return true;
}

//----------------------------------------------------------------------
void FSdlTheme::initFallbackColors (const FWidgetColors& default_colors)
{
  // Slots without an RGB value keep the color of the default theme

  const auto& slots = getSlots();
  fallback_colors.clear();

  for (std::size_t i{0}; i < slots.size(); i++)
  {
    const int index = SLOT_COLOR_BASE + int(i);

    if ( palette_entries.find(index) != palette_entries.end() )
      continue;

    const auto color = slots[i].get(const_cast<FWidgetColors&>(default_colors));

    if ( color != FColor::Default )
      fallback_colors[index] = color;
  }
}

//----------------------------------------------------------------------
void FSdlTheme::applyColors (FWidgetColors& colors) const
{
  // Every color slot gets its own palette index

  const auto& slots = getSlots();

  for (std::size_t i{0}; i < slots.size(); i++)
    slots[i].get(colors) = FColor(SLOT_COLOR_BASE + int(i));
}

//----------------------------------------------------------------------
auto FSdlTheme::getFallbackColor (int index) const -> FColor
{
  const auto iter = fallback_colors.find(index);
  return ( iter != fallback_colors.end() ) ? iter->second : FColor::Default;
}


// private methods of FSdlTheme
//----------------------------------------------------------------------
void FSdlTheme::parseLine ( const std::string& raw_line
                          , std::string& section, int line_number )
{
  // ';' starts a comment anywhere, '#' only at the start of a line
  // (because colors are written as #rrggbb)
  auto line = raw_line.substr(0, raw_line.find(';'));

  if ( ! trim(line).empty() && trim(line).front() == '#' )
    return;

  line = trim(line);

  if ( line.empty() )
    return;

  if ( line.front() == '[' )
  {
    if ( line.back() != ']' )
    {
      warn (line_number, "missing ']'");
      return;
    }

    section = toLower(trim(line.substr(1, line.size() - 2)));

    if ( section != "theme" && section != "colors" && section != "roles"
      && section != "indicator" && styles.find(section) == styles.end() )
    {
      styles[section].name = section;
    }

    return;
  }

  const auto equal = line.find('=');

  if ( equal == std::string::npos )
  {
    warn (line_number, "expected 'key = value'");
    return;
  }

  const auto key = toLower(trim(line.substr(0, equal)));
  const auto value = trim(line.substr(equal + 1));

  if ( section == "theme" )
    setThemeValue (key, value, line_number);
  else if ( section == "colors" )
    setColorValue (key, value, line_number);
  else if ( section == "roles" )
  {
    const auto& slots = getSlots();
    auto iter = std::find_if ( slots.cbegin(), slots.cend()
                             , [&key] (const Slot& s) { return key == s.name; } );

    if ( iter == slots.cend() )
      warn (line_number, "unknown color slot '" + key + "'");
    else
      slot_style[SLOT_COLOR_BASE + int(iter - slots.cbegin())] = toLower(value);
  }
  else if ( section == "indicator" )
    setStyleValue (indicator, key, value, line_number);
  else if ( ! section.empty() )
    setStyleValue (styles[section], key, value, line_number);
  else
    warn (line_number, "value outside of a section");
}

//----------------------------------------------------------------------
void FSdlTheme::setThemeValue ( const std::string& key
                              , const std::string& value, int line_number )
{
  const auto lower = toLower(value);

  if ( key == "name" )
    name = value;
  else if ( key == "font" )
    font = value;
  else if ( key == "font_bold" )
    bold_font = value;
  else if ( key == "font_size" )
  {
    const auto size = float(std::atof(value.c_str()));

    if ( size >= 4.0F && size <= 200.0F )
      font_size = size;
    else
      warn (line_number, "font_size must be between 4 and 200");
  }
  else if ( key == "shadows" )
    shadows = ( lower != "none" && lower != "no" && lower != "off"
             && lower != "false" && lower != "0" );
  else if ( key == "frame" )
  {
    if ( lower == "etched" )
      frame_style = FrameStyle::Etched;
    else if ( lower == "rounded" )
      frame_style = FrameStyle::Rounded;
    else if ( lower == "line" )
      frame_style = FrameStyle::Line;
    else
      warn (line_number, "frame must be line, etched or rounded");
  }
  else if ( key == "frame_light" )
    has_frame_light = parseColor(value, frame_light);
  else if ( key == "frame_color" )
    has_frame_color = parseColor(value, frame_color);
  else if ( key == "indicators" )
    drawn_indicators = ( lower == "drawn" );
  else if ( key == "radio" )
    radio_shape = ( lower == "diamond" ) ? RadioShape::Diamond
                                         : RadioShape::Circle;
  else
    warn (line_number, "unknown key '" + key + "' in [theme]");
}

//----------------------------------------------------------------------
void FSdlTheme::setColorValue ( const std::string& key
                              , const std::string& value, int line_number )
{
  RGB rgb{};

  if ( ! parseColor(value, rgb) )
  {
    warn (line_number, "invalid color '" + value + "'");
    return;
  }

  // Redefine one of the 256 base colors: palette.N = #rrggbb
  if ( key.compare(0, 8, "palette.") == 0 )
  {
    int index{0};

    if ( parseInt(key.substr(8), 0, 255, index) )
      palette_entries[index] = rgb;
    else
      warn (line_number, "palette index must be 0..255");

    return;
  }

  const auto& slots = getSlots();
  auto iter = std::find_if ( slots.cbegin(), slots.cend()
                           , [&key] (const Slot& s) { return key == s.name; } );

  if ( iter == slots.cend() )
  {
    warn (line_number, "unknown color slot '" + key + "'");
    return;
  }

  palette_entries[SLOT_COLOR_BASE + int(iter - slots.cbegin())] = rgb;
}

//----------------------------------------------------------------------
void FSdlTheme::setStyleValue ( Style& style, const std::string& key
                              , const std::string& value, int line_number )
{
  const auto lower = toLower(value);
  bool ok{true};

  if ( key == "face" )
    ok = style.has_face = parseColor(value, style.face);
  else if ( key == "bevel" )
  {
    if ( lower == "raised" )
      style.bevel = Bevel::Raised;
    else if ( lower == "sunken" )
      style.bevel = Bevel::Sunken;
    else if ( lower == "etched" )
      style.bevel = Bevel::Etched;
    else if ( lower == "none" || lower == "flat" )
      style.bevel = Bevel::None;
    else
      ok = false;
  }
  else if ( key == "bevel_width" )
    ok = parseInt(value, 1, 8, style.bevel_width);
  else if ( key == "light" )
    ok = style.has_light = parseColor(value, style.light);
  else if ( key == "light2" )
    ok = style.has_light2 = parseColor(value, style.light2);
  else if ( key == "dark" )
    ok = style.has_dark = parseColor(value, style.dark);
  else if ( key == "dark2" )
    ok = style.has_dark2 = parseColor(value, style.dark2);
  else if ( key == "outline" )
    ok = style.has_outline = parseColor(value, style.outline);
  else if ( key == "outline_width" )
    ok = parseInt(value, 1, 8, style.outline_width);
  else if ( key == "radius" )
    ok = parseInt(value, 0, 32, style.radius);
  else if ( key == "gradient" )
    ok = style.has_gradient = parseColor(value, style.gradient);
  else if ( key == "gradient_direction" )
    style.gradient_horizontal = ( lower == "horizontal" );
  else if ( key == "edges" )
    style.outer_edges = ( lower == "outer" );
  else if ( key == "mark" )
    ok = style.has_mark = parseColor(value, style.mark);
  else
  {
    warn (line_number, "unknown key '" + key + "'");
    return;
  }

  if ( ! ok )
    warn (line_number, "invalid value '" + value + "' for '" + key + "'");
}

//----------------------------------------------------------------------
void FSdlTheme::finalizeStyles()
{
  // Bevel colors that are not given are derived from the face
  // color at drawing time. Nothing to do yet - this hook keeps
  // the style names consistent.

  for (auto& entry : styles)
    entry.second.name = entry.first;

  indicator.name = "indicator";
}

//----------------------------------------------------------------------
void FSdlTheme::warn (int line_number, const std::string& message) const
{
  std::cerr << "FINAL CUT theme " << file_name << ":" << line_number
            << ": " << message << "\n";
}

//----------------------------------------------------------------------
auto FSdlTheme::parseColor (const std::string& value, RGB& rgb) -> bool
{
  // Accepts #rgb, #rrggbb and "r,g,b"

  auto str = trim(value);

  if ( ! str.empty() && str.front() == '#' )
  {
    str = str.substr(1);

    if ( str.size() == 3 )
      str = { str[0], str[0], str[1], str[1], str[2], str[2] };

    if ( str.size() != 6
      || str.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos )
      return false;

    const auto number = std::strtoul(str.c_str(), nullptr, 16);
    rgb = { uInt8((number >> 16) & 0xff)
          , uInt8((number >> 8) & 0xff)
          , uInt8(number & 0xff) };
    return true;
  }

  int r{0};
  int g{0};
  int b{0};
  char extra{};

  if ( std::sscanf(str.c_str(), "%d , %d , %d %c", &r, &g, &b, &extra) == 3
    && r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255 )
  {
    rgb = {uInt8(r), uInt8(g), uInt8(b)};
    return true;
  }

  return false;
}

//----------------------------------------------------------------------
auto FSdlTheme::deriveColor (const RGB& color, float factor) -> RGB
{
  auto scale = [factor] (uInt8 c)
  {
    const float value = ( factor >= 1.0F )
                      ? float(c) + (255.0F - float(c)) * (factor - 1.0F)
                      : float(c) * factor;
    return uInt8(std::max(0.0F, std::min(255.0F, value)));
  };

  return {scale(color.r), scale(color.g), scale(color.b)};
}


//----------------------------------------------------------------------
// class FSdlThemeColors
//----------------------------------------------------------------------

// static class attribute
const FSdlTheme* FSdlThemeColors::theme{nullptr};

// constructors and destructor
//----------------------------------------------------------------------
FSdlThemeColors::FSdlThemeColors()
{
  FSdlThemeColors::setColorTheme();
}

//----------------------------------------------------------------------
FSdlThemeColors::~FSdlThemeColors() noexcept = default;

// public methods of FSdlThemeColors
//----------------------------------------------------------------------
void FSdlThemeColors::setColorTheme()
{
  // Every slot gets its own private palette index. Slots without an
  // RGB value in the theme file are resolved later with the colors
  // of the default theme (FSdlTheme::initFallbackColors).
  if ( theme && theme->isLoaded() )
    theme->applyColors(*this);
}

}  // namespace finalcut
