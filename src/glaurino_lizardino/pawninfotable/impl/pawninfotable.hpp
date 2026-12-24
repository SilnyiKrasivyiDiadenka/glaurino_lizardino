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

#ifndef PAWNINFOTABLE_HPP
#define PAWNINFOTABLE_HPP

#include "../../pawninfo/pawninfofactory.h"
#include "../../popcount/popcountfactory.h"
#include "../ipawninfotable.h"
#include <array>
#include <unordered_map>

namespace Glaurung {

class PawnInfoTable : public IPawnInfoTable
{
    friend class PawnInfoTableFactory;

public:
    virtual ~PawnInfoTable() = default;

    void clear() override { entries_.clear(); }

    IPawnInfo &get_pawn_info(const IPosition &pos) override
    {
        assert(pos.is_ok());

        const auto key{GetPawnStructureKey(pos)};

        // If key matches the position's pawn hash key, it means that we
        // have analysed this pawn structure before, and we can simply return the
        // information we found the last time instead of recomputing it:
        const auto existing{FindEntry(key)};
        if (existing != nullptr) {
            return *existing;
        }

        IPawnInfo::info pi{};

        std::array<Value, 2> mgValue{VALUE_DRAW, VALUE_DRAW};
        std::array<Value, 2> egValue{VALUE_DRAW, VALUE_DRAW};

        // Loop through the pawns for both colors:
        for (const auto us : GetAllColorsRange()) {
            const Color them{opposite_color(us)};
            const Bitboard ourPawns{pos.pawns(us)};
            const Bitboard theirPawns{pos.pawns(them)};
            const Bitboard pawns{ourPawns};

            // Initialize pawn storm scores by giving bonuses for open files:
            for (const auto f : GetAllFilesRange()) {
                if (pos.file_is_half_open(us, f)) {
                    pi.ksStormValue[std::to_underlying(us)] += KStormOpenFileBonus[f];
                    pi.qsStormValue[std::to_underlying(us)] += QStormOpenFileBonus[f];
                }
            }

            // Loop through all pawns of the current color and score each pawn:
            for (const auto s : GetAllFlaggedSquares(pawns)) {
                const File f{square_file(s)};
                const Rank r{square_rank(s)};
                bool passed{false};
                bool backward{false};

                assert(pos.piece_on(s) == pawn_of_color(us));

                // The file containing the pawn is not half open:
                pi.halfOpenFiles[std::to_underlying(us)] &= ~(1 << f);

                // Passed, isolated or doubled pawn?
                passed = pos.pawn_is_passed(us, s);
                const bool isolated{pos.pawn_is_isolated(us, s)};
                const bool doubled{pos.pawn_is_doubled(us, s)};

                // We calculate kingside and queenside pawn storm
                // scores for both colors.  These are used when evaluating
                // middle game positions with opposite side castling.
                //
                // Each pawn is given a base score given by a piece square table
                // (KStormTable[] or QStormTable[]).  This score is increased if
                // there are enemy pawns on adjacent files in front of the pawn.
                // This is because we want to be able to open files against the
                // enemy king, and to avoid blocking the pawn structure (e.g. white
                // pawns on h6, g5, black pawns on h7, g6, f7).

                // Kingside pawn storms:
                const Value ksStormValueBonus{[&us, &s, &f, &theirPawns]() {
                    Value result{KStormTable[relative_square(us, s)]};
                    if ((result > 0) && (outpost_mask(us, s) & theirPawns)) {
                        switch (f) {
                        case FILE_F:
                            result += result / 4;
                            break;

                        case FILE_G:
                            result += result / 2 + result / 4;
                            break;

                        case FILE_H:
                            result += result / 2;
                            break;

                        default:
                            break;
                        }
                    }
                    return result;
                }()};
                pi.ksStormValue[std::to_underlying(us)] += ksStormValueBonus;

                // Queenside pawn storms:
                const Value qsStormValueBonus{[&us, &s, &f, &theirPawns]() {
                    Value result{QStormTable[relative_square(us, s)]};
                    if ((result > 0) && (passed_pawn_mask(us, s) & theirPawns)) {
                        switch (f) {
                        case FILE_A:
                            result += result / 2;
                            break;

                        case FILE_B:
                            result += result / 2 + result / 4;
                            break;

                        case FILE_C:
                            result += result / 2;
                            break;

                        default:
                            break;
                        }
                    }
                    return result;
                }()};
                pi.qsStormValue[std::to_underlying(us)] += qsStormValueBonus;

                // Member of a pawn chain?  We could speed up the test a little by
                // introducing an array of masks indexed by color and square for doing
                // the test, but because everything is hashed, it probably won't make
                // any noticable difference.
                const Bitboard chain{
                    (us == Color::WHITE)
                        ? (ourPawns & neighboring_files_bb(f) & (rank_bb(r) | rank_bb(r - 1)))
                        : (ourPawns & neighboring_files_bb(f) & (rank_bb(r) | rank_bb(r + 1)))};

                // Test for backward pawn.

                // If the pawn is isolated, passed, or member of a pawn chain, it cannot
                // be backward:
                if (passed || isolated || chain) {
                    backward = false;
                }
                // If the pawn can capture an enemy pawn, it's not backward:
                else if (pos.pawn_attacks(us, s) & theirPawns) {
                    backward = false;
                }
                // Check for friendly pawns behind on neighboring files:
                else if (ourPawns & in_front_bb(them, r) & neighboring_files_bb(f)) {
                    backward = false;
                } else {
                    // We now know that there is no friendly pawns beside or behind this
                    // pawn on neighboring files.  We now check whether the pawn is
                    // backward by looking in the forward direction on the neighboring
                    // files, and seeing whether we meet a friendly or an enemy pawn first.
                    if (us == Color::WHITE) {
                        Bitboard b{0};
                        for (b = pos.pawn_attacks(us, s); !(b & (ourPawns | theirPawns)); b <<= 8) {
                            ;
                        }
                        backward = (b | (b << 8)) & theirPawns;
                    } else {
                        Bitboard b{0};
                        for (b = pos.pawn_attacks(us, s); !(b & (ourPawns | theirPawns)); b >>= 8) {
                            ;
                        }
                        backward = (b | (b >> 8)) & theirPawns;
                    }
                }

                // Test for candidate passed pawn.
                const bool candidate{
                    !passed && pos.file_is_half_open(them, f)
                    && bitCounter_->count_1s_max_15(
                           neighboring_files_bb(f) & (in_front_bb(them, r) | rank_bb(r)) & ourPawns)
                               - bitCounter_->count_1s_max_15(neighboring_files_bb(f)
                                                              & in_front_bb(us, r) & theirPawns)
                           >= 0};

                // In order to prevent doubled passed pawns from receiving a too big
                // bonus, only the frontmost passed pawn on each file is considered as
                // a true passed pawn.
                if (passed && (ourPawns & squares_in_front_of(us, s))) {
                    // candidate = true;
                    passed = false;
                }

                // Score this pawn:
                Value mv{VALUE_DRAW};
                Value ev{VALUE_DRAW};
                if (isolated) {
                    mv -= IsolatedPawnMidgamePenalty[f];
                    ev -= IsolatedPawnEndgamePenalty[f];
                    if (pos.file_is_half_open(them, f)) {
                        mv -= IsolatedPawnMidgamePenalty[f] / 2;
                        ev -= IsolatedPawnEndgamePenalty[f] / 2;
                    }
                }
                if (doubled) {
                    mv -= DoubledPawnMidgamePenalty[f];
                    ev -= DoubledPawnEndgamePenalty[f];
                }
                if (backward) {
                    mv -= BackwardPawnMidgamePenalty[f];
                    ev -= BackwardPawnEndgamePenalty[f];
                    if (pos.file_is_half_open(them, f)) {
                        mv -= BackwardPawnMidgamePenalty[f] / 2;
                        ev -= BackwardPawnEndgamePenalty[f] / 2;
                    }
                }
                if (chain) {
                    mv += ChainMidgameBonus[f];
                    ev += ChainEndgameBonus[f];
                }
                if (candidate) {
                    mv += CandidateMidgameBonus[pawn_rank(us, s)];
                    ev += CandidateEndgameBonus[pawn_rank(us, s)];
                }

                mgValue[std::to_underlying(us)] += mv;
                egValue[std::to_underlying(us)] += ev;

                // If the pawn is passed, set the square of the pawn in the passedPawns
                // bitboard:
                if (passed) {
                    set_bit(&(pi.passedPawns), s);
                }
            }
        }

        pi.mgValue = mgValue[std::to_underlying(Color::WHITE)]
                     - mgValue[std::to_underlying(Color::BLACK)];
        pi.egValue = egValue[std::to_underlying(Color::WHITE)]
                     - egValue[std::to_underlying(Color::BLACK)];

        return InsertAndReturn(key, pi);
    }

protected:
    struct pawnStructureKey
    {
        Bitboard whitePawns{EmptyBoardBB};
        Bitboard blackPawns{EmptyBoardBB};

