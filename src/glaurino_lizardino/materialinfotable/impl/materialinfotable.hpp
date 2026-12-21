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

#ifndef MATERIALINFOTABLE_HPP
#define MATERIALINFOTABLE_HPP

#include "../../evaluator/evaluatorfactory.h"
#include "../../materialinfo/materialinfofactory.h"
#include "../imaterialinfotable.h"
#include <array>
#include <map>
#include <unordered_map>

namespace Glaurung {

class MaterialInfoTable : public IMaterialInfoTable
{
    friend class MaterialInfoTableFactory;

public:
    virtual ~MaterialInfoTable() = default;

    void clear() override { entries_.clear(); }

    IMaterialInfo &get_material_info(const IPosition &pos) override
    {
        const auto key{GetMaterialKey(pos)};

        const std::array<Value, 2>
            npMaterial{evalQuickNonPawnMaterial_->EvaluateFromColorPerspective(pos, Color::WHITE),
                       evalQuickNonPawnMaterial_->EvaluateFromColorPerspective(pos, Color::BLACK)};

        // If mi->key matches the position's material hash key, it means that we
        // have analysed this material configuration before, and we can simply
        // return the information we found the last time instead of recomputing it:
        const auto existing{FindEntry(key)};
        if (existing != nullptr) {
            return *existing;
        }

        IMaterialInfo::info mi{};

        // A special case before looking for a specialized evaluation function:
        // KNN vs K is a draw:
        if ((key == KNNKMaterialKey) || (key == KKNNMaterialKey)) {
            mi.factor_ = {SCALE_FACTOR_ZERO, SCALE_FACTOR_ZERO};
            return InsertAndReturn(key, mi);
        }

        // Let's look if we have a specialized evaluation function for this
        // particular material configuration:
        if (key == KPKMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKPK;
            return InsertAndReturn(key, mi);
        } else if (key == KKPMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKKP;
            return InsertAndReturn(key, mi);
        } else if (key == KBNKMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKBNK;
            return InsertAndReturn(key, mi);
        } else if (key == KKBNMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKKBN;
            return InsertAndReturn(key, mi);
        } else if (key == KRKPMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKRKP;
            return InsertAndReturn(key, mi);
        } else if (key == KPKRMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKPKR;
            return InsertAndReturn(key, mi);
        } else if (key == KRKBMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKRKB;
            return InsertAndReturn(key, mi);
        } else if (key == KBKRMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKBKR;
            return InsertAndReturn(key, mi);
        } else if (key == KRKNMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKRKN;
            return InsertAndReturn(key, mi);
        } else if (key == KNKRMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKNKR;
            return InsertAndReturn(key, mi);
        } else if (key == KQKRMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKQKR;
            return InsertAndReturn(key, mi);
        } else if (key == KRKQMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKRKQ;
            return InsertAndReturn(key, mi);
        } else if (key == KBBKNMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKBBKN;
            return InsertAndReturn(key, mi);
        } else if (key == KNKBBMaterialKey) {
            mi.evaluationFunction_ = &EvaluateKNKBB;
            return InsertAndReturn(key, mi);
        } else if (npMaterial[std::to_underlying(Color::BLACK)] == Value(0)
                   && pos.pawn_count(Color::BLACK) == 0
                   && npMaterial[std::to_underlying(Color::WHITE)] >= RookValueEndgame) {
            mi.evaluationFunction_ = &EvaluateKXK;
            return InsertAndReturn(key, mi);
        } else if (npMaterial[std::to_underlying(Color::WHITE)] == Value(0)
                   && pos.pawn_count(Color::WHITE) == 0
                   && npMaterial[std::to_underlying(Color::BLACK)] >= RookValueEndgame) {
            mi.evaluationFunction_ = &EvaluateKKX;
            return InsertAndReturn(key, mi);
        } else if (pos.pawns() == EmptyBoardBB && pos.rooks() == EmptyBoardBB
                   && pos.queens() == EmptyBoardBB) {
            // Minor piece endgame with at least one minor piece per side,
            // and no pawns.
            assert(pos.knights(Color::WHITE) | pos.bishops(Color::WHITE));
            assert(pos.knights(Color::BLACK) | pos.bishops(Color::BLACK));

            if (pos.bishop_count(Color::WHITE) + pos.knight_count(Color::WHITE) <= 2
                && pos.bishop_count(Color::BLACK) + pos.knight_count(Color::BLACK) <= 2) {
                mi.evaluationFunction_ = &EvaluateKmmKm;
                return InsertAndReturn(key, mi);
            }
        }

        // OK, we didn't find any special evaluation function for the current
        // material configuration.  Is there a suitable scaling function?
        //
        // The code below is rather messy, and it could easily get worse later,
        // if we decide to add more special cases.  We face problems when there
        // are several conflicting applicable scaling functions and we need to
        // decide which one to use.

        if (key == KRPKRMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKRPKR;
            return InsertAndReturn(key, mi);
        }
        if (key == KRKRPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKRKRP;
            return InsertAndReturn(key, mi);
        }
        if (key == KRPPKRPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKRPPKRP;
            return InsertAndReturn(key, mi);
        } else if (key == KRPKRPPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKRPKRPP;
            return InsertAndReturn(key, mi);
        }
        if (key == KBPKBMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKBPKB;
            return InsertAndReturn(key, mi);
        }
        if (key == KBKBPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKBKBP;
            return InsertAndReturn(key, mi);
        }
        if (key == KBPKNMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKBPKN;
            return InsertAndReturn(key, mi);
        }
        if (key == KNKBPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKNKBP;
            return InsertAndReturn(key, mi);
        }
        if (key == KNPKMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKNPK;
            return InsertAndReturn(key, mi);
        }
        if (key == KKNPMaterialKey) {
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKKNP;
            return InsertAndReturn(key, mi);
        }

        if (npMaterial[std::to_underlying(Color::WHITE)] == BishopValueMidgame
            && pos.bishop_count(Color::WHITE) == 1 && pos.pawn_count(Color::WHITE) >= 1)
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKBPK;
        if (npMaterial[std::to_underlying(Color::BLACK)] == BishopValueMidgame
            && pos.bishop_count(Color::BLACK) == 1 && pos.pawn_count(Color::BLACK) >= 1)
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKKBP;

        if (pos.pawn_count(Color::WHITE) == 0
            && npMaterial[std::to_underlying(Color::WHITE)] == QueenValueMidgame
            && pos.queen_count(Color::WHITE) == 1 && pos.rook_count(Color::BLACK) == 1
            && pos.pawn_count(Color::BLACK) >= 1)
            mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKQKRP;
        else if (pos.pawn_count(Color::BLACK) == 0
                 && npMaterial[std::to_underlying(Color::BLACK)] == QueenValueMidgame
                 && pos.queen_count(Color::BLACK) == 1 && pos.rook_count(Color::WHITE) == 1
                 && pos.pawn_count(Color::WHITE) >= 1)
            mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKRPKQ;

        if (npMaterial[std::to_underlying(Color::WHITE)]
                + npMaterial[std::to_underlying(Color::BLACK)]
            == Value(0)) {
            if (pos.pawn_count(Color::BLACK) == 0) {
                assert(pos.pawn_count(Color::WHITE) >= 2);
                mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKPsK;
            } else if (pos.pawn_count(Color::WHITE) == 0) {
                assert(pos.pawn_count(Color::BLACK) >= 2);
                mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKKPs;
            } else if (pos.pawn_count(Color::WHITE) == 1 && pos.pawn_count(Color::BLACK) == 1) {
                mi.scalingFunction_[std::to_underlying(Color::WHITE)] = &ScaleKPKPw;
                mi.scalingFunction_[std::to_underlying(Color::BLACK)] = &ScaleKPKPb;
            }
        }

        // Compute the space weight
        if (npMaterial[std::to_underlying(Color::WHITE)]
                + npMaterial[std::to_underlying(Color::BLACK)]
            >= 2 * QueenValueMidgame + 4 * RookValueMidgame + 2 * KnightValueMidgame) {
            int minorPieceCount = pos.knight_count(Color::WHITE) + pos.knight_count(Color::BLACK)
                                  + pos.bishop_count(Color::WHITE) + pos.bishop_count(Color::BLACK);
            mi.spaceWeight_ = minorPieceCount * minorPieceCount;
        }

        // Evaluate the material balance.

        Value egValue{Value(0)};
        Value mgValue{Value(0)};

        for (const auto c : GetAllColorsRange()) {
            // No pawns makes it difficult to win, even with a material advantage:
            const int sign{(c == Color::WHITE) ? 1 : -1};
            if ((pos.pawn_count(c) == 0)
                && (npMaterial[std::to_underlying(c)]
                        - npMaterial[std::to_underlying(opposite_color(c))]
                    <= BishopValueMidgame)) {
                if (npMaterial[std::to_underlying(c)]
                    == npMaterial[std::to_underlying(opposite_color(c))]) {
                    mi.factor_[std::to_underlying(c)] = SCALE_FACTOR_ZERO;
                } else if (npMaterial[std::to_underlying(c)] < RookValueMidgame) {
                    mi.factor_[std::to_underlying(c)] = SCALE_FACTOR_ZERO;
                } else {
                    switch (pos.bishop_count(c)) {
                    case 2:
                        mi.factor_[std::to_underlying(c)] = static_cast<ScaleFactor>(32);
                        break;
                    case 1:
                        mi.factor_[std::to_underlying(c)] = static_cast<ScaleFactor>(12);
                        break;
                    case 0:
                        mi.factor_[std::to_underlying(c)] = static_cast<ScaleFactor>(6);
                        break;
                    }
                }
            }

            // Bishop pair:
            if (pos.bishop_count(c) >= 2) {
                mgValue += sign * BishopPairMidgameBonus;
                egValue += sign * BishopPairEndgameBonus;
            }

            // Knights are stronger when there are many pawns on the board.  The
            // formula is taken from Larry Kaufman's paper "The Evaluation of Material
            // Imbalances in Chess":
            // http://mywebpages.comcast.net/danheisman/Articles/evaluation_of_material_imbalance.htm
            mgValue += sign * Value(pos.knight_count(c) * (pos.pawn_count(c) - 5) * 16);
            egValue += sign * Value(pos.knight_count(c) * (pos.pawn_count(c) - 5) * 16);

            // Redundancy of major pieces, again based on Kaufman's paper:
            if (pos.rook_count(c) >= 1) {
                Value v = Value((pos.rook_count(c) - 1) * 32 + pos.queen_count(c) * 16);
                mgValue -= sign * v;
                egValue -= sign * v;
            }
        }

        mi.mgValue_ = mgValue;
        mi.egValue_ = egValue;

        return InsertAndReturn(key, mi);
    }

protected:
    MaterialInfoTable() = default;

