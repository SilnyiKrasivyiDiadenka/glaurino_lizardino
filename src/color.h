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

#include <cassert>
#include <cstdint>
#include <ranges>

namespace Glaurung {

////
//// Types
////

enum Color : std::uint8_t { WHITE, BLACK };

////
//// Inline functions
////

inline Color opposite_color(const Color c)
{
    assert((c == Color::WHITE) || (c == Color::BLACK));
    return static_cast<Color>((c ^ 1) & 1);
}

inline auto GetAllColorsRange()
{
    return std::views::iota(0, 2)
           | std::views::transform([](const auto &it) -> Color { return static_cast<Color>(it); });
}

////
//// Prototypes
////

extern bool color_is_ok(Color c);

} // namespace Glaurung

#endif // !defined(COLOR_H_INCLUDED)
