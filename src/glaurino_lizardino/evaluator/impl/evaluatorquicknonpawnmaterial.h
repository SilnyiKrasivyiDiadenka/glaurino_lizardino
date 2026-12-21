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

#ifndef EVALUATORQUICKNONPAWNMATERIAL_HPP
#define EVALUATORQUICKNONPAWNMATERIAL_HPP

#include "../ievaluator.h"

namespace Glaurung {

/// computes the total non-pawn middle game material score for the given side.

class EvaluatorQuickNonPawnMaterial final : public IEvaluator
{
    friend class EvaluatorFactory;

public:
    virtual ~EvaluatorQuickNonPawnMaterial() = default;

    Value Evaluate(const IPosition &pos) override
    {
        return EvaluateFromColorPerspective(pos, Color::WHITE)
               - EvaluateFromColorPerspective(pos, Color::BLACK);
    }

    Value EvaluateFromColorPerspective(const IPosition &pos, const Color c) override
    {
        return ComputeNonPawnMaterial(pos, c);
    }

private:
    EvaluatorQuickNonPawnMaterial() = default;

    Value ComputeNonPawnMaterial(const IPosition &pos, const Color c) const
    {
        Value result{0};
        for (const auto pt : GetAllPieceTypesWithoutPawnWithoutKingRange()) {
            const Bitboard b = pos.pieces_of_color_and_type(c, pt);
            for (const auto s : GetAllFlaggedSquares(b)) {
                assert(pos.piece_on(s) == piece_of_color_and_type(c, pt));
                result += piece_value_midgame(pt);
            }
        }
        return result;
    }
};

} // namespace Glaurung

#endif // EVALUATORQUICKNONPAWNMATERIAL_HPP
