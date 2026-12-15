/***********************************************************************
* fsdltheme.h - Theme files for the SDL3 graphical backend             *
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

/*  Standalone classes
 *  ══════════════════
 *
 *  ▕▔▔▔▔▔▔▔▔▔▔▔▏      ▕▔▔▔▔▔▔▔▔▔▔▔▔▔▔▔▏
 *  ▕ FSdlTheme ▏      ▕ FWidgetColors ▏
 *  ▕▁▁▁▁▁▁▁▁▁▁▁▏      ▕▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▏
 *                             ▲
 *                             │
 *                    ▕▔▔▔▔▔▔▔▔▔▔▔▔▔▔▔▔▔▏
 *                    ▕ FSdlThemeColors ▏
 *                    ▕▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▏
 *
 *  A theme is an INI file. It defines
 *   - [theme]   general settings (font, shadows, frame style, ...)
 *   - [colors]  RGB values for the FINAL CUT widget color slots
 *               (button.bg, input_field.focus_bg, title_bar.bg, ...)
 *   - [<style>] how a widget part is painted (bevel, outline,
 *               gradient, rounded corners)
 *
 *  Each color slot gets its own private palette index (256 and up).
 *  The renderer recognizes the widget part of every cell by the
 *  palette index of its background and paints it with the matching
 *  style. No widget code needs to know about themes.
 */

#ifndef FSDLTHEME_H
#define FSDLTHEME_H

#if !defined (USE_FINAL_H) && !defined (COMPILE_FINAL_CUT)
  #error "Only <final/final.h> can be included directly."
#endif

#include <array>
#include <map>
#include <string>
#include <vector>

#include "final/core/fc.h"
#include "final/core/fwidgetcolors.h"

namespace finalcut
{

//----------------------------------------------------------------------
// class FSdlTheme
//----------------------------------------------------------------------

class FSdlTheme final
{
  public:
    // Constants
    static constexpr int SLOT_COLOR_BASE = 256;  // First private index

    struct RGB
    {
      uInt8 r{0};
      uInt8 g{0};
      uInt8 b{0};
    };

    enum class Bevel : uInt8
    {
      None,
      Raised,
      Sunken,
      Etched
    };

    enum class FrameStyle : uInt8
    {
      Line,
      Etched,
      Rounded
    };

    enum class RadioShape : uInt8
    {
      Circle,
      Diamond
    };

    struct Style
    {
      std::string name{};
      bool  has_face{false};
      RGB   face{};
      Bevel bevel{Bevel::None};
      int   bevel_width{1};
      bool  has_light{false};
      RGB   light{};            // outer top/left line (raised)
      bool  has_light2{false};
      RGB   light2{};           // inner top/left line
      bool  has_dark{false};
      RGB   dark{};             // outer bottom/right line (raised)
      bool  has_dark2{false};
      RGB   dark2{};            // inner bottom/right line
      bool  has_outline{false};
      RGB   outline{};
      int   outline_width{1};
      int   radius{0};
      bool  has_gradient{false};
      RGB   gradient{};         // end color of the face gradient
      bool  gradient_horizontal{false};
      bool  outer_edges{false};  // edges only against other groups
      bool  has_mark{false};
      RGB   mark{};             // check mark / radio dot color
    };

    struct Slot
    {
      const char* name;
      FColor& (*get)(FWidgetColors&);
      const char* style;        // default style of cells with this bg
    };

    // Constructor
    FSdlTheme() = default;

    // Accessors
    auto getName() const -> const std::string&;
    auto getFont() const -> const std::string&;
    auto getBoldFont() const -> const std::string&;
    auto getFontSize() const -> float;
    auto getFrameStyle() const -> FrameStyle;
    auto getRadioShape() const -> RadioShape;
    auto getPaletteEntries() const -> const std::map<int, RGB>&;
    auto getStyleForColor (int) const -> const Style*;
    auto getIndicatorStyle() const -> const Style*;
    auto getFrameLight() const -> const RGB*;
    auto getFrameColor() const -> const RGB*;
    auto getFallbackColor (int) const -> FColor;
    static auto getSlots() -> const std::vector<Slot>&;
    static auto getGroup (const std::string&) -> int;

