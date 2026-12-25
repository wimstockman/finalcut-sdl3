/***********************************************************************
* fsdloutput.h - SDL3 graphical output backend                         *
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

/*  Inheritance diagram
 *  ═══════════════════
 *
 *   ▕▔▔▔▔▔▔▔▔▔▏
 *   ▕ FOutput ▏
 *   ▕▁▁▁▁▁▁▁▁▁▏
 *        ▲
 *        │
 *  ▕▔▔▔▔▔▔▔▔▔▔▔▏1     *▕▔▔▔▔▔▔▔▔▔▔▔▔▏
 *  ▕ FSdlOutput ▏- - - -▕ FSdlCanvas ▏
 *  ▕▁▁▁▁▁▁▁▁▁▁▁▁▏       ▕▁▁▁▁▁▁▁▁▁▁▁▁▁▏
 *
 *  FSdlOutput replaces the terminal (FTermOutput) with an SDL3 window.
 *  The virtual terminal cell grid of FVTerm is rendered with a TrueType
 *  font, and SDL keyboard/mouse events are fed into FKeyboard and
 *  FMouseControl. Box drawing and block characters are drawn as
 *  vector shapes so that frames join without gaps.
 *
 *  Activation (before the FApplication object is created):
 *    - environment variable FINALCUT_BACKEND=sdl, or
 *    - the command line option --sdl, or
 *    - finalcut::FSdlOutput::enable() in program code
 *
 *  Optional environment variables:
 *    FINALCUT_SDL_FONT       path to a monospace TrueType/OpenType font
 *    FINALCUT_SDL_FONT_BOLD  path to the bold variant of that font
 *    FINALCUT_SDL_FONT_SIZE  font size in points (default: 14)
 *    FINALCUT_SDL_GEOMETRY   initial size in cells, e.g. "100x30"
 *    FINALCUT_SDL_THEME      theme name (e.g. "motif") or path to an
 *                            INI theme file (see FSdlTheme)
 */

#ifndef FSDLOUTPUT_H
#define FSDLOUTPUT_H

#if !defined (USE_FINAL_H) && !defined (COMPILE_FINAL_CUT)
  #error "Only <final/final.h> can be included directly."
#endif

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "final/output/foutput.h"
#include "final/output/sdl/fsdltheme.h"

// SDL types (no SDL header is needed to include this file)
struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
union  SDL_Event;
struct TTF_Font;

namespace finalcut
{

class FWidget;

// class forward declaration
class FSdlCanvas;
class FStartOptions;

//----------------------------------------------------------------------
// class FSdlOutput
//----------------------------------------------------------------------

class FSdlOutput final : public FOutput
{
  public:
    // Using-declarations
    using DrawFunction = std::function<void(SDL_Renderer*, int, int)>;

    // Constants
    static constexpr wchar_t CANVAS_MARKER = 0x10fffd;  // Private use char

    // Constructor
    explicit FSdlOutput (const FVTerm&);

    // Disable copy constructor
    FSdlOutput (const FSdlOutput&) = delete;

    // Destructor
    ~FSdlOutput() noexcept override;

    // Disable copy assignment operator (=)
    auto operator = (const FSdlOutput&) -> FSdlOutput& = delete;

    // Backend selection
    static void enable (bool = true) noexcept;
    static auto isEnabled() -> bool;
    static auto getInstance() noexcept -> FSdlOutput*;
    static void setTheme (const std::string&);
    static auto changeTheme (const std::string&) -> bool;
    static auto getThemeNames() -> std::vector<std::string>;
    static void setWindowFont (const std::string&);
    static void setWindowFontSize (float);

    // Accessors
    auto getClassName() const -> FString override;
    auto getColumnNumber() const -> std::size_t override;
    auto getLineNumber() const -> std::size_t override;
    auto getTabstop() const -> int override;
    auto getMaxColor() const -> int override;
    auto getEncoding() const -> Encoding override;
    auto getKeyName (FKey) const -> FString override;
    auto getWindow() const noexcept -> SDL_Window*;
    auto getRenderer() const noexcept -> SDL_Renderer*;
    auto getCellWidth() const noexcept -> int;
    auto getCellHeight() const noexcept -> int;
    auto getTheme() const noexcept -> const FSdlTheme&;
    auto getThemeName() const noexcept -> const std::string&;

