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

////
//// Includes
////

#include "direction.h"
#include "square.h"

namespace Glaurung {

////
//// Variables
////

std::array<std::array<std::uint8_t, 64>, 64> DirectionTable;
std::array<std::array<std::uint8_t, 64>, 64> SignedDirectionTable;

////
//// Functions
////

void init_direction_table()
{
    constexpr std::array<squareDeltaType, 8> deltas = {SquareDelta::E,
                                                       SquareDelta::W,
                                                       SquareDelta::N,
                                                       SquareDelta::S,
                                                       SquareDelta::NE,
                                                       SquareDelta::SW,
                                                       SquareDelta::NW,
                                                       SquareDelta::SE};
    for (const auto [s1, s2] : GetAllSquaresCrossRange()) {
        DirectionTable[s1][s2] = static_cast<std::uint8_t>(DIR_NONE);
        SignedDirectionTable[s1][s2] = static_cast<std::uint8_t>(SIGNED_DIR_NONE);
        if (s1 == s2) {
            continue;
        }
        for (const auto d : GetAllSignedDirectionsRange()) {
            const auto delta = deltas[d];
            if (!IsSquareWithDeltaValid(s1, delta)) {
                continue;
            }
            Square s3{s1};
            Square s4{s1 + delta};
            while ((square_distance(s4, s3) == 1) && (s4 != s2) && square_is_ok(s4)) {
                if (!IsSquareWithDeltaValid(s4, delta)) {
                    break;
                }
                s3 = s4;
                s4 += delta;
            }
            if ((s4 == s2) && (square_distance(s4, s3) == 1)) {
                SignedDirectionTable[s1][s2] = std::uint8_t(d);
                DirectionTable[s1][s2] = std::uint8_t(d / 2);
                break;
            }
        }
    }
}

} // namespace Glaurung
