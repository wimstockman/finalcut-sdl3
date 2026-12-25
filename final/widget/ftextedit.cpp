/***********************************************************************
* ftextedit.cpp - Widget FTextEdit (a multi-line text editor)          *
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

#include <algorithm>
#include <string>

#include "final/core/fapplication.h"
#include "final/core/fevent.h"
#include "final/core/fwidgetcolors.h"
#include "final/widget/ftextedit.h"

namespace finalcut
{

namespace
{

//----------------------------------------------------------------------
inline auto charWidth (wchar_t ch) -> std::size_t
{
  return getColumnWidth(ch);
}

}  // namespace


//----------------------------------------------------------------------
// class FTextEdit
//----------------------------------------------------------------------

// constructor
//----------------------------------------------------------------------
FTextEdit::FTextEdit (FWidget* parent)
  : FWidget{parent}
{
  FTextEdit::resetColors();
  FWidget::setVisibleCursor();
}

// public methods of FTextEdit
//----------------------------------------------------------------------
void FTextEdit::setText (const FString& str)
{
  text.clear();

  for (const wchar_t ch : str.toWString())
  {
    if ( ch == L'\t' )
      text += L' ';
    else if ( ch == L'\n' || ch >= 0x20 )
      text += ch;
  }

  cursor = 0;
  goal_column = 0;
  top = 0;
  wrap();
}

//----------------------------------------------------------------------
void FTextEdit::setCursorPosition (std::size_t pos)
{
  moveTo (pos);
}

//----------------------------------------------------------------------
void FTextEdit::setReadOnly (bool enable)
{
  read_only = enable;
  setVisibleCursor (! enable);
}

//----------------------------------------------------------------------
void FTextEdit::setHighlighter (const Highlighter& function)
{
  highlighter = function;
  highlight();
}

//----------------------------------------------------------------------
void FTextEdit::clear()
{
  setText (FString{});
}

//----------------------------------------------------------------------
void FTextEdit::resetColors()
{
  const auto& field = getColorTheme()->input_field;

  if ( ! isEnabled() )
  {
    setForegroundColor (field.inactive_fg);
    setBackgroundColor (field.inactive_bg);
  }
  else  // Also with focus: colored text must stay readable
  {
    setForegroundColor (field.fg);
    setBackgroundColor (field.bg);
  }

  FWidget::resetColors();
}

//----------------------------------------------------------------------
void FTextEdit::onKeyPress (FKeyEvent* ev)
{
  if ( ! handleKey(ev->key()) )
    return;

  ev->accept();
  update();
}

//----------------------------------------------------------------------
void FTextEdit::onMouseDown (FMouseEvent* ev)
{
  if ( ev->getButton() != MouseButton::Left )
    return;

  pressed = true;
  dragged = false;
  drag_y = ev->getY();
  drag_top = top;
}

//----------------------------------------------------------------------
void FTextEdit::onMouseMove (FMouseEvent* ev)
{
  if ( ! pressed || ev->getButton() != MouseButton::Left )
    return;

  if ( ev->getY() != drag_y )
    dragged = true;

  if ( dragged )
  {
    // The text follows the finger
    scrollTo (int(drag_top) + drag_y - ev->getY());
    update();
  }
}

//----------------------------------------------------------------------
void FTextEdit::onMouseUp (FMouseEvent* ev)
{
  if ( ! pressed || ev->getButton() != MouseButton::Left )
    return;

  pressed = false;

  if ( dragged )
    return;  // A swipe only scrolls

  if ( ! hasFocus() )
    setWidgetFocus(this);

  const auto y = std::size_t(std::max(1, ev->getY())) - 1;
  const auto x = std::size_t(std::max(2, ev->getX())) - 2;
  const auto row = std::min(top + y, rows.size() - 1);
  moveTo (positionAt(row, x));
  update();
}

//----------------------------------------------------------------------
void FTextEdit::onWheel (FWheelEvent* ev)
{
  if ( ev->getWheel() == MouseWheel::Up )
    scrollTo (int(top) - 3);
  else if ( ev->getWheel() == MouseWheel::Down )
    scrollTo (int(top) + 3);

  update();
}

//----------------------------------------------------------------------
void FTextEdit::onFocusIn (FFocusEvent* ev)
{
  resetColors();
  FWidget::onFocusIn(ev);
}

//----------------------------------------------------------------------
void FTextEdit::onFocusOut (FFocusEvent* ev)
{
  resetColors();
  pressed = false;
  FWidget::onFocusOut(ev);
}


// protected methods of FTextEdit
//----------------------------------------------------------------------
void FTextEdit::adjustSize()
{
  FWidget::adjustSize();
  wrap();
  scrollToCursor();
}


// private methods of FTextEdit
//----------------------------------------------------------------------
void FTextEdit::draw()
{
  if ( wrap_width != textWidth() )
    wrap();

  if ( rowOf(cursor) >= top + textHeight() && ! dragged )
    scrollToCursor();  // The widget became smaller

  scrollTo (int(top));
  drawText();
}

//----------------------------------------------------------------------
void FTextEdit::drawText()
{
  const auto width = textWidth();
  const auto height = textHeight();
  setColor (getForegroundColor(), getBackgroundColor());

  for (std::size_t y{0}; y < height; y++)
  {
    std::wstring run{L' '};  // Characters with the same style
    Style style{};
    std::size_t column{0};
    print() << FPoint{1, int(y) + 1};

    if ( top + y < rows.size() )
    {
      const auto& row = rows[top + y];

      for (auto i = row.start; i < row.start + row.length; i++)
      {
        const auto w = charWidth(text[i]);

        if ( column + w > width )
          break;  // Only spaces at the end of a wrapped line

        const Style next = ( i < styles.size() ) ? styles[i] : Style{};

        if ( ! (next == style) )
        {
          printStyled (run, style);
          run.clear();
          style = next;
        }

        run += text[i];
        column += w;
      }
    }

    printStyled (run, style);
    std::wstring line(width - column, L' ');

    // Marks in the margin: there is more text above or below
    if ( y == 0 && top > 0 )
      line += wchar_t(UniChar::BlackUpPointingTriangle);
    else if ( y + 1 == height && top + height < rows.size() )
      line += wchar_t(UniChar::BlackDownPointingTriangle);
    else
      line += L' ';

    printStyled (line, Style{});
  }

  const auto row = rowOf(cursor);
  const bool visible = ( row >= top && row < top + height );

  if ( ! read_only )
    setVisibleCursor (visible);

  if ( visible )
    setCursorPos ({ int(std::min(columnOf(cursor), width)) + 2
                  , int(row - top) + 1 });
}

//----------------------------------------------------------------------
void FTextEdit::printStyled (const std::wstring& str, const Style& style)
{
  if ( str.empty() )
    return;

  setColor ( style.fg == FColor::Default ? getForegroundColor() : style.fg
           , getBackgroundColor() );
  setBold (style.bold);
  setItalic (style.italic);
  setUnderline (style.underline);
  setCrossedOut (style.crossed_out);
  print (FString{str});
  setBold (false);
  setItalic (false);
  setUnderline (false);
  setCrossedOut (false);
}

//----------------------------------------------------------------------
void FTextEdit::highlight()
{
  styles.assign (text.length(), Style{});

  if ( highlighter )
    highlighter (text, styles);
}

//----------------------------------------------------------------------
void FTextEdit::update()
{
  if ( ! isShown() )
    return;

  drawText();
  forceTerminalUpdate();
}

//----------------------------------------------------------------------
void FTextEdit::wrap()
{
  wrap_width = textWidth();
  rows.clear();
  std::size_t start{0};
  std::size_t column{0};
  std::size_t next_word{0};  // Start of the current word

  for (std::size_t i{0}; i < text.length(); i++)
  {
    if ( text[i] == L'\n' )
    {
      rows.push_back ({start, i - start});
      start = i + 1;
      next_word = start;
      column = 0;
      continue;
    }

    if ( text[i] == L' ' )
    {
      column++;  // Spaces may stick out: they start no new line
      next_word = i + 1;
      continue;
    }

    const auto w = charWidth(text[i]);

    if ( column + w > wrap_width && i > start )
    {
      // Break before this word, or inside a word that fills the line
      const auto end = ( next_word > start ) ? next_word : i;
      rows.push_back ({start, end - start});
      start = end;
      next_word = start;
      column = 0;

      for (auto n = start; n < i; n++)
        column += charWidth(text[n]);
    }

    column += w;
  }

  rows.push_back ({start, text.length() - start});
  highlight();
}

//----------------------------------------------------------------------
void FTextEdit::insert (wchar_t ch)
{
  text.insert (cursor, 1, ch);
  wrap();
  moveTo (cursor + 1);
  processChanged();
}

//----------------------------------------------------------------------
void FTextEdit::erase (std::size_t pos)
{
  text.erase (pos, 1);
  wrap();
  moveTo (pos);
  processChanged();
}

//----------------------------------------------------------------------
void FTextEdit::moveTo (std::size_t pos)
{
  cursor = std::min(pos, text.length());
  goal_column = columnOf(cursor);
  scrollToCursor();
}

//----------------------------------------------------------------------
void FTextEdit::moveRows (int distance)
{
  const auto last = int(rows.size()) - 1;
  const auto row = std::max(0, std::min(last, int(rowOf(cursor)) + distance));
  cursor = positionAt(std::size_t(row), goal_column);
  scrollToCursor();
}

//----------------------------------------------------------------------
void FTextEdit::scrollTo (int row)
{
  const auto max_top = std::max(0, int(rows.size()) - int(textHeight()));
  top = std::size_t(std::max(0, std::min(max_top, row)));
}

//----------------------------------------------------------------------
void FTextEdit::scrollToCursor()
{
  const auto row = rowOf(cursor);

  if ( row < top )
    top = row;
  else if ( row >= top + textHeight() )
    top = row + 1 - textHeight();
}

//----------------------------------------------------------------------
void FTextEdit::processChanged() const
{
  emitCallback("changed");
}

//----------------------------------------------------------------------
auto FTextEdit::handleKey (FKey key) -> bool
{
  const auto row = rowOf(cursor);
  const auto page = int(textHeight());

  // Movement
  if ( key == FKey::Left )
    moveTo (cursor > 0 ? cursor - 1 : 0);
  else if ( key == FKey::Right )
    moveTo (cursor + 1);
  else if ( key == FKey::Up && row > 0 )
    moveRows (-1);
  else if ( key == FKey::Down && row + 1 < rows.size() )
    moveRows (1);
  else if ( key == FKey::Page_up )
    moveRows (-page);
  else if ( key == FKey::Page_down )
    moveRows (page);
  else if ( key == FKey::Home )
    moveTo (rows[row].start);
  else if ( key == FKey::End )
    moveTo (positionAt(row, std::size_t(-1)));
  // Changes
  else if ( read_only )
    return false;
  else if ( key == FKey::Return || key == FKey::Enter )
    insert (L'\n');
  else if ( key == FKey::Backspace || key == FKey::Erase )
  {
    if ( cursor > 0 )
      erase (cursor - 1);
  }
  else if ( key == FKey::Del_char )
  {
    if ( cursor < text.length() )
      erase (cursor);
  }
  else if ( uInt32(key) >= 0x20 && uInt32(key) != 0x7f && uInt32(key) <= 0x10ffff )
    insert (wchar_t(key));
  else
    return false;  // For example Tab and Escape

  return true;
}

//----------------------------------------------------------------------
auto FTextEdit::textWidth() const -> std::size_t
{
  // One column margin on each side; the right one also holds the cursor
  return std::max(std::size_t(3), getWidth()) - 2;
}

//----------------------------------------------------------------------
auto FTextEdit::textHeight() const -> std::size_t
{
  return std::max(std::size_t(1), getHeight());
}

//----------------------------------------------------------------------
auto FTextEdit::rowOf (std::size_t pos) const -> std::size_t
{
  // The last row that starts at or before the position
  const auto iter = std::upper_bound ( rows.begin(), rows.end(), pos
                                     , [] (std::size_t p, const Row& row)
                                       { return p < row.start; } );
  return std::size_t(iter - rows.begin()) - 1;
}

//----------------------------------------------------------------------
auto FTextEdit::columnOf (std::size_t pos) const -> std::size_t
{
  std::size_t column{0};

  for (auto i = rows[rowOf(pos)].start; i < pos; i++)
    column += charWidth(text[i]);

  return column;
}

//----------------------------------------------------------------------
auto FTextEdit::positionAt (std::size_t row, std::size_t column) const -> std::size_t
{
  auto pos = rows[row].start;
  auto end = pos + rows[row].length;

  // The end of a wrapped line is already the start of the next one
  if ( row + 1 < rows.size() && rows[row + 1].start == end && end > pos )
    end--;

  for (std::size_t x{0}; pos < end; pos++)
  {
    x += charWidth(text[pos]);

    if ( x > column )
      break;
  }

  return pos;
}


//----------------------------------------------------------------------
// Markdown
//----------------------------------------------------------------------

namespace
{

using Style = FTextEdit::Style;
using Styles = std::vector<Style>;

constexpr FColor MARK_COLOR    = FColor::Grey37;       // The signs * # ` etc.
constexpr FColor HEADING_COLOR = FColor::Blue3;
constexpr FColor LIST_COLOR    = FColor::DarkOrange3;
constexpr FColor CODE_COLOR    = FColor::DarkGreen;
constexpr FColor QUOTE_COLOR   = FColor::Purple4;
constexpr FColor LINK_COLOR    = FColor::DodgerBlue3;

//----------------------------------------------------------------------
inline auto isBlank (wchar_t ch) -> bool
{
  return ch == L' ' || ch == L'\n';
}

//----------------------------------------------------------------------
inline auto isWordChar (wchar_t ch) -> bool
{
  return (ch >= L'0' && ch <= L'9') || (ch >= L'A' && ch <= L'Z')
      || (ch >= L'a' && ch <= L'z') || ch >= 0xc0;
}

//----------------------------------------------------------------------
void setColors (Styles& styles, std::size_t from, std::size_t to, FColor color)
{
  for (auto i = from; i < to; i++)
    styles[i].fg = color;
}

//----------------------------------------------------------------------
auto matches (const std::wstring& text, std::size_t pos, std::size_t end, const std::wstring& what) -> bool
{
  return pos + what.length() <= end && text.compare(pos, what.length(), what) == 0;
}

//----------------------------------------------------------------------
void markInline (const std::wstring& text, Styles& styles, std::size_t pos, std::size_t end)
{
  // Markup inside a line; it never continues on the next line
  const auto begin = pos;

  while ( pos < end )
  {
    const auto ch = text[pos];

    if ( ch == L'\\' && pos + 1 < end )
    {
      styles[pos].fg = MARK_COLOR;  // The next character is no markup
      pos += 2;
      continue;
    }

    if ( ch == L'`' )
    {
      const auto close = text.find(L'`', pos + 1);

      if ( close != std::wstring::npos && close < end )
      {
        setColors (styles, pos + 1, close, CODE_COLOR);
        styles[pos].fg = styles[close].fg = MARK_COLOR;
        pos = close + 1;
        continue;
      }

      // Not closed yet: show it up to the end of the line
      setColors (styles, pos + 1, end, CODE_COLOR);
      styles[pos].fg = MARK_COLOR;
      return;
    }

    if ( ch == L'[' )
    {
      const auto middle = text.find(L"](", pos + 1);
      const auto close = ( middle < end ) ? text.find(L')', middle) : std::wstring::npos;

      if ( close != std::wstring::npos && close < end )
      {
        setColors (styles, pos, close + 1, MARK_COLOR);
        setColors (styles, pos + 1, middle, LINK_COLOR);

        for (auto i = pos + 1; i < middle; i++)
          styles[i].underline = true;

        pos = close + 1;
        continue;
      }
    }

    if ( matches(text, pos, end, L"https://") || matches(text, pos, end, L"http://") )
    {
      while ( pos < end && text[pos] != L' ' )
      {
        styles[pos].fg = LINK_COLOR;
        styles[pos++].underline = true;
      }

      continue;
    }

    if ( ch == L'*' || ch == L'_' || ch == L'~' )
    {
      std::size_t n{1};  // Number of signs

      while ( n < 3 && pos + n < end && text[pos + n] == ch )
        n++;

      const std::wstring sign(n, ch);
      const auto from = pos + n;
      const bool opens = from < end && ! isBlank(text[from])
                      && ( ch != L'~' || n == 2 )
                      && ! ( ch == L'_' && pos > begin && isWordChar(text[pos - 1]) );
      auto close = opens ? text.find(sign, from + 1) : std::wstring::npos;

      // The end sign stands directly after a word
      while ( close < end
           && ( isBlank(text[close - 1])
             || ( ch == L'_' && close + n < end && isWordChar(text[close + n]) )
             || ( n == 1 && close + 1 < end && text[close + 1] == ch ) ) )
      {
        auto next = close;

        while ( next < end && text[next] == ch )
          next++;

        close = text.find(sign, std::max(next, close + 1));
      }

      const bool closed = close < end;
      const bool word_start = pos == begin || ! isWordChar(text[pos - 1]);

      if ( ! closed && word_start && ( ch != L'~' || n == 2 )
        && ( opens || (from == end && n >= 2) ) )
        close = end;  // Not closed yet: show it up to the end of the line

      if ( close <= end )
      {
        for (auto i = from; i < close; i++)
        {
          styles[i].crossed_out = styles[i].crossed_out || ch == L'~';
          styles[i].bold = styles[i].bold || (ch != L'~' && n >= 2);
          styles[i].italic = styles[i].italic || (ch != L'~' && n != 2);
        }

        markInline (text, styles, from, close);  // For example **bold *and italic***
        setColors (styles, pos, from, MARK_COLOR);

        if ( closed )
          setColors (styles, close, close + n, MARK_COLOR);

        pos = closed ? close + n : end;
        continue;
      }

      pos = from;
      continue;
    }

    pos++;
  }
}

//----------------------------------------------------------------------
void markLine (const std::wstring& text, Styles& styles, std::size_t start, std::size_t end)
{
  auto pos = start;

  while ( pos < end && text[pos] == L' ' )
    pos++;

  if ( pos == end )
    return;

  // Heading
  std::size_t level{0};

  while ( pos + level < end && text[pos + level] == L'#' )
    level++;

  if ( level >= 1 && level <= 6 && (pos + level == end || text[pos + level] == L' ') )
  {
    for (auto i = pos + level; i < end; i++)
    {
      styles[i].fg = HEADING_COLOR;
      styles[i].bold = true;
      styles[i].underline = ( level == 1 && i > pos + level );
    }

    setColors (styles, pos, pos + level, MARK_COLOR);
    markInline (text, styles, pos + level, end);
    return;
  }

  // Horizontal line
  const auto last = text.find_last_not_of(L' ', end - 1);

  if ( last - pos >= 2 && (text[pos] == L'-' || text[pos] == L'*' || text[pos] == L'_')
    && text.find_first_not_of(text[pos], pos) > last )
  {
    setColors (styles, pos, end, MARK_COLOR);
    return;
  }

  // Quote
  if ( text[pos] == L'>' )
  {
    for (auto i = pos; i < end; i++)
    {
      styles[i].fg = QUOTE_COLOR;
      styles[i].italic = i > pos;
    }

    markInline (text, styles, pos + 1, end);
    return;
  }

  // List: "- ", "* ", "+ " or "1. "
  auto item = pos;

  while ( item < end && text[item] >= L'0' && text[item] <= L'9' )
    item++;

  const bool number = item > pos && item < end && (text[item] == L'.' || text[item] == L')');
  const bool bullet = text[pos] == L'-' || text[pos] == L'*' || text[pos] == L'+';

  if ( (number || bullet) && item + 1 < end && text[item + 1] == L' ' )
  {
    for (auto i = pos; i <= item; i++)
    {
      styles[i].fg = LIST_COLOR;
      styles[i].bold = true;
    }

    pos = item + 2;

    // Task: "- [ ] " or "- [x] "
    if ( bullet && pos + 2 < end && text[pos] == L'[' && text[pos + 2] == L']'
      && (text[pos + 1] == L' ' || text[pos + 1] == L'x' || text[pos + 1] == L'X') )
    {
      const bool finished = text[pos + 1] != L' ';

      for (auto i = pos; i < pos + 3; i++)
      {
        styles[i].fg = finished ? CODE_COLOR : LIST_COLOR;
        styles[i].bold = true;
      }

      pos += 3;

      if ( finished )
      {
        for (auto i = pos + 1; i < end; i++)
        {
          styles[i].fg = MARK_COLOR;
          styles[i].crossed_out = true;
        }

        return;
      }
    }
  }

  markInline (text, styles, pos, end);
}

}  // namespace

//----------------------------------------------------------------------
void highlightMarkdown (const std::wstring& text, std::vector<FTextEdit::Style>& styles)
{
  bool code{false};  // Between two lines with ```

  for (std::size_t start{0}; start < text.length(); )
  {
    const auto end = std::min(text.find(L'\n', start), text.length());

    if ( matches(text, start, end, L"```") )
    {
      setColors (styles, start, end, MARK_COLOR);
      code = ! code;
    }
    else if ( code )
      setColors (styles, start, end, CODE_COLOR);
    else
      markLine (text, styles, start, end);

    start = end + 1;
  }
}

}  // namespace finalcut