    virtual IMaterialInfo *FindEntry(const materialKey &key) const
    {
        const auto it{entries_.find(key)};
        if (it != entries_.end()) {
            return it->second.get();
        } else {
            return nullptr;
        }
    }

    virtual IMaterialInfo &InsertAndReturn(const materialKey &key, const IMaterialInfo::info &info)
    {
        auto [it, inserted] = entries_.try_emplace(key);
        if (inserted) {
            it->second = MaterialInfoFactory::Create(info);
        }
        return *(it->second);
    }

private:
    static constexpr Value BishopPairMidgameBonus = Value(100);
    static constexpr Value BishopPairEndgameBonus = Value(100);

    static constexpr materialKey KPKMaterialKey{.whitePawnsCount = 1};
    static constexpr materialKey KKPMaterialKey{.blackPawnsCount = 1};
    static constexpr materialKey KBNKMaterialKey{
        .whiteKnightsCount = 1,
        .whiteBishopsCount = 1,
    };
    static constexpr materialKey KKBNMaterialKey{
        .blackKnightsCount = 1,
        .blackBishopsCount = 1,
    };
    static constexpr materialKey KRKPMaterialKey{.whiteRooksCount = 1, .blackPawnsCount = 1};
    static constexpr materialKey KPKRMaterialKey{.whitePawnsCount = 1, .blackRooksCount = 1};
    static constexpr materialKey KRKBMaterialKey{.whiteRooksCount = 1, .blackBishopsCount = 1};
    static constexpr materialKey KBKRMaterialKey{.whiteBishopsCount = 1, .blackRooksCount = 1};
    static constexpr materialKey KRKNMaterialKey{.whiteRooksCount = 1, .blackKnightsCount = 1};
    static constexpr materialKey KNKRMaterialKey{.whiteKnightsCount = 1, .blackRooksCount = 1};
    static constexpr materialKey KQKRMaterialKey{.whiteQueensCount = 1, .blackRooksCount = 1};
    static constexpr materialKey KRKQMaterialKey{.whiteRooksCount = 1, .blackQueensCount = 1};
    static constexpr materialKey KBBKNMaterialKey{.whiteBishopsCount = 2, .blackKnightsCount = 1};
    static constexpr materialKey KNKBBMaterialKey{.whiteKnightsCount = 1, .blackBishopsCount = 2};
    static constexpr materialKey KRPKRMaterialKey{.whitePawnsCount = 1,
                                                  .whiteRooksCount = 1,
                                                  .blackRooksCount = 1};
    static constexpr materialKey KRKRPMaterialKey{.whiteRooksCount = 1,
                                                  .blackPawnsCount = 1,
                                                  .blackRooksCount = 1};
    static constexpr materialKey KRPPKRPMaterialKey{.whitePawnsCount = 2,
                                                    .whiteRooksCount = 1,
                                                    .blackPawnsCount = 1,
                                                    .blackRooksCount = 1};
    static constexpr materialKey KRPKRPPMaterialKey{.whitePawnsCount = 1,
                                                    .whiteRooksCount = 1,
                                                    .blackPawnsCount = 2,
                                                    .blackRooksCount = 1};
    static constexpr materialKey KNNKMaterialKey{.whiteKnightsCount = 2};
    static constexpr materialKey KKNNMaterialKey{.blackKnightsCount = 2};
    static constexpr materialKey KBPKBMaterialKey{.whitePawnsCount = 1,
                                                  .whiteBishopsCount = 1,
                                                  .blackBishopsCount = 1};
    static constexpr materialKey KBKBPMaterialKey{.whiteBishopsCount = 1,
                                                  .blackPawnsCount = 1,
                                                  .blackBishopsCount = 1};
    static constexpr materialKey KBPKNMaterialKey{.whitePawnsCount = 1,
                                                  .whiteBishopsCount = 1,
                                                  .blackKnightsCount = 1};
    static constexpr materialKey KNKBPMaterialKey{.whiteKnightsCount = 1,
                                                  .blackPawnsCount = 1,
                                                  .blackBishopsCount = 1};
    static constexpr materialKey KNPKMaterialKey{.whitePawnsCount = 1, .whiteKnightsCount = 1};
    static constexpr materialKey KKNPMaterialKey{.blackPawnsCount = 1, .blackKnightsCount = 1};
    static constexpr materialKey KPKPMaterialKey{.whitePawnsCount = 1, .blackPawnsCount = 1};

