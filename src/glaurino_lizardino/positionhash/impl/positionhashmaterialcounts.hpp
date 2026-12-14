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

#ifndef POSITIONHASHMATERIALCOUNTS_HPP
#define POSITIONHASHMATERIALCOUNTS_HPP

#include "positionhashzobrist.hpp"

namespace Glaurung {

class PositionHashMaterialCounts final : public PositionHashZobrist
{
    friend class PositionHashFactory;

public:
    virtual ~PositionHashMaterialCounts() = default;

    IPositionHash::Hash ComputeHash(const Position &pos) const override
    {
        IPositionHash::Hash result{0};
        for (const auto [c, pt] :
             std::views::cartesian_product(GetAllColorsRange(),
                                           GetAllPieceTypesWithoutKingRange())) {
            for (const auto i : std::views::iota(0, pos.piece_count(c, pt) + 1)) {
                result ^= zobrist_[std::to_underlying(c)][pt][i];
            }
        }
        return result;
    }

private:
    PositionHashMaterialCounts()
        : PositionHashZobrist()
    {}
};

} // namespace Glaurung

#endif // POSITIONHASHMATERIALCOUNTS_HPP