        auto operator<=>(const pawnStructureKey &other) const = default;
        bool operator==(const pawnStructureKey &other) const = default;
    };

    struct pawnStructureKeyHash
    {
        std::size_t operator()(const pawnStructureKey &key) const
        {
            if constexpr (sizeof(std::size_t) >= 2 * sizeof(Bitboard)) {
                return (static_cast<std::size_t>(key.whitePawns)
                        << std::numeric_limits<Bitboard>::digits)
                       | static_cast<std::size_t>(key.blackPawns);
            } else if constexpr (sizeof(std::size_t) >= sizeof(Bitboard)) {
                return static_cast<std::size_t>(key.whitePawns)
                       ^ static_cast<std::size_t>(key.blackPawns);
            } else {
                std::size_t result{0};
                auto keyTmp{key};
                while (keyTmp.whitePawns != 0) {
                    result ^= static_cast<std::size_t>(keyTmp.whitePawns);
                    keyTmp.whitePawns >>= std::numeric_limits<std::size_t>::digits;
                }
                while (keyTmp.blackPawns != 0) {
                    result ^= static_cast<std::size_t>(keyTmp.blackPawns);
                    keyTmp.blackPawns >>= std::numeric_limits<std::size_t>::digits;
                }
                return result;
            }
        }
    };

