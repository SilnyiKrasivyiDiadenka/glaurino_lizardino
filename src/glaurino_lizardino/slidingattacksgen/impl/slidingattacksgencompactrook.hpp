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

#ifndef SLIDINGATTACKSGENCOMPACTROOK_HPP
#define SLIDINGATTACKSGENCOMPACTROOK_HPP

#include "../../../bitboard.h"
#include "../../../piece.h"
#include "slidingattacksgen.hpp"
#include <array>
#include <ranges>

namespace Glaurung {

class SlidingAttacksGenCompactRook final : public SlidingAttacksGen
{
    friend class SlidingAttacksGenFactory;

public:
    virtual ~SlidingAttacksGenCompactRook() = default;

    Bitboard rook_attacks_bb(Square s, Bitboard blockers) const override
    {
        return file_attacks_bb(s, blockers) | rank_attacks_bb(s, blockers);
    }

private:
    static const std::array<std::array<Bitboard, 64>, 8> FileAttacks;
    static const std::array<std::array<Bitboard, 64>, 8> RankAttacks;

    SlidingAttacksGenCompactRook() = default;

    Bitboard file_attacks_bb(Square s, Bitboard blockers) const
    {
        const Bitboard b{(blockers >> square_file(s)) & 0x01010101010100ULL};
        return FileAttacks[square_rank(s)][(b * 0xd6e8802041d0c441ULL) >> 58] & file_bb(s);
    }

    Bitboard rank_attacks_bb(Square s, Bitboard blockers) const
    {
        const Bitboard b{(blockers >> ((s & 56) + 1)) & 63};
        return RankAttacks[square_file(s)][b] & rank_bb(s);
    }

    static constexpr std::array<std::array<Bitboard, 64>, 8> ComputeFileAndRankAttacks(bool isFile)
    {
        std::array<std::array<Bitboard, 64>, 8> result{};
        for (const std::uint8_t i : std::views::iota(0, 64)) {
            const Bitboard b1{[&i, &isFile]() {
                Bitboard result{EmptyBoardBB};
                for (const std::uint8_t j : std::views::iota(0, 6)) {
                    if (i & (1 << j)) {
                        result |= (std::uint64_t{1} << ((j + 1) * (1 + isFile * 7)));
                    }
                }
                return result;
            }()};

            for (const std::uint8_t j : std::views::iota(0, 8)) {
                Bitboard b2{[&j, &b1, &isFile]() {
                    Bitboard result{EmptyBoardBB};
                    std::int8_t s{1};
                    for (const std::uint8_t k : std::views::iota(0, 2)) {
                        for (std::uint8_t l = j + s; l >= 0 && l <= 7; l += s) {
                            result |= (isFile ? RankBB[l] : FileBB[l]);
                            if (b1 & (std::uint64_t{1} << (l * (1 + isFile * 7)))) {
                                break;
                            }
                        }
                        s *= -1;
                    }
                    return result;
                }()};

                if (isFile) {
                    result[j][(b1 * 0xd6e8802041d0c441ULL) >> 58] = b2;
                } else {
                    result[j][i] = b2;
                }
            }
        }
        return result;
    }
};

constexpr std::array<std::array<Bitboard, 64>, 8> SlidingAttacksGenCompactRook::FileAttacks
    = SlidingAttacksGenCompactRook::ComputeFileAndRankAttacks(true);

constexpr std::array<std::array<Bitboard, 64>, 8> SlidingAttacksGenCompactRook::RankAttacks
    = SlidingAttacksGenCompactRook::ComputeFileAndRankAttacks(false);

} // namespace Glaurung

#endif // SLIDINGATTACKSGENCOMPACTROOK_HPP
