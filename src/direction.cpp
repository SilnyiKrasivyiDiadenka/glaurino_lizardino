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
#include <algorithm>

namespace Glaurung {

////
//// Variables
////

std::array<std::array<queenAttackRay, 64>, 64> queenAttackRaysLookupTable;
std::array<std::array<queenAttackRayUndirected, 64>, 64> queenAttackRaysUndirectedLookupTable;

////
//// Functions
////

void init_direction_table()
{
    std::ranges::for_each(queenAttackRaysLookupTable,
                          [](auto &it) { it.fill(QUEEN_ATTACK_RAY_NONE); });

    std::ranges::for_each(queenAttackRaysUndirectedLookupTable,
                          [](auto &it) { it.fill(QUEEN_ATTACK_RAY_UNDIRECTED_NONE); });

    for (const auto [squareFrom, ray] :
         std::views::cartesian_product(GetAllSquaresRange(), GetAllQueenAttackRaysRange())) {
        const auto fileFrom{square_file(squareFrom)};
        const auto rankFrom{square_rank(squareFrom)};
        const auto rayNeighborSquareCoordinate = queenAttackRayNeighborSquareCoordinates[ray];
        auto fileTo{fileFrom};
        auto rankTo{rankFrom};
        while (true) {
            if (IsFileWithDeltaValid(fileTo, rayNeighborSquareCoordinate.first)
                && IsRankWithDeltaValid(rankTo, rayNeighborSquareCoordinate.second)) {
                fileTo = fileTo + rayNeighborSquareCoordinate.first;
                rankTo = rankTo + rayNeighborSquareCoordinate.second;
                const auto squareTo = make_square(fileTo, rankTo);
                queenAttackRaysLookupTable[squareFrom][squareTo] = ray;
            } else {
                break;
            }
        }
    }

    for (const auto [i, j] :
         std::views::cartesian_product(std::views::iota(0, 64), std::views::iota(0, 64))) {
        queenAttackRaysUndirectedLookupTable[i][j] = QueenAttackRayUndirect(
            queenAttackRaysLookupTable[i][j]);
    }
}

} // namespace Glaurung