    PawnInfoTable() = default;

    virtual IPawnInfo *FindEntry(const pawnStructureKey &key) const
    {
        const auto it{entries_.find(key)};
        if (it != entries_.end()) {
            return it->second.get();
        } else {
            return nullptr;
        }
    }

    virtual IPawnInfo &InsertAndReturn(const pawnStructureKey &key, const IPawnInfo::info &info)
    {
        auto [it, inserted] = entries_.try_emplace(key);
        if (inserted) {
            it->second = PawnInfoFactory::Create(info);
        }
        return *(it->second);
    }

private:
    // Doubled pawn penalty by file, middle game.
    static constexpr std::array<Value, 8> DoubledPawnMidgamePenalty
        = {Value(20), Value(30), Value(34), Value(34), Value(34), Value(34), Value(30), Value(20)};

    // Doubled pawn penalty by file, endgame.
    static constexpr std::array<Value, 8> DoubledPawnEndgamePenalty
        = {Value(35), Value(40), Value(40), Value(40), Value(40), Value(40), Value(40), Value(35)};

    // Isolated pawn penalty by file, middle game.
    static constexpr std::array<Value, 8> IsolatedPawnMidgamePenalty
        = {Value(20), Value(30), Value(34), Value(34), Value(34), Value(34), Value(30), Value(20)};

    // Isolated pawn penalty by file, endgame.
    static constexpr std::array<Value, 8> IsolatedPawnEndgamePenalty
        = {Value(35), Value(40), Value(40), Value(40), Value(40), Value(40), Value(40), Value(35)};

    // Backward pawn penalty by file, middle game.
    static constexpr std::array<Value, 8> BackwardPawnMidgamePenalty
        = {Value(16), Value(24), Value(27), Value(27), Value(27), Value(27), Value(24), Value(16)};

    // Backward pawn penalty by file, endgame.
    static constexpr std::array<Value, 8> BackwardPawnEndgamePenalty
        = {Value(28), Value(32), Value(32), Value(32), Value(32), Value(32), Value(32), Value(28)};

    // Pawn chain membership bonus by file, middle game.
    static constexpr std::array<Value, 8> ChainMidgameBonus
        = {Value(14), Value(16), Value(17), Value(18), Value(18), Value(17), Value(16), Value(14)};

    // Pawn chain membership bonus by file, endgame.
    static constexpr std::array<Value, 8> ChainEndgameBonus
        = {Value(16), Value(16), Value(16), Value(16), Value(16), Value(16), Value(16), Value(16)};

    // Candidate passed pawn bonus by rank, middle game.
    static constexpr std::array<Value, 8> CandidateMidgameBonus
        = {Value(0), Value(12), Value(12), Value(20), Value(40), Value(90), Value(0), Value(0)};

    // Candidate passed pawn bonus by rank, endgame.
    static constexpr std::array<Value, 8> CandidateEndgameBonus
        = {Value(0), Value(24), Value(24), Value(40), Value(80), Value(180), Value(0), Value(0)};

    // Pawn storm tables for positions with opposite castling:
    static constexpr std::array<Value, 64> QStormTable
        = {0, 0, 0, 0,  0,  0,  0,  0,  -22, -22, -22, -13, -4, 0,  0, 0, -4, -9, -9, -9, -4, 0,
           0, 0, 9, 18, 22, 18, 9,  0,  0,   0,   22,  31,  31, 22, 0, 0, 0,  0,  31, 40, 40, 31,
           0, 0, 0, 0,  31, 40, 40, 31, 0,   0,   0,   0,   0,  0,  0, 0, 0,  0,  0,  0};

    static constexpr std::array<Value, 64> KStormTable
        = {0,   0,   0,  0,  0, 0, 0, 0, 0, 0,  0,  -4, -13, -22, -27, -27, 0,  0,  0, -4, -9, -13,
           -18, -18, 0,  0,  0, 0, 9, 9, 9, 9,  0,  0,  0,   0,   9,   18,  27, 27, 0, 0,  0,  0,
           9,   27,  40, 36, 0, 0, 0, 0, 0, 31, 40, 31, 0,   0,   0,   0,   0,  0,  0, 0};

    // Pawn storm open file bonuses by file:
    static constexpr std::array<Value, 8> KStormOpenFileBonus = {45, 45, 30, 0, 0, 0, 0, 0};

    static constexpr std::array<Value, 8> QStormOpenFileBonus = {0, 0, 0, 0, 0, 30, 45, 30};

    std::unordered_map<pawnStructureKey, std::unique_ptr<IPawnInfo>, pawnStructureKeyHash> entries_{};

    std::unique_ptr<IPopCount> bitCounter_{PopCountFactory::Create()};

    pawnStructureKey GetPawnStructureKey(const IPosition &pos)
    {
        return {.whitePawns = pos.pawns(Color::WHITE), .blackPawns = pos.pawns(Color::BLACK)};
    }
};

} // namespace Glaurung

#endif // PAWNINFO_HPP
