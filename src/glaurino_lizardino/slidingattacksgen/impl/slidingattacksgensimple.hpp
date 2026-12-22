/*
    glaurino_lizardino, a UCI chess playing engine.
    Copyright (C) 2026 SilnyiKrasivyiDiadenka

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

    https://github.com/SilnyiKrasivyiDiadenka/glaurino_lizardino
*/

#ifndef SLIDINGATTACKSGENSIMPLE_HPP
#define SLIDINGATTACKSGENSIMPLE_HPP

#include "../../../direction.h"
#include "../islidingattacksgen.h"
#include <array>

namespace Glaurung {

class SlidingAttacksGenSimple final : public ISlidingAttacksGen
{
    friend class SlidingAttacksGenFactory;

public:
    virtual ~SlidingAttacksGenSimple() = default;

    Bitboard rook_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        const auto pseudoAttacks{RookPseudoAttacks[s]};
        if (!(pseudoAttacks & blockers)) {
            return pseudoAttacks;
        } else {
            return sliding_piece_attacks_bb(s, blockers, rookRays);
        }
    }

    Bitboard bishop_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        const auto pseudoAttacks{BishopPseudoAttacks[s]};
        if (!(pseudoAttacks & blockers)) {
            return pseudoAttacks;
        } else {
            return sliding_piece_attacks_bb(s, blockers, bishopRays);
        }
    }

    Bitboard queen_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        const auto pseudoAttacks{QueenPseudoAttacks[s]};
        if (!(pseudoAttacks & blockers)) {
            return pseudoAttacks;
        } else {
            return rook_attacks_bb(s, blockers) | bishop_attacks_bb(s, blockers);
        }
    }

private:
    static constexpr std::array<queenAttackRay, 4> rookRays{queenAttackRay::QUEEN_ATTACK_RAY_E,
                                                            queenAttackRay::QUEEN_ATTACK_RAY_W,
                                                            queenAttackRay::QUEEN_ATTACK_RAY_N,
                                                            queenAttackRay::QUEEN_ATTACK_RAY_S};

    static constexpr std::array<queenAttackRay, 4> bishopRays{queenAttackRay::QUEEN_ATTACK_RAY_NE,
                                                              queenAttackRay::QUEEN_ATTACK_RAY_SW,
                                                              queenAttackRay::QUEEN_ATTACK_RAY_NW,
                                                              queenAttackRay::QUEEN_ATTACK_RAY_SE};

    SlidingAttacksGenSimple() = default;

    Bitboard sliding_piece_attacks_bb(const Square s,
                                      const Bitboard blockers,
                                      const std::array<queenAttackRay, 4> &attackRays) const
    {
        Bitboard result{EmptyBoardBB};
        const auto startFile{square_file(s)};
        const auto startRank{square_rank(s)};
        for (const auto rayType : attackRays) {
            const auto rayDirection{queenAttackRayNeighborSquareCoordinates[rayType]};
            File nextFile{startFile};
            Rank nextRank{startRank};
            while ((static_cast<std::int8_t>(nextFile) + rayDirection.first >= 0)
                   && (static_cast<std::int8_t>(nextFile) + rayDirection.first < 8)
                   && (static_cast<std::int8_t>(nextRank) + rayDirection.second >= 0)
                   && (static_cast<std::int8_t>(nextRank) + rayDirection.second < 8)) {
                nextFile = nextFile + rayDirection.first;
                nextRank = nextRank + rayDirection.second;
                const auto nextSquare{make_square(nextFile, nextRank)};
                set_bit(&result, nextSquare);
                if (set_mask_bb(nextSquare) & blockers) {
                    break;
                }
            }
        }
        return result;
    }
};

} // namespace Glaurung

#endif // SLIDINGATTACKSGENSIMPLE_HPP
