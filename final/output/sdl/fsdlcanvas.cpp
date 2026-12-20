/***********************************************************************
* fsdlcanvas.cpp - Widget with pixel graphics (SDL3 backend)           *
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

#include <vector>

#include "final/core/fc.h"
#include "final/core/ftypes.h"
#include "final/output/sdl/fsdlcanvas.h"
#include "final/output/sdl/fsdloutput.h"

namespace finalcut
{

//----------------------------------------------------------------------
// class FSdlCanvas
//----------------------------------------------------------------------

// constructors and destructor
//----------------------------------------------------------------------
FSdlCanvas::FSdlCanvas (FWidget* parent)
  : FWidget{parent}
{
  if ( auto output = FSdlOutput::getInstance() )
    canvas_id = output->registerCanvas(this);
}

//----------------------------------------------------------------------
FSdlCanvas::~FSdlCanvas() noexcept  // destructor
{
  if ( canvas_id == 0 )
    return;

  if ( auto output = FSdlOutput::getInstance() )
    output->unregisterCanvas(canvas_id);
}


// public methods of FSdlCanvas
//----------------------------------------------------------------------
auto FSdlCanvas::getPixelWidth() const -> int
{
  const auto output = FSdlOutput::getInstance();
  return output ? int(getWidth()) * output->getCellWidth() : 0;
}

//----------------------------------------------------------------------
auto FSdlCanvas::getPixelHeight() const -> int
{
  const auto output = FSdlOutput::getInstance();
  return output ? int(getHeight()) * output->getCellHeight() : 0;
}

//----------------------------------------------------------------------
void FSdlCanvas::setDrawFunction (DrawFunction&& fn)
{
  if ( auto output = FSdlOutput::getInstance() )
    output->setCanvasDrawFunction (canvas_id, std::move(fn));
}

//----------------------------------------------------------------------
void FSdlCanvas::setPlaceholderText (const FString& text)
{
  placeholder = text;
}

//----------------------------------------------------------------------
auto FSdlCanvas::isGraphicsAvailable() -> bool
{
  return FSdlOutput::getInstance() != nullptr;
}

//----------------------------------------------------------------------
void FSdlCanvas::updateCanvas()
{
  if ( auto output = FSdlOutput::getInstance() )
    output->requestCanvasRedraw(canvas_id);
}


// protected methods of FSdlCanvas
//----------------------------------------------------------------------
void FSdlCanvas::draw()
{
  const auto width = getWidth();
  const auto height = getHeight();

  if ( width == 0 || height == 0 )
    return;

  setColor();

  if ( canvas_id == 0 )
  {
    // Text terminal: show a placeholder
    const FString blank_line(width, L' ');

    for (std::size_t y{1}; y <= height; y++)
      print() << FPoint{1, int(y)} << blank_line;

    const auto text = placeholder.left(width);
    const auto x = int((width - text.getLength()) / 2) + 1;
    print() << FPoint{x, int(height + 1) / 2} << text;
    return;
  }

  // Fill the widget with marker cells. Each cell knows its canvas
  // and its position, so the backend can draw the matching part
  // of the canvas picture into it.
  std::vector<FChar> line(width);

  for (std::size_t y{0}; y < height; y++)
  {
    for (std::size_t x{0}; x < width; x++)
    {
      FChar& fchar = line[x];
      fchar = FChar{};
      fchar.ch[0] = FSdlOutput::CANVAS_MARKER;
      fchar.ch[1] = wchar_t(canvas_id);
      fchar.ch[2] = wchar_t(x + 1);
      fchar.ch[3] = wchar_t(y + 1);
      // Default colors mark an uncovered cell. Window shadows replace
      // them, so the backend can darken the graphics underneath.
      fchar.color = FCellColor{FColor::Default, FColor::Default};
      fchar.setCharWidth(1);
    }

    setPrintPos (FPoint{1, int(y + 1)});
    print (line);
  }
}

}  // namespace finalcut
