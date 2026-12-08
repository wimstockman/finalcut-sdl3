/***********************************************************************
* sdl-graphics.cpp - Pixel graphics inside FINAL CUT windows (SDL3)    *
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

// Run with:  ./sdl-graphics --sdl
// (or set FINALCUT_BACKEND=sdl). In a terminal the canvas shows a
// placeholder text instead of the graphics.

#include <array>
#include <cmath>
#include <vector>

#include <SDL3/SDL.h>
#include <final/final.h>

using finalcut::FPoint;
using finalcut::FSize;

//----------------------------------------------------------------------
// class GraphicsDialog
//----------------------------------------------------------------------

class GraphicsDialog final : public finalcut::FDialog
{
  public:
    // Constructor
    explicit GraphicsDialog (finalcut::FWidget* = nullptr);

  private:
    // Methods
    void initLayout() override;
    void drawScene (SDL_Renderer*, int, int) const;

    // Event handlers
    void onTimer (finalcut::FTimerEvent*) override;
    void onClose (finalcut::FCloseEvent*) override;

    // Callback method
    void cb_pause();

    // Data members
    finalcut::FSdlCanvas canvas{this};
    finalcut::FButton    pause_button{"&Pause", this};
    finalcut::FButton    quit_button{"&Quit", this};
    finalcut::FLabel     info{this};
    double               phase{0.0};
    bool                 paused{false};
};

//----------------------------------------------------------------------
GraphicsDialog::GraphicsDialog (finalcut::FWidget* parent)
  : finalcut::FDialog{parent}
{
  canvas.setDrawFunction
  (
    [this] (SDL_Renderer* renderer, int width, int height)
    {
      drawScene (renderer, width, height);
    }
  );

  pause_button.addCallback ("clicked", this, &GraphicsDialog::cb_pause);
  quit_button.addCallback
  (
    "clicked",
    finalcut::getFApplication(),
    &finalcut::FApplication::cb_exitApp,
    this
  );

  addTimer (33);  // about 30 frames per second
}

//----------------------------------------------------------------------
void GraphicsDialog::initLayout()
{
  setText ("Pixel graphics in a FINAL CUT dialog");
  setGeometry (FPoint{3, 2}, FSize{60, 21});
  canvas.setGeometry (FPoint{2, 2}, FSize{42, 16});
  pause_button.setGeometry (FPoint{46, 2}, FSize{10, 1});
  quit_button.setGeometry (FPoint{46, 5}, FSize{10, 1});
  info.setGeometry (FPoint{46, 8}, FSize{12, 9});

  if ( finalcut::FSdlCanvas::isGraphicsAvailable() )
    info << "Canvas:\n42x16 cells\n= "
         << canvas.getPixelWidth() << "x\n  "
         << canvas.getPixelHeight() << " px\n\n"
         << "Drag the\nother window\nover it!";
  else
    info << "Start with\n--sdl to see\nthe graphics";

  FDialog::initLayout();
}

//----------------------------------------------------------------------
void GraphicsDialog::drawScene (SDL_Renderer* renderer, int width, int height) const
{
  const auto w = float(width);
  const auto h = float(height);
  const auto p = float(phase);

  // Animated color gradient (one quad with four vertex colors)
  auto color = [p] (float offset)
  {
    return SDL_FColor{ 0.35F + 0.35F * std::sin(p + offset)
                     , 0.25F + 0.25F * std::sin(p * 0.7F + offset + 2.0F)
                     , 0.55F + 0.35F * std::sin(p * 0.5F + offset + 4.0F)
                     , 1.0F };
  };

  std::array<SDL_Vertex, 4> quad
  {{
    { {0.0F, 0.0F}, color(0.0F), {0.0F, 0.0F} },
    { {w,    0.0F}, color(1.5F), {0.0F, 0.0F} },
    { {0.0F, h   }, color(3.0F), {0.0F, 0.0F} },
    { {w,    h   }, color(4.5F), {0.0F, 0.0F} }
  }};
  const std::array<int, 6> indices{{0, 1, 2, 2, 1, 3}};
  SDL_RenderGeometry ( renderer, nullptr, quad.data(), int(quad.size())
                     , indices.data(), int(indices.size()) );

  // Grid
  SDL_SetRenderDrawColor (renderer, 255, 255, 255, 40);

  for (float x{0.0F}; x < w; x += w / 12.0F)
    SDL_RenderLine (renderer, x, 0.0F, x, h);

  for (float y{0.0F}; y < h; y += h / 8.0F)
    SDL_RenderLine (renderer, 0.0F, y, w, y);

  // Lissajous curve
  constexpr int point_count = 720;
  std::vector<SDL_FPoint> curve(point_count + 1);

  for (int i{0}; i <= point_count; i++)
  {
    const float t = float(i) * 2.0F * float(M_PI) / float(point_count);
    curve[std::size_t(i)].x = w / 2.0F + w * 0.42F * std::sin(3.0F * t + p);
    curve[std::size_t(i)].y = h / 2.0F + h * 0.40F * std::sin(4.0F * t);
  }

  SDL_SetRenderDrawColor (renderer, 255, 255, 160, 255);

  for (int d{0}; d < 2; d++)  // 2 px wide line
  {
    for (auto& pt : curve)
      pt.x += float(d);

    SDL_RenderLines (renderer, curve.data(), int(curve.size()));
  }

  // Rotating triangle with colored corners
  const float cx = w / 2.0F;
  const float cy = h / 2.0F;
  const float radius = std::min(w, h) * 0.22F;
  std::array<SDL_Vertex, 3> triangle{};
  const std::array<SDL_FColor, 3> corner_colors
  {{
    {1.0F, 0.3F, 0.3F, 0.85F},
    {0.3F, 1.0F, 0.3F, 0.85F},
    {0.3F, 0.5F, 1.0F, 0.85F}
  }};

  for (std::size_t i{0}; i < 3; i++)
  {
    const float angle = -p * 1.3F + float(i) * 2.0F * float(M_PI) / 3.0F;
    triangle[i].position = {cx + radius * std::cos(angle), cy + radius * std::sin(angle)};
    triangle[i].color = corner_colors[i];
  }

  SDL_RenderGeometry (renderer, nullptr, triangle.data(), 3, nullptr, 0);
}

//----------------------------------------------------------------------
void GraphicsDialog::onTimer (finalcut::FTimerEvent*)
{
  if ( paused )
    return;

  phase += 0.05;
  canvas.updateCanvas();
}

//----------------------------------------------------------------------
void GraphicsDialog::onClose (finalcut::FCloseEvent* ev)
{
  finalcut::FApplication::closeConfirmationDialog (this, ev);
}

//----------------------------------------------------------------------
void GraphicsDialog::cb_pause()
{
  paused = ! paused;
  pause_button.setText (paused ? "&Resume" : "&Pause");
  pause_button.redraw();
}


//----------------------------------------------------------------------
//                               main part
//----------------------------------------------------------------------

auto main (int argc, char* argv[]) -> int
{
  finalcut::FApplication app{argc, argv};

  GraphicsDialog dialog{&app};
  finalcut::FWidget::setMainWidget (&dialog);
  dialog.show();

  // A second window to show that the graphics are clipped correctly
  finalcut::FDialog other{&dialog};
  other.setText ("Move me");
  other.setGeometry (FPoint{48, 15}, FSize{28, 8});
  finalcut::FLabel label{"I am a normal text\nwindow. Drag me over\nthe graphics.", &other};
  label.setGeometry (FPoint{2, 2}, FSize{24, 3});
  other.show();

  return app.exec();
}