    // Inquiries
    auto isLoaded() const -> bool;
    auto hasShadows() const -> bool;
    auto hasDrawnIndicators() const -> bool;

    // Methods
    auto load (const std::string&) -> bool;
    void initFallbackColors (const FWidgetColors&);
    void applyColors (FWidgetColors&) const;
    static auto findThemeFile (const std::string&) -> std::string;
    static auto getThemeNames() -> std::vector<std::string>;
    static auto deriveColor (const RGB&, float) -> RGB;

  private:
    // Methods
    static auto getThemeDirectories() -> std::vector<std::string>;
    void parseLine (const std::string&, std::string&, int);
    void setThemeValue (const std::string&, const std::string&, int);
    void setColorValue (const std::string&, const std::string&, int);
    void setStyleValue (Style&, const std::string&, const std::string&, int);
    void finalizeStyles();
    void warn (int, const std::string&) const;
    static auto parseColor (const std::string&, RGB&) -> bool;

    // Data members
    std::string                  file_name{};
    std::string                  name{};
    std::string                  font{};
    std::string                  bold_font{};
    float                        font_size{0.0F};
    FrameStyle                   frame_style{FrameStyle::Line};
    RadioShape                   radio_shape{RadioShape::Circle};
    bool                         loaded{false};
    bool                         shadows{true};
    bool                         drawn_indicators{false};
    bool                         has_frame_light{false};
    RGB                          frame_light{};
    bool                         has_frame_color{false};
    RGB                          frame_color{};
    std::map<int, RGB>           palette_entries{};   // index -> rgb
    std::map<int, std::string>   slot_style{};        // index -> style
    std::map<int, FColor>        fallback_colors{};   // index -> color
    std::map<std::string, Style> styles{};
    Style                        indicator{};
};

// FSdlTheme inline functions
//----------------------------------------------------------------------
inline auto FSdlTheme::getName() const -> const std::string&
{ return name; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getFont() const -> const std::string&
{ return font; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getBoldFont() const -> const std::string&
{ return bold_font; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getFontSize() const -> float
{ return font_size; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getFrameStyle() const -> FrameStyle
{ return frame_style; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getRadioShape() const -> RadioShape
{ return radio_shape; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getPaletteEntries() const -> const std::map<int, RGB>&
{ return palette_entries; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getIndicatorStyle() const -> const Style*
{ return &indicator; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getFrameLight() const -> const RGB*
{ return has_frame_light ? &frame_light : nullptr; }

//----------------------------------------------------------------------
inline auto FSdlTheme::getFrameColor() const -> const RGB*
{ return has_frame_color ? &frame_color : nullptr; }

//----------------------------------------------------------------------
inline auto FSdlTheme::isLoaded() const -> bool
{ return loaded; }

//----------------------------------------------------------------------
inline auto FSdlTheme::hasShadows() const -> bool
{ return shadows; }

//----------------------------------------------------------------------
inline auto FSdlTheme::hasDrawnIndicators() const -> bool
{ return drawn_indicators; }


//----------------------------------------------------------------------
// class FSdlThemeColors
//----------------------------------------------------------------------

class FSdlThemeColors final : public FWidgetColors
{
  public:
    // Constructor
    FSdlThemeColors();

    // Destructor
    ~FSdlThemeColors() noexcept override;

    // Accessor
    auto getClassName() const -> FString override;

    // Method
    void setColorTheme() override;

    // The theme whose colors are used
    static const FSdlTheme* theme;
};

// FSdlThemeColors inline functions
//----------------------------------------------------------------------
inline auto FSdlThemeColors::getClassName() const -> FString
{ return "FSdlThemeColors"; }

}  // namespace finalcut

#endif  // FSDLTHEME_H
