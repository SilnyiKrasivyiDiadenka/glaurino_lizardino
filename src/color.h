/*
  Glaurung, a UCI chess playing engine.
  Copyright (C) 2004-2008 Tord Romstad

  Glaurung is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
  
  Glaurung is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
  
  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#if !defined(COLOR_H_INCLUDED)
#define COLOR_H_INCLUDED

////
//// Includes
////

#include <array>
#include <cassert>

namespace Glaurung {

////
//// Types
////

enum class Color { WHITE, BLACK };

////
//// Inline functions
////

inline bool color_is_ok(Color c)
{
    return (c == Color::WHITE) || (c == Color::BLACK);
}

inline Color opposite_color(const Color c)
{
    assert(color_is_ok(c));
    Color result{};
    switch (c) {
    case Color::WHITE:
        result = Color::BLACK;
        break;
    case Color::BLACK:
        result = Color::WHITE;
        break;
    }
    return result;
}

inline constexpr const std::array<Color, 2> &GetAllColorsRange()
{
    static constexpr std::array<Color, 2> result{Color::WHITE, Color::BLACK};
    return result;
}

} // namespace Glaurung

#endif // !defined(COLOR_H_INCLUDED)
