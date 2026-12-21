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

#if !defined(DIRECTION_H_INCLUDED)
#define DIRECTION_H_INCLUDED

////
//// Includes
////

#include "square.h"
#include <algorithm>

namespace Glaurung {

////
//// Types
////

enum queenAttackRay : std::uint8_t {
    QUEEN_ATTACK_RAY_E,
    QUEEN_ATTACK_RAY_W,
    QUEEN_ATTACK_RAY_N,
    QUEEN_ATTACK_RAY_S,
    QUEEN_ATTACK_RAY_NE,
    QUEEN_ATTACK_RAY_SW,
    QUEEN_ATTACK_RAY_NW,
    QUEEN_ATTACK_RAY_SE,
    QUEEN_ATTACK_RAY_NONE
};

inline constexpr std::array<squareDeltaType, 8> queenAttackRayNeighborSquareDeltas{SquareDelta::E,
                                                                                   SquareDelta::W,
                                                                                   SquareDelta::N,
                                                                                   SquareDelta::S,
                                                                                   SquareDelta::NE,
                                                                                   SquareDelta::SW,
                                                                                   SquareDelta::NW,
                                                                                   SquareDelta::SE};

inline constexpr std::array<std::pair<squareDeltaType, squareDeltaType>, 8>
    queenAttackRayNeighborSquareCoordinates{std::pair<squareDeltaType, squareDeltaType>{1, 0},
                                            std::pair<squareDeltaType, squareDeltaType>{-1, 0},
                                            std::pair<squareDeltaType, squareDeltaType>{0, 1},
                                            std::pair<squareDeltaType, squareDeltaType>{0, -1},
                                            std::pair<squareDeltaType, squareDeltaType>{1, 1},
                                            std::pair<squareDeltaType, squareDeltaType>{-1, -1},
                                            std::pair<squareDeltaType, squareDeltaType>{-1, 1},
                                            std::pair<squareDeltaType, squareDeltaType>{1, -1}};

enum queenAttackRayUndirected : std::uint8_t {
    QUEEN_ATTACK_RAY_UNDIRECTED_E_W = 0,
    QUEEN_ATTACK_RAY_UNDIRECTED_N_S = 1,
    QUEEN_ATTACK_RAY_UNDIRECTED_NE_SW = 2,
    QUEEN_ATTACK_RAY_UNDIRECTED_NW_SE = 3,
    QUEEN_ATTACK_RAY_UNDIRECTED_NONE = 4
};

////
//// Helper functions
////

inline constexpr auto GetAllQueenAttackRaysRange()
{
    return std::views::iota(std::to_underlying(queenAttackRay::QUEEN_ATTACK_RAY_E),
                            std::to_underlying(queenAttackRay::QUEEN_ATTACK_RAY_NONE))
           | std::views::transform(
               [](const auto &it) -> queenAttackRay { return static_cast<queenAttackRay>(it); });
}

inline constexpr queenAttackRayUndirected QueenAttackRayUndirect(const queenAttackRay qar)
{
    switch (qar) {
    case QUEEN_ATTACK_RAY_E:
        return QUEEN_ATTACK_RAY_UNDIRECTED_E_W;
    case QUEEN_ATTACK_RAY_W:
        return QUEEN_ATTACK_RAY_UNDIRECTED_E_W;
    case QUEEN_ATTACK_RAY_N:
        return QUEEN_ATTACK_RAY_UNDIRECTED_N_S;
    case QUEEN_ATTACK_RAY_S:
        return QUEEN_ATTACK_RAY_UNDIRECTED_N_S;
    case QUEEN_ATTACK_RAY_NE:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NE_SW;
    case QUEEN_ATTACK_RAY_SW:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NE_SW;
    case QUEEN_ATTACK_RAY_NW:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NW_SE;
    case QUEEN_ATTACK_RAY_SE:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NW_SE;
    case QUEEN_ATTACK_RAY_NONE:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NONE;
    }
    assert(false);
    return queenAttackRayUndirected{QUEEN_ATTACK_RAY_UNDIRECTED_NONE};
}

////
//// Variables
////

inline constexpr std::array<std::array<queenAttackRay, 64>, 64> queenAttackRaysLookupTable{
    []() {
        std::array<std::array<queenAttackRay, 64>, 64> result;
        std::ranges::for_each(result, [](auto &it) { it.fill(QUEEN_ATTACK_RAY_NONE); });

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
                    result[squareFrom][squareTo] = ray;
                } else {
                    break;
                }
            }
        }

        return result;
    }()};

inline constexpr std::array<std::array<queenAttackRayUndirected, 64>, 64>
    queenAttackRaysUndirectedLookupTable{[]() {
        std::array<std::array<queenAttackRayUndirected, 64>, 64> result;
        for (const auto [i, j] :
             std::views::cartesian_product(std::views::iota(0, 64), std::views::iota(0, 64))) {
            result[i][j] = QueenAttackRayUndirect(queenAttackRaysLookupTable[i][j]);
        }
        return result;
    }()};

////
//// Inline functions
////

inline constexpr queenAttackRayUndirected direction_between_squares(const Square s1, const Square s2)
{
    return queenAttackRaysUndirectedLookupTable[s1][s2];
}

inline constexpr queenAttackRay signed_direction_between_squares(const Square s1, const Square s2)
{
    return queenAttackRaysLookupTable[s1][s2];
}

} // namespace Glaurung

#endif // !defined(DIRECTION_H_INCLUDED)
