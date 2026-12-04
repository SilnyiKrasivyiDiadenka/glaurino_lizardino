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

inline static constexpr std::array<squareDeltaType, 8>
    queenAttackRayNeighborSquareDeltas{SquareDelta::E,
                                       SquareDelta::W,
                                       SquareDelta::N,
                                       SquareDelta::S,
                                       SquareDelta::NE,
                                       SquareDelta::SW,
                                       SquareDelta::NW,
                                       SquareDelta::SE};

inline static constexpr std::array<std::pair<squareDeltaType, squareDeltaType>, 8>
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
    QUEEN_ATTACK_RAY_UNDIRECTED_SW = 2,
    QUEEN_ATTACK_RAY_UNDIRECTED_SE = 3,
    QUEEN_ATTACK_RAY_UNDIRECTED_NONE = 4
};

////
//// Variables
////

extern std::array<std::array<queenAttackRay, 64>, 64> queenAttackRaysLookupTable;
extern std::array<std::array<queenAttackRayUndirected, 64>, 64> queenAttackRaysUndirectedLookupTable;

////
//// Inline functions
////

inline queenAttackRayUndirected direction_between_squares(Square s1, Square s2)
{
    return queenAttackRayUndirected(queenAttackRaysUndirectedLookupTable[s1][s2]);
}

inline queenAttackRay signed_direction_between_squares(Square s1, Square s2)
{
    return queenAttackRay(queenAttackRaysLookupTable[s1][s2]);
}

inline auto GetAllQueenAttackRaysRange()
{
    return std::views::iota(std::to_underlying(queenAttackRay::QUEEN_ATTACK_RAY_E),
                            std::to_underlying(queenAttackRay::QUEEN_ATTACK_RAY_NONE))
           | std::views::transform(
               [](const auto &it) -> queenAttackRay { return static_cast<queenAttackRay>(it); });
}

inline queenAttackRayUndirected QueenAttackRayUndirect(const queenAttackRay qar)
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
        return QUEEN_ATTACK_RAY_UNDIRECTED_SW;
    case QUEEN_ATTACK_RAY_SW:
        return QUEEN_ATTACK_RAY_UNDIRECTED_SW;
    case QUEEN_ATTACK_RAY_NW:
        return QUEEN_ATTACK_RAY_UNDIRECTED_SE;
    case QUEEN_ATTACK_RAY_SE:
        return QUEEN_ATTACK_RAY_UNDIRECTED_SE;
    case QUEEN_ATTACK_RAY_NONE:
        return QUEEN_ATTACK_RAY_UNDIRECTED_NONE;
    }
    assert(false);
    return queenAttackRayUndirected{0};
}

////
//// Prototypes
////

extern void init_direction_table();

} // namespace Glaurung

#endif // !defined(DIRECTION_H_INCLUDED)
