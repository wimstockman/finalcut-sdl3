/***********************************************************************
* ftextedit.h - Widget FTextEdit (a multi-line text editor)            *
*                                                                      *
* This file is part of the FINAL CUT widget toolkit                    *
*                                                                      *
* Copyright 2026 Wim Stockman <wim@thinkerwim.org>                     *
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
 * ▕▔▔▔▔▔▔▔▔▔▏ ▕▔▔▔▔▔▔▔▔▔▏
 * ▕ FVTerm  ▏ ▕ FObject ▏
 * ▕▁▁▁▁▁▁▁▁▁▏ ▕▁▁▁▁▁▁▁▁▁▏
 *      ▲           ▲
 *      │           │
 *      └─────┬─────┘
 *            │
 *       ▕▔▔▔▔▔▔▔▔▔▏
 *       ▕ FWidget ▏
 *       ▕▁▁▁▁▁▁▁▁▁▏
 *            ▲
 *            │
 *      ▕▔▔▔▔▔▔▔▔▔▔▔▏
 *      ▕ FTextEdit ▏
 *      ▕▁▁▁▁▁▁▁▁▁▁▁▏
 */

#ifndef FTEXTEDIT_H
#define FTEXTEDIT_H

#if !defined (USE_FINAL_H) && !defined (COMPILE_FINAL_CUT)
  #error "Only <final/final.h> can be included directly."
#endif

#include <functional>
#include <string>
#include <vector>

#include "final/core/fwidget.h"

namespace finalcut
{

//----------------------------------------------------------------------
// class FTextEdit
//----------------------------------------------------------------------

// An input field for text of any length. Long lines are wrapped between
// words. A tap or click sets the cursor, a swipe or the mouse wheel
// scrolls. Every change by the user emits the callback "changed".

class FTextEdit : public FWidget
{
  public:
    // Appearance of one character
    struct Style
    {
      FColor fg{FColor::Default};  // Default: the color of the widget
      bool   bold{false};
      bool   italic{false};
      bool   underline{false};
      bool   crossed_out{false};

      friend auto operator == (const Style& a, const Style& b) -> bool
      {
        return a.fg == b.fg && a.bold == b.bold && a.italic == b.italic
            && a.underline == b.underline && a.crossed_out == b.crossed_out;
      }
    };

    // Sets the style of each character: both have the same length
    using Highlighter = std::function<void(const std::wstring&, std::vector<Style>&)>;

    // Constructor
    explicit FTextEdit (FWidget* = nullptr);

    // Accessors
    auto getClassName() const -> FString override;
    auto getText() const -> FString;  // Lines are separated by '\n'
    auto getCursorPosition() const noexcept -> std::size_t;

    // Mutators
    void setText (const FString&);
    void setCursorPosition (std::size_t);
    void setReadOnly (bool = true);
    void setHighlighter (const Highlighter&);  // For example highlightMarkdown
    void clear();
    void resetColors() override;

    // Inquiry
    auto isReadOnly() const noexcept -> bool;

    // Event handlers
    void onKeyPress (FKeyEvent*) override;
    void onMouseDown (FMouseEvent*) override;
    void onMouseUp (FMouseEvent*) override;
    void onMouseMove (FMouseEvent*) override;
    void onWheel (FWheelEvent*) override;
    void onFocusIn (FFocusEvent*) override;
    void onFocusOut (FFocusEvent*) override;

  protected:
    void adjustSize() override;

  private:
    struct Row  // A line on the screen
    {
      std::size_t start;
      std::size_t length;
    };

    // Methods
    void draw() override;
    void drawText();
    void printStyled (const std::wstring&, const Style&);
    void highlight();
    void update();
    void wrap();
    void insert (wchar_t);
    void erase (std::size_t);
    void moveTo (std::size_t);
    void moveRows (int);
    void scrollTo (int);
    void scrollToCursor();
    void processChanged() const;
    auto handleKey (FKey) -> bool;
    auto textWidth() const -> std::size_t;
    auto textHeight() const -> std::size_t;
    auto rowOf (std::size_t) const -> std::size_t;
    auto columnOf (std::size_t) const -> std::size_t;
    auto positionAt (std::size_t, std::size_t) const -> std::size_t;

    // Data members
    std::wstring     text{};
    std::vector<Row> rows{{0, 0}};
    std::vector<Style> styles{};
    Highlighter      highlighter{};
    std::size_t      cursor{0};       // Index in text
    std::size_t      goal_column{0};  // Kept while moving up and down
    std::size_t      top{0};          // First visible row
    std::size_t      wrap_width{0};
    std::size_t      drag_top{0};
    int              drag_y{0};
    bool             pressed{false};
    bool             dragged{false};
    bool             read_only{false};
};

// Shows Markdown markup: headings, bold, italic, strikethrough, lists,
// tasks, quotes, code and links. The text itself stays as it was typed.
void highlightMarkdown (const std::wstring&, std::vector<FTextEdit::Style>&);

// FTextEdit inline functions
//----------------------------------------------------------------------
inline auto FTextEdit::getClassName() const -> FString
{ return "FTextEdit"; }

//----------------------------------------------------------------------
inline auto FTextEdit::getText() const -> FString
{ return FString{text}; }

//----------------------------------------------------------------------
inline auto FTextEdit::getCursorPosition() const noexcept -> std::size_t
{ return cursor; }

//----------------------------------------------------------------------
inline auto FTextEdit::isReadOnly() const noexcept -> bool
{ return read_only; }

}  // namespace finalcut

#endif  // FTEXTEDIT_H