    // Mutators
    void setCursor (FPoint) override;
    void setCursor (CursorMode) override;
    void hideCursor (bool = true) override;
    void showCursor() override;
    void setTerminalSize (FSize) override;
    auto setVGAFont() -> bool override;
    auto setNewFont() -> bool override;
    void setNonBlockingRead (bool = true) override;
    void setWindowTitle (const FString&) const;

    // Inquiries
    auto isCursorHideable() const -> bool override;
    auto isMonochrome() const -> bool override;
    auto isNewFont() const -> bool override;
    auto isEncodable (const wchar_t&) const -> bool override;
    auto isFlushTimeout() const -> bool override;
    auto hasTerminalResized() const -> bool override;
    auto allowsTerminalSizeManipulation() const -> bool override;
    auto canChangeColorPalette() const -> bool override;
    auto hasHalfBlockCharacter() const -> bool override;
    auto hasShadowCharacter() const -> bool override;
    auto areMetaAndArrowKeysSupported() const -> bool override;
    auto hasOwnEventSource() const -> bool override;
    auto hasWidgetShadows() const -> bool override;

    // Methods
    void initTerminal (FVTerm::FTermRegion*) override;
    void finishTerminal() override;
    auto updateTerminalBuffer() -> bool override;
    void detectTerminalSize() override;
    void commitTerminalResize() override;
    void initScreenSettings() override;
    auto scrollTerminalForward() -> bool override;
    auto scrollTerminalReverse() -> bool override;
    void clearTerminalAttributes() override;
    void clearTerminalState() override;
    auto clearTerminal (wchar_t = L' ') -> bool override;
    void flush() override;
    void beep() const override;
    auto processEvents (uInt64) -> bool override;

    // Canvas support (used by FSdlCanvas)
    auto registerCanvas (FSdlCanvas*) -> uInt32;
    void unregisterCanvas (uInt32);
    void setCanvasDrawFunction (uInt32, DrawFunction&&);
    void requestCanvasRedraw (uInt32);

  private:
    // Using-declarations
    struct RGB
    {
      uInt8 r{0};
      uInt8 g{0};
      uInt8 b{0};
    };

    struct Glyph
    {
      SDL_Texture* texture{nullptr};
      int width{0};
      int height{0};
    };

    struct Canvas
    {
      FSdlCanvas*  widget{nullptr};
      SDL_Texture* texture{nullptr};
      DrawFunction draw_function{};
      int          width{0};   // in pixels
      int          height{0};  // in pixels
      bool         needs_redraw{true};
    };

    struct CellColors
    {
      RGB fg{};
      RGB bg{};
    };

    struct Edges
    {
      bool top{false};
      bool right{false};
      bool bottom{false};
      bool left{false};
    };

    using Style = FSdlTheme::Style;

    // Accessors
    auto getFSetPaletteRef() const & -> const FSetPalette& override;
    static auto getStartOptions() -> FStartOptions&;

    // Inquiry
    auto isDefaultPaletteTheme() const -> bool override;

