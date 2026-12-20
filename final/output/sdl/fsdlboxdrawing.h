/***********************************************************************
* fsdlboxdrawing.h - Line segment table for box drawing characters     *
*                                                                      *
* This file is part of the FINAL CUT widget toolkit                    *
*                                                                      *
* FINAL CUT is free software; you can redistribute it and/or modify    *
* it under the terms of the GNU Lesser General Public License as       *
* published by the Free Software Foundation; either version 3 of       *
* the License, or (at your option) any later version.                  *
***********************************************************************/

// Generated from the Unicode character names (U+2500 to U+257F).
// Each entry stores the line weight of the four arms of a character:
//   bits 0-1 = up, bits 2-3 = right, bits 4-5 = down, bits 6-7 = left
//   weight: 0 = none, 1 = light, 2 = heavy, 3 = double

#ifndef FSDLBOXDRAWING_H
#define FSDLBOXDRAWING_H

#include <array>
#include <cstdint>

namespace finalcut
{

namespace sdl
{

struct BoxDrawingEntry
{
  char32_t      code;
  std::uint8_t  arms;
};

constexpr std::array<BoxDrawingEntry, 125> box_drawing_table
{{
  {0x2500, 0x44},  // ─ Light Horizontal
  {0x2501, 0x88},  // ━ Heavy Horizontal
  {0x2502, 0x11},  // │ Light Vertical
  {0x2503, 0x22},  // ┃ Heavy Vertical
  {0x2504, 0x44},  // ┄ Light Triple Dash Horizontal
  {0x2505, 0x88},  // ┅ Heavy Triple Dash Horizontal
  {0x2506, 0x11},  // ┆ Light Triple Dash Vertical
  {0x2507, 0x22},  // ┇ Heavy Triple Dash Vertical
  {0x2508, 0x44},  // ┈ Light Quadruple Dash Horizontal
  {0x2509, 0x88},  // ┉ Heavy Quadruple Dash Horizontal
  {0x250a, 0x11},  // ┊ Light Quadruple Dash Vertical
  {0x250b, 0x22},  // ┋ Heavy Quadruple Dash Vertical
  {0x250c, 0x14},  // ┌ Light Down And Right
  {0x250d, 0x18},  // ┍ Down Light And Right Heavy
  {0x250e, 0x24},  // ┎ Down Heavy And Right Light
  {0x250f, 0x28},  // ┏ Heavy Down And Right
  {0x2510, 0x50},  // ┐ Light Down And Left
  {0x2511, 0x90},  // ┑ Down Light And Left Heavy
  {0x2512, 0x60},  // ┒ Down Heavy And Left Light
  {0x2513, 0xa0},  // ┓ Heavy Down And Left
  {0x2514, 0x05},  // └ Light Up And Right
  {0x2515, 0x09},  // ┕ Up Light And Right Heavy
  {0x2516, 0x06},  // ┖ Up Heavy And Right Light
  {0x2517, 0x0a},  // ┗ Heavy Up And Right
  {0x2518, 0x41},  // ┘ Light Up And Left
  {0x2519, 0x81},  // ┙ Up Light And Left Heavy
  {0x251a, 0x42},  // ┚ Up Heavy And Left Light
  {0x251b, 0x82},  // ┛ Heavy Up And Left
  {0x251c, 0x15},  // ├ Light Vertical And Right
  {0x251d, 0x19},  // ┝ Vertical Light And Right Heavy
  {0x251e, 0x16},  // ┞ Up Heavy And Right Down Light
  {0x251f, 0x25},  // ┟ Down Heavy And Right Up Light
  {0x2520, 0x26},  // ┠ Vertical Heavy And Right Light
  {0x2521, 0x1a},  // ┡ Down Light And Right Up Heavy
  {0x2522, 0x29},  // ┢ Up Light And Right Down Heavy
  {0x2523, 0x2a},  // ┣ Heavy Vertical And Right
  {0x2524, 0x51},  // ┤ Light Vertical And Left
  {0x2525, 0x91},  // ┥ Vertical Light And Left Heavy
  {0x2526, 0x52},  // ┦ Up Heavy And Left Down Light
  {0x2527, 0x61},  // ┧ Down Heavy And Left Up Light
  {0x2528, 0x62},  // ┨ Vertical Heavy And Left Light
  {0x2529, 0x92},  // ┩ Down Light And Left Up Heavy
  {0x252a, 0xa1},  // ┪ Up Light And Left Down Heavy
  {0x252b, 0xa2},  // ┫ Heavy Vertical And Left
  {0x252c, 0x54},  // ┬ Light Down And Horizontal
  {0x252d, 0x94},  // ┭ Left Heavy And Right Down Light
  {0x252e, 0x58},  // ┮ Right Heavy And Left Down Light
  {0x252f, 0x98},  // ┯ Down Light And Horizontal Heavy
  {0x2530, 0x64},  // ┰ Down Heavy And Horizontal Light
  {0x2531, 0xa4},  // ┱ Right Light And Left Down Heavy
  {0x2532, 0x68},  // ┲ Left Light And Right Down Heavy
  {0x2533, 0xa8},  // ┳ Heavy Down And Horizontal
  {0x2534, 0x45},  // ┴ Light Up And Horizontal
  {0x2535, 0x85},  // ┵ Left Heavy And Right Up Light
  {0x2536, 0x49},  // ┶ Right Heavy And Left Up Light
  {0x2537, 0x89},  // ┷ Up Light And Horizontal Heavy
  {0x2538, 0x46},  // ┸ Up Heavy And Horizontal Light
  {0x2539, 0x86},  // ┹ Right Light And Left Up Heavy
  {0x253a, 0x4a},  // ┺ Left Light And Right Up Heavy
  {0x253b, 0x8a},  // ┻ Heavy Up And Horizontal
  {0x253c, 0x55},  // ┼ Light Vertical And Horizontal
  {0x253d, 0x95},  // ┽ Left Heavy And Right Vertical Light
  {0x253e, 0x59},  // ┾ Right Heavy And Left Vertical Light
  {0x253f, 0x99},  // ┿ Vertical Light And Horizontal Heavy
  {0x2540, 0x56},  // ╀ Up Heavy And Down Horizontal Light
  {0x2541, 0x65},  // ╁ Down Heavy And Up Horizontal Light
  {0x2542, 0x66},  // ╂ Vertical Heavy And Horizontal Light
  {0x2543, 0x96},  // ╃ Left Up Heavy And Right Down Light
  {0x2544, 0x5a},  // ╄ Right Up Heavy And Left Down Light
  {0x2545, 0xa5},  // ╅ Left Down Heavy And Right Up Light
  {0x2546, 0x69},  // ╆ Right Down Heavy And Left Up Light
  {0x2547, 0x9a},  // ╇ Down Light And Up Horizontal Heavy
  {0x2548, 0xa9},  // ╈ Up Light And Down Horizontal Heavy
  {0x2549, 0xa6},  // ╉ Right Light And Left Vertical Heavy
  {0x254a, 0x6a},  // ╊ Left Light And Right Vertical Heavy
  {0x254b, 0xaa},  // ╋ Heavy Vertical And Horizontal
  {0x254c, 0x44},  // ╌ Light Double Dash Horizontal
  {0x254d, 0x88},  // ╍ Heavy Double Dash Horizontal
  {0x254e, 0x11},  // ╎ Light Double Dash Vertical
  {0x254f, 0x22},  // ╏ Heavy Double Dash Vertical
  {0x2550, 0xcc},  // ═ Double Horizontal
  {0x2551, 0x33},  // ║ Double Vertical
  {0x2552, 0x1c},  // ╒ Down Single And Right Double
  {0x2553, 0x34},  // ╓ Down Double And Right Single
  {0x2554, 0x3c},  // ╔ Double Down And Right
  {0x2555, 0xd0},  // ╕ Down Single And Left Double
  {0x2556, 0x70},  // ╖ Down Double And Left Single
  {0x2557, 0xf0},  // ╗ Double Down And Left
  {0x2558, 0x0d},  // ╘ Up Single And Right Double
  {0x2559, 0x07},  // ╙ Up Double And Right Single
  {0x255a, 0x0f},  // ╚ Double Up And Right
  {0x255b, 0xc1},  // ╛ Up Single And Left Double
  {0x255c, 0x43},  // ╜ Up Double And Left Single
  {0x255d, 0xc3},  // ╝ Double Up And Left
  {0x255e, 0x1d},  // ╞ Vertical Single And Right Double
  {0x255f, 0x37},  // ╟ Vertical Double And Right Single
  {0x2560, 0x3f},  // ╠ Double Vertical And Right
  {0x2561, 0xd1},  // ╡ Vertical Single And Left Double
  {0x2562, 0x73},  // ╢ Vertical Double And Left Single
  {0x2563, 0xf3},  // ╣ Double Vertical And Left
  {0x2564, 0xdc},  // ╤ Down Single And Horizontal Double
  {0x2565, 0x74},  // ╥ Down Double And Horizontal Single
  {0x2566, 0xfc},  // ╦ Double Down And Horizontal
  {0x2567, 0xcd},  // ╧ Up Single And Horizontal Double
  {0x2568, 0x47},  // ╨ Up Double And Horizontal Single
  {0x2569, 0xcf},  // ╩ Double Up And Horizontal
  {0x256a, 0xdd},  // ╪ Vertical Single And Horizontal Double
  {0x256b, 0x77},  // ╫ Vertical Double And Horizontal Single
  {0x256c, 0xff},  // ╬ Double Vertical And Horizontal
  {0x256d, 0x14},  // ╭ Light Arc Down And Right
  {0x256e, 0x50},  // ╮ Light Arc Down And Left
  {0x256f, 0x41},  // ╯ Light Arc Up And Left
  {0x2570, 0x05},  // ╰ Light Arc Up And Right
  {0x2574, 0x40},  // ╴ Light Left
  {0x2575, 0x01},  // ╵ Light Up
  {0x2576, 0x04},  // ╶ Light Right
  {0x2577, 0x10},  // ╷ Light Down
  {0x2578, 0x80},  // ╸ Heavy Left
  {0x2579, 0x02},  // ╹ Heavy Up
  {0x257a, 0x08},  // ╺ Heavy Right
  {0x257b, 0x20},  // ╻ Heavy Down
  {0x257c, 0x48},  // ╼ Light Left And Heavy Right
  {0x257d, 0x21},  // ╽ Light Up And Heavy Down
  {0x257e, 0x84},  // ╾ Heavy Left And Light Right
  {0x257f, 0x12},  // ╿ Heavy Up And Light Down
}};

}  // namespace sdl

}  // namespace finalcut

#endif  // FSDLBOXDRAWING_H
