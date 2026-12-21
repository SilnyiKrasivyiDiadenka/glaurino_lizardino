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

#ifndef EVALUATORQUICKMIDDLEGAMEPST_HPP
#define EVALUATORQUICKMIDDLEGAMEPST_HPP

#include "../../genrand/genrandfactory.h"
#include "../ievaluator.h"

namespace Glaurung {

class EvaluatorQuickMiddlegamePst final : public IEvaluator
{
    friend class EvaluatorFactory;

public:
    virtual ~EvaluatorQuickMiddlegamePst() = default;

    Value Evaluate(const IPosition &pos) override { return ComputeMgValue(pos); }

private:
    static constexpr std::array<std::array<Value, 64>, 7> mgPST_{[]() {
        std::array<std::array<Value, 64>, 7> result{};

        result[PAWN] = {0,   0,   0,   0,   0,   0,   0,   0,   166, 192, 204, 216, 216,
                        204, 192, 166, 166, 192, 210, 242, 242, 210, 192, 166, 166, 192,
                        220, 268, 268, 220, 192, 166, 166, 192, 220, 242, 242, 220, 192,
                        166, 166, 192, 210, 216, 216, 210, 192, 166, 166, 192, 204, 216,
                        216, 204, 192, 166, 0,   0,   0,   0,   0,   0,   0,   0};

        result[KNIGHT] = {704, 730, 756, 768, 768, 756, 730, 704, 743, 768, 794, 807, 807,
                          794, 768, 743, 781, 807, 832, 844, 844, 832, 807, 781, 807, 832,
                          857, 870, 870, 857, 832, 807, 820, 844, 870, 883, 883, 870, 844,
                          820, 820, 844, 870, 883, 883, 870, 844, 820, 781, 807, 832, 844,
                          844, 832, 807, 781, 650, 768, 794, 807, 807, 794, 768, 650};

        result[BISHOP] = {786, 786, 792, 797, 797, 792, 786, 786, 812, 832, 827, 832, 832,
                          827, 832, 812, 817, 827, 842, 837, 837, 842, 827, 817, 822, 832,
                          837, 852, 852, 837, 832, 822, 822, 832, 837, 852, 852, 837, 832,
                          822, 817, 827, 842, 837, 837, 842, 827, 817, 812, 832, 827, 832,
                          832, 827, 832, 812, 812, 812, 817, 822, 822, 817, 812, 812};

        result[ROOK] = {1267, 1275, 1282, 1289, 1289, 1282, 1275, 1267, 1267, 1275, 1282,
                        1289, 1289, 1282, 1275, 1267, 1267, 1275, 1282, 1289, 1289, 1282,
                        1275, 1267, 1267, 1275, 1282, 1289, 1289, 1282, 1275, 1267, 1267,
                        1275, 1282, 1289, 1289, 1282, 1275, 1267, 1267, 1275, 1282, 1289,
                        1289, 1282, 1275, 1267, 1267, 1275, 1282, 1289, 1289, 1282, 1275,
                        1267, 1267, 1275, 1282, 1289, 1289, 1282, 1275, 1267};

        result[QUEEN] = {2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                         2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                         2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                         2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                         2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560,
                         2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560, 2560};

        result[KING] = {302, 328, 276, 225, 225, 276, 328, 302, 276, 302, 251, 200, 200,
                        251, 302, 276, 225, 251, 200, 149, 149, 200, 251, 225, 200, 225,
                        175, 124, 124, 175, 225, 200, 175, 200, 149, 98,  98,  149, 200,
                        175, 149, 175, 124, 72,  72,  124, 175, 149, 124, 149, 98,  47,
                        47,  98,  149, 124, 98,  124, 72,  21,  21,  72,  124, 98};

        return result;
    }()};

    /// Bonus for having the side to move
    static constexpr Value tempoValueMidgame_{50};

    const std::array<std::array<Value, 64>, 16> mgPieceSquareTable_;

    EvaluatorQuickMiddlegamePst(const std::uint8_t randomness)
        : mgPieceSquareTable_([&randomness]() {
            std::array<std::array<Value, 64>, 16> result{};
            auto genRand = GenRandFactory::Create();
            for (const auto [s, p] :
                 std::views::cartesian_product(GetAllSquaresRange(), GetAllWhitePiecesRange())) {
                const auto i{static_cast<Value>(
                    (randomness == 0)
                        ? 0
                        : (genRand->genrand_uint32() % (randomness * 2 + 1) - randomness))};
                result[p][s] = mgPST_[p][s] + i;
            }
            for (const auto [s, p] :
                 std::views::cartesian_product(GetAllSquaresRange(), GetAllBlackPiecesRange())) {
                result[p][s] = -result[piece_of_opposite_color(p)][flip_square(s)];
            }
            return result;
        }())
    {}

    Value MgPst(const Color c, const PieceType pt, const Square s) const
    {
        return mgPieceSquareTable_[piece_of_color_and_type(c, pt)][s];
    }

    Value ComputeMgValue(const IPosition &pos) const
    {
        Value result{VALUE_DRAW};
        for (const auto [c, pt] :
             std::views::cartesian_product(GetAllColorsRange(), GetAllPieceTypesRange())) {
            const Bitboard b{pos.pieces_of_color_and_type(c, pt)};
            for (const auto s : GetAllFlaggedSquares(b)) {
                assert(pos.piece_on(s) == piece_of_color_and_type(c, pt));
                result += MgPst(c, pt, s);
            }
        }
        result += ((tempoValueMidgame_ / 2) * ((pos.side_to_move() == Color::WHITE) ? 1 : -1));
        return result;
    }
};

} // namespace Glaurung

#endif // EVALUATORQUICKMIDDLEGAMEPST_HPP