    // Methods
    void redefineColorPalette() override;
    void restoreColorPalette() override;
    static void setPaletteColor (FColor, int, int, int);
    static void initXtermPalette();
    void initSDL();
    void openFonts();
    void calculateCellSize();
    void createWindow();
    void createScreenTexture();
    void destroyGlyphCache();
    void releaseSDL() noexcept;
    auto getCellColors (const FChar&) const -> CellColors;
    void drawCell (int, int);
    void drawCellRange (int, int, int);
    void redrawAllCells();
    void redrawCanvasCells();
    void drawGlyph (wchar_t, int, int, int, const RGB&, bool, bool);
    auto drawBoxCharacter (wchar_t, int, int, int, const RGB&, const RGB&) -> bool;
    void drawBoxArms (uInt8, int, int, int, const RGB&);
    auto drawBlockCharacter (wchar_t, int, int, int, const RGB&, const RGB&) -> bool;
    void drawCanvasCell (const FChar&, int, int);
    void drawCursor();
    void fillRect (int, int, int, int, const RGB&, uInt8 = 255) const;
    void loadTheme();
    auto applyTheme (const std::string&, const std::string&) -> bool;
    static auto toRGB (const FSdlTheme::RGB&) -> RGB;
    static auto fromRGB (const RGB&) -> FSdlTheme::RGB;
    auto resolveColor (FColor, const RGB&) const -> RGB;
    auto getEffectiveBgIndex (const FChar&) const -> int;
    auto styleAt (int, int) const -> const Style*;
    auto belongsTo (const Style*, const Style*) const -> bool;
    auto getStyleEdges (int, int, const Style*) const -> Edges;
    void fillStyledFace (int, int, int, const Style*, const RGB&);
    void drawStyleEdges (int, int, int, const Style*, const RGB&);
    void drawBevelRect ( int, int, int, int, const Edges&
                       , const Style*, const RGB& );
    void drawRoundedCorners ( int, int, int, int, const Edges&
                            , const Style*, const RGB&, int, int );
    auto drawIndicator (int, int, const CellColors&) -> bool;
    void drawCheckBox (int, int, int, bool, const CellColors&);
    void drawRadioButton (int, int, int, bool, const CellColors&);
    void drawEtchedArms (uInt8, int, int, const RGB&, const RGB&);
    void drawRoundedFrameCorner (uInt8, int, int, const RGB&);
    auto getGlyph (wchar_t, bool, bool) -> const Glyph*;
    void present();
    auto handleEvent (const SDL_Event&) -> bool;
    auto handleKeyDown (const SDL_Event&) -> bool;
    auto handleTextInput (const SDL_Event&) -> bool;
    auto handleMouseButton (const SDL_Event&) -> bool;
    auto handleMouseMotion (const SDL_Event&) -> bool;
    auto handleMouseWheel (const SDL_Event&) -> bool;
    void handleWindowResize();
    void handleCloseRequest() const;
    void initKeySequenceMap();
    auto lookupKeySequence (const std::string&) const -> FKey;
    void injectKey (FKey) const;
    void injectSgrMouse (int, int, int, bool);
    auto pixelToCell (float, float, int&, int&) const -> bool;
    void drawAppMenu();
    auto handleAppMenuClick (int, int, bool, int) -> bool;
    void handleAppMenuHover (int, int);
    auto appMenuItemAt (int, int) const -> int;
    auto activateAppMenuItem (int) -> bool;
    void buildAppMenu (int);
    auto appMenuWidth() const -> int;
    void closeAppMenu();
    void updateAppMenuFont();
    void updateScreenKeyboard();
    void applyFont();

