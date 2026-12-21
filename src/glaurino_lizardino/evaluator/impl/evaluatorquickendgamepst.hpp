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

#ifndef EVALUATORQUICKENDGAMEPST_HPP
#define EVALUATORQUICKENDGAMEPST_HPP

#include "../../genrand/genrandfactory.h"
#include "../ievaluator.h"

namespace Glaurung {

class EvaluatorQuickEndgamePst final : public IEvaluator
{
    friend class EvaluatorFactory;

public:
    virtual ~EvaluatorQuickEndgamePst() = default;

    Value Evaluate(const IPosition &pos) override { return ComputeEgValue(pos); }

private:
    static constexpr std::array<std::array<Value, 64>, 7> egPST_{[]() {
        std::array<std::array<Value, 64>, 7> result{};

        result[PAWN] = {0,   0,   0,   0,   0,   0,   0,   0,   256, 256, 256, 256, 256,
                        256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256,
                        256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256,
                        256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256,
                        256, 256, 256, 256, 0,   0,   0,   0,   0,   0,   0,   0};

        result[KNIGHT] = {730, 756, 781, 794, 794, 781, 756, 730, 756, 781, 807, 820, 820,
                          807, 781, 756, 781, 807, 832, 844, 844, 832, 807, 781, 794, 820,
                          844, 857, 857, 844, 820, 794, 794, 820, 844, 857, 857, 844, 820,
                          794, 781, 807, 832, 844, 844, 832, 807, 781, 756, 781, 807, 820,
                          820, 807, 781, 756, 730, 756, 781, 794, 794, 781, 756, 730};

        result[BISHOP] = {786, 802, 809, 817, 817, 809, 802, 786, 802, 817, 825, 832, 832,
                          825, 817, 802, 809, 825, 832, 839, 839, 832, 825, 809, 817, 832,
                          839, 847, 847, 839, 832, 817, 817, 832, 839, 847, 847, 839, 832,
                          817, 809, 825, 832, 839, 839, 832, 825, 809, 802, 817, 825, 832,
                          832, 825, 817, 802, 786, 802, 809, 817, 817, 809, 802, 786};

        result[ROOK] = {1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282,
                        1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282,
                        1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282,
                        1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282,
                        1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282,
                        1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282, 1282};

        result[QUEEN] = {2499, 2520, 2530, 2540, 2540, 2530, 2520, 2499, 2520, 2540, 2550,
                         2560, 2560, 2550, 2540, 2520, 2530, 2550, 2560, 2570, 2570, 2560,
                         2550, 2530, 2540, 2560, 2570, 2580, 2580, 2570, 2560, 2540, 2540,
                         2560, 2570, 2580, 2580, 2570, 2560, 2540, 2530, 2550, 2560, 2570,
                         2570, 2560, 2550, 2530, 2520, 2540, 2550, 2560, 2560, 2550, 2540,
                         2520, 2499, 2520, 2530, 2540, 2540, 2530, 2520, 2499};

        result[KING] = {16,  78,  108, 139, 139, 108, 78,  16,  78,  139, 170, 200, 200,
                        170, 139, 78,  108, 170, 200, 230, 230, 200, 170, 108, 139, 200,
                        230, 261, 261, 230, 200, 139, 139, 200, 230, 261, 261, 230, 200,
                        139, 108, 170, 200, 230, 230, 200, 170, 108, 78,  139, 170, 200,
                        200, 170, 139, 78,  16,  78,  108, 139, 139, 108, 78,  16};

        return result;
    }()};

    /// Bonus for having the side to move
    static constexpr Value tempoValueEndgame_{20};

    const std::array<std::array<Value, 64>, 16> egPieceSquareTable_;

    EvaluatorQuickEndgamePst(const std::uint8_t randomness)
        : egPieceSquareTable_([&randomness]() {
            std::array<std::array<Value, 64>, 16> result{};
            auto genRand = GenRandFactory::Create();
            for (const auto [s, p] :
                 std::views::cartesian_product(GetAllSquaresRange(), GetAllWhitePiecesRange())) {
                const auto i{static_cast<Value>(
                    (randomness == 0)
                        ? 0
                        : (genRand->genrand_uint32() % (randomness * 2 + 1) - randomness))};
                result[p][s] = egPST_[p][s] + i;
            }
            for (const auto [s, p] :
                 std::views::cartesian_product(GetAllSquaresRange(), GetAllBlackPiecesRange())) {
                result[p][s] = -result[piece_of_opposite_color(p)][flip_square(s)];
            }
            return result;
        }())
    {}

    Value EgPst(const Color c, const PieceType pt, const Square s) const
    {
        return egPieceSquareTable_[piece_of_color_and_type(c, pt)][s];
    }

    Value ComputeEgValue(const IPosition &pos) const
    {
        Value result{VALUE_DRAW};
        for (const auto [c, pt] :
             std::views::cartesian_product(GetAllColorsRange(), GetAllPieceTypesRange())) {
            const Bitboard b{pos.pieces_of_color_and_type(c, pt)};
            for (const auto s : GetAllFlaggedSquares(b)) {
                assert(pos.piece_on(s) == piece_of_color_and_type(c, pt));
                result += EgPst(c, pt, s);
            }
        }
        result += ((tempoValueEndgame_ / 2) * ((pos.side_to_move() == Color::WHITE) ? 1 : -1));
        return result;
    }
};

} // namespace Glaurung

#endif // EVALUATORQUICKENDGAMEPST_HPP