    // materialKeyHash has no collisions but uses 60 bits in current implementation
    //
    // std::unordered_map key is std::size_t (64 bits on x64, 32bits on x32)
    // and therefore will work fine with materialKeyHash only on x64 systems
    //
    // fallback to std::map (safe but slower) when below x64
    std::conditional_t<
        std::numeric_limits<std::size_t>::digits >= 64,
        std::unordered_map<materialKey, std::unique_ptr<IMaterialInfo>, materialKeyHash>,
        std::map<materialKey, std::unique_ptr<IMaterialInfo>>>
        entries_{};

    std::unique_ptr<IEvaluator> evalQuickNonPawnMaterial_{
        EvaluatorFactory::Create(0, EvaluatorFactory::IMPL::G22_QUICK_NON_PAWN_MATERIAL)};

    materialKey GetMaterialKey(const IPosition &pos) const
    {
        return {
            .whitePawnsCount = static_cast<std::uint8_t>(pos.piece_count(Color::WHITE, PAWN)),
            .whiteKnightsCount = static_cast<std::uint8_t>(pos.piece_count(Color::WHITE, KNIGHT)),
            .whiteBishopsCount = static_cast<std::uint8_t>(pos.piece_count(Color::WHITE, BISHOP)),
            .whiteRooksCount = static_cast<std::uint8_t>(pos.piece_count(Color::WHITE, ROOK)),
            .whiteQueensCount = static_cast<std::uint8_t>(pos.piece_count(Color::WHITE, QUEEN)),
            .blackPawnsCount = static_cast<std::uint8_t>(pos.piece_count(Color::BLACK, PAWN)),
            .blackKnightsCount = static_cast<std::uint8_t>(pos.piece_count(Color::BLACK, KNIGHT)),
            .blackBishopsCount = static_cast<std::uint8_t>(pos.piece_count(Color::BLACK, BISHOP)),
            .blackRooksCount = static_cast<std::uint8_t>(pos.piece_count(Color::BLACK, ROOK)),
            .blackQueensCount = static_cast<std::uint8_t>(pos.piece_count(Color::BLACK, QUEEN)),
        };
    }
};

} // namespace Glaurung

#endif // MATERIALINFOTABLE_HPP