    // Data members
    static bool                       requested;
    std::string                       main_font_path{};       // chosen in the menu
    SDL_Texture*                      appmenu_glyph{nullptr};
    int                               appmenu_glyph_w{0};
    int                               appmenu_glyph_h{0};
    bool                              appmenu_font_dirty{true};
    static std::string                theme_request;
    static FSdlOutput*                instance;
    static std::array<RGB, 256>       palette;
    static bool                       palette_changed;
    FVTerm::FTermRegion*              vterm{nullptr};
    SDL_Window*                       window{nullptr};
    SDL_Renderer*                     renderer{nullptr};
    SDL_Texture*                      screen{nullptr};
    TTF_Font*                         font{nullptr};
    TTF_Font*                         bold_font{nullptr};
    std::vector<TTF_Font*>            fallback_fonts{};
    std::unordered_map<uInt64, Glyph> glyph_cache{};
    std::unordered_map<std::string, FKey> key_sequence_map{};
    std::unordered_map<uInt32, Canvas> canvas_list{};
    std::unordered_set<uInt32>        canvas_redraw_list{};
    FSdlTheme                         theme{};
    std::string                       theme_name{};
    bool                              appmenu_open{false};
    bool                              appmenu_press{false};  // press was consumed
    int                               appmenu_hover{-1};
    struct AppMenuEntry
    {
      std::string label;
      int         kind;
      std::string value;
    };
    std::vector<AppMenuEntry>         appmenu_items{};       // shown in the menu
    int                               appmenu_page{0};
    std::vector<const Style*>         style_by_index{};
    uInt32                            next_canvas_id{1};
    float                             font_size{14.0F};
    float                             pixel_density{1.0F};
    int                               cell_width{8};
    int                               cell_height{16};
    int                               columns{80};
    int                               lines{25};
    int                               new_columns{80};
    int                               new_lines{25};
    int                               mouse_column{-1};
    int                               mouse_line{-1};
    int                               mouse_buttons{0};
    const FWidget*                    keyboard_widget{nullptr};  // Only compared
    FPoint                            keyboard_press{};
    bool                              keyboard_tap{false};
    FPoint                            cursor_pos{-1, -1};
    CursorMode                        cursor_mode{CursorMode::Insert};
    bool                              cursor_hidden{true};
    bool                              resize_pending{false};
    bool                              full_redraw{false};
    bool                              needs_present{true};
    bool                              skip_text_input{false};
    bool                              sdl_initialized{false};
};

// FSdlOutput inline functions
//----------------------------------------------------------------------
inline auto FSdlOutput::getClassName() const -> FString
{ return "FSdlOutput"; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getColumnNumber() const -> std::size_t
{ return std::size_t(columns); }

//----------------------------------------------------------------------
inline auto FSdlOutput::getLineNumber() const -> std::size_t
{ return std::size_t(lines); }

//----------------------------------------------------------------------
inline auto FSdlOutput::getTabstop() const -> int
{ return 8; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getMaxColor() const -> int
{ return 256; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getEncoding() const -> Encoding
{ return Encoding::UTF8; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getWindow() const noexcept -> SDL_Window*
{ return window; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getRenderer() const noexcept -> SDL_Renderer*
{ return renderer; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getCellWidth() const noexcept -> int
{ return cell_width; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getCellHeight() const noexcept -> int
{ return cell_height; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getTheme() const noexcept -> const FSdlTheme&
{ return theme; }

//----------------------------------------------------------------------
inline auto FSdlOutput::getThemeName() const noexcept -> const std::string&
{ return theme_name; }

//----------------------------------------------------------------------
inline auto FSdlOutput::hasWidgetShadows() const -> bool
{ return ! theme.isLoaded() || theme.hasShadows(); }

//----------------------------------------------------------------------
inline void FSdlOutput::showCursor()
{ hideCursor(false); }

//----------------------------------------------------------------------
inline auto FSdlOutput::setVGAFont() -> bool
{ return false; }

//----------------------------------------------------------------------
inline auto FSdlOutput::setNewFont() -> bool
{ return false; }

//----------------------------------------------------------------------
inline void FSdlOutput::setNonBlockingRead (bool)
{ }

//----------------------------------------------------------------------
inline auto FSdlOutput::isCursorHideable() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::isMonochrome() const -> bool
{ return false; }

//----------------------------------------------------------------------
inline auto FSdlOutput::isNewFont() const -> bool
{ return false; }

//----------------------------------------------------------------------
inline auto FSdlOutput::isEncodable (const wchar_t&) const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::isFlushTimeout() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::hasTerminalResized() const -> bool
{ return resize_pending; }

//----------------------------------------------------------------------
inline auto FSdlOutput::allowsTerminalSizeManipulation() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::canChangeColorPalette() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::hasHalfBlockCharacter() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::hasShadowCharacter() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::areMetaAndArrowKeysSupported() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline auto FSdlOutput::hasOwnEventSource() const -> bool
{ return true; }

//----------------------------------------------------------------------
inline void FSdlOutput::initScreenSettings()
{ }

//----------------------------------------------------------------------
inline auto FSdlOutput::scrollTerminalForward() -> bool
{ return false; }

//----------------------------------------------------------------------
inline auto FSdlOutput::scrollTerminalReverse() -> bool
{ return false; }

//----------------------------------------------------------------------
inline void FSdlOutput::clearTerminalAttributes()
{ }

//----------------------------------------------------------------------
inline void FSdlOutput::clearTerminalState()
{ }

}  // namespace finalcut

#endif  // FSDLOUTPUT_H
