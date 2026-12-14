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

#ifndef POSITIONHASHPAWNSSET_HPP
#define POSITIONHASHPAWNSSET_HPP

#include "positionhashzobrist.hpp"

namespace Glaurung {

class PositionHashPawnsSet final : public PositionHashZobrist
{
    friend class PositionHashFactory;

public:
    virtual ~PositionHashPawnsSet() = default;

    IPositionHash::Hash ComputeHash(const Position &pos) const override
    {
        IPositionHash::Hash result{0};
        for (const auto c : GetAllColorsRange()) {
            const Bitboard b = pos.pawns(c);
            for (const auto s : GetAllFlaggedSquares(b)) {
                result ^= zobrist_[std::to_underlying(c)][PAWN][s];
            }
        }
        return result;
    }

private:
    PositionHashPawnsSet()
        : PositionHashZobrist()
    {}
};

} // namespace Glaurung

#endif // POSITIONHASHPAWNSSET_HPP
