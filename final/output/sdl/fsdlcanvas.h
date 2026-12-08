/***********************************************************************
* fsdlcanvas.h - Widget with pixel graphics (SDL3 backend)             *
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
 *      ▕▔▔▔▔▔▔▔▔▔▔▔▔▏
 *      ▕ FSdlCanvas ▏
 *      ▕▁▁▁▁▁▁▁▁▁▁▁▁▏
 *
 *  A widget whose area shows pixel graphics. The pixels are drawn with
 *  the SDL3 renderer through a user-supplied draw function. Because
 *  the canvas occupies normal character cells of the virtual terminal,
 *  it is clipped correctly by overlapping windows, menus and dialogs.
 *
 *  In a terminal (no SDL backend) a placeholder text is shown instead.
 */

#ifndef FSDLCANVAS_H
#define FSDLCANVAS_H

#if !defined (USE_FINAL_H) && !defined (COMPILE_FINAL_CUT)
  #error "Only <final/final.h> can be included directly."
#endif

#include <functional>

#include "final/core/fwidget.h"

struct SDL_Renderer;

namespace finalcut
{

//----------------------------------------------------------------------
// class FSdlCanvas
//----------------------------------------------------------------------

class FSdlCanvas : public FWidget
{
  public:
    // Using-declaration
    // Parameters: renderer (target = canvas), width and height in pixels
    using DrawFunction = std::function<void(SDL_Renderer*, int, int)>;

    // Constructor
    explicit FSdlCanvas (FWidget* = nullptr);

    // Disable copy constructor
    FSdlCanvas (const FSdlCanvas&) = delete;

    // Destructor
    ~FSdlCanvas() noexcept override;

    // Disable copy assignment operator (=)
    auto operator = (const FSdlCanvas&) -> FSdlCanvas& = delete;

    // Accessors
    auto getClassName() const -> FString override;
    auto getPixelWidth() const -> int;
    auto getPixelHeight() const -> int;

    // Mutators
    void setDrawFunction (DrawFunction&&);
    void setPlaceholderText (const FString&);

    // Inquiry
    static auto isGraphicsAvailable() -> bool;

    // Methods
    void updateCanvas();  // Calls the draw function again

  protected:
    // Method
    void draw() override;

  private:
    // Data members
    uInt32       canvas_id{0};
    FString      placeholder{"[ graphics: run with --sdl ]"};
};

// FSdlCanvas inline functions
//----------------------------------------------------------------------
inline auto FSdlCanvas::getClassName() const -> FString
{ return "FSdlCanvas"; }

}  // namespace finalcut

#endif  // FSDLCANVAS_H
