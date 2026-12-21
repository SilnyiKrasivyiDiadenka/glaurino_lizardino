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

/*
  The code in this file is based on the opening book code in PolyGlot
  by Fabien Letouzey.  PolyGlot is available under the GNU General
  Public License, and can be downloaded from http://wbec-ridderkerk.nl
*/

#ifndef POSITIONHASHPOLYGLOTZOBRIST_HPP
#define POSITIONHASHPOLYGLOTZOBRIST_HPP

#include "../../genrand/genrandfactory.h"
#include "../ipositionhash.h"
#include <array>
#include <cstdint>

namespace Glaurung {

class PositionHashPolyGlotZobrist final : public IPositionHash
{
    friend class PositionHashFactory;

public:
    virtual ~PositionHashPolyGlotZobrist() = default;

    std::unique_ptr<IPositionHash> Clone() const override
    {
        return std::unique_ptr<IPositionHash>(new PositionHashPolyGlotZobrist(*this));
    }

    IPositionHash::Hash ComputeHash(const IPosition &pos) const override
    {
        return static_cast<IPositionHash::Hash>(book_key(pos));
    }

private:
    PositionHashPolyGlotZobrist() {}

    const std::array<std::uint64_t, 781> randomValues_{[]() {
        std::array<std::uint64_t, 781> result{};
        auto genRandPZ = GenRandFactory::Create(GenRandFactory::IMPL::POLYGLOT_ZOBRIST);
        std::ranges::for_each(result, [&genRandPZ](auto &it) { it = genRandPZ->genrand_uint64(); });
        assert(result.front() == 0x9D39247E33776D41ULL);
        assert(result.back() == 0xF8D626AAAF278509ULL);
        return result;
    }()};

    static constexpr std::size_t randomValuesShiftPiece_{0};
    static constexpr std::size_t randomValuesShiftCastle_{768};
    static constexpr std::size_t randomValuesShiftPassant_{772};
    static constexpr std::size_t randomValuesShiftTurn_{780};

    static constexpr std::array<std::size_t, 15>
        pieceTo12_{0, 0, 2, 4, 6, 8, 10, 0, 0, 1, 3, 5, 7, 9, 11};

    std::uint64_t book_key(const IPosition &pos) const
    {
        std::uint64_t result{0};

        for (const auto c : GetAllColorsRange()) {
            const Bitboard b = pos.pieces_of_color(c);
            for (const auto &s : GetAllFlaggedSquares(b)) {
                const auto p = pos.piece_on(s);
                assert(piece_is_ok(p));
                assert(color_of_piece(p) == c);

                result ^= book_piece_key(p, s);
            }
        }

        result ^= book_castle_key(pos);
        result ^= book_ep_key(pos);
        result ^= book_color_key(pos);

        return result;
    }

    std::uint64_t book_piece_key(Piece p, Square s) const
    {
        return randomValues_[randomValuesShiftPiece_
                             + (((pieceTo12_[static_cast<std::size_t>(p)] ^ 1) << 6)
                                | (static_cast<std::size_t>(s) & 0b0011'1111))];
    }

    std::uint64_t book_castle_key(const IPosition &pos) const
    {
        std::uint64_t result = 0ULL;

        if (pos.can_castle_kingside(Color::WHITE)) {
            result ^= randomValues_[randomValuesShiftCastle_ + 0];
        }
        if (pos.can_castle_queenside(Color::WHITE)) {
            result ^= randomValues_[randomValuesShiftCastle_ + 1];
        }
        if (pos.can_castle_kingside(Color::BLACK)) {
            result ^= randomValues_[randomValuesShiftCastle_ + 2];
        }
        if (pos.can_castle_queenside(Color::BLACK)) {
            result ^= randomValues_[randomValuesShiftCastle_ + 3];
        }
        return result;
    }

    std::uint64_t book_ep_key(const IPosition &pos) const
    {
        return (pos.ep_square() == SQ_NONE)
                   ? 0ULL
                   : randomValues_[randomValuesShiftPassant_ + square_file(pos.ep_square())];
    }

    std::uint64_t book_color_key(const IPosition &pos) const
    {
        return (pos.side_to_move() == Color::WHITE) ? randomValues_[randomValuesShiftTurn_] : 0ULL;
    }
};

} // namespace Glaurung

#endif // POSITIONHASHPOLYGLOTZOBRIST_HPP
