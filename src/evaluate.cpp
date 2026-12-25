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

////
//// Includes
////

#include "evaluate.h"
#include "glaurino_lizardino/gamephase/gamephasefactory.h"
#include "glaurino_lizardino/materialinfotable/materialinfotablefactory.h"
#include "glaurino_lizardino/pawninfotable/pawninfotablefactory.h"
#include "glaurino_lizardino/popbit/popbitfactory.h"
#include "glaurino_lizardino/popcount/popcountfactory.h"
#include "glaurino_lizardino/slidingattacksgen/slidingattacksgenfactory.h"
#include "scale.h"
#include "thread.h"
#include "ucioption.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <vector>

namespace Glaurung {

////
//// Local definitions
////

namespace {

auto bitCounter = PopCountFactory::Create();
auto popBit = PopBitFactory::Create();
std::unique_ptr<ISlidingAttacksGen> slidingAttacks{SlidingAttacksGenFactory::Create()};

std::unique_ptr<IGamePhase> gamePhaseCalc{GamePhaseFactory::Create()};

constexpr std::array<int, 2> Sign{1, -1};

// Evaluation grain size, must be a power of 2.
constexpr std::int32_t GrainSize{4};

// Evaluation weights
std::int32_t WeightMobilityMidgame{0x100};
std::int32_t WeightMobilityEndgame{0x100};
std::int32_t WeightPawnStructureMidgame{0x100};
std::int32_t WeightPawnStructureEndgame{0x100};
std::int32_t WeightPassedPawnsMidgame{0x100};
std::int32_t WeightPassedPawnsEndgame{0x100};
std::array<std::int32_t, 2> WeightKingSafety{0x100, 0x100};
std::int32_t WeightSpace{0};

// Internal evaluation weights.  These are applied on top of the evaluation
// weights read from UCI parameters.  The purpose is to be able to change
// the evaluation weights while keeping the default values of the UCI
// parameters at 100, which looks prettier.
constexpr std::int32_t WeightMobilityMidgameInternal{0x100};
constexpr std::int32_t WeightMobilityEndgameInternal{0x100};
constexpr std::int32_t WeightPawnStructureMidgameInternal{0x100};
constexpr std::int32_t WeightPawnStructureEndgameInternal{0x100};
constexpr std::int32_t WeightPassedPawnsMidgameInternal{0x100};
constexpr std::int32_t WeightPassedPawnsEndgameInternal{0x100};
constexpr std::int32_t WeightKingSafetyInternal{0x110};
constexpr std::int32_t WeightSpaceInternal{0x30};

// Knight mobility bonus in middle game and endgame, indexed by the number
// of attacked squares not occupied by friendly piecess.
constexpr std::array<Value, 9> MidgameKnightMobilityBonus{Value(-30),
                                                          Value(-20),
                                                          Value(-10),
                                                          Value(0),
                                                          Value(10),
                                                          Value(20),
                                                          Value(25),
                                                          Value(30),
                                                          Value(30)};

constexpr std::array<Value, 9> EndgameKnightMobilityBonus{Value(-30),
                                                          Value(-20),
                                                          Value(-10),
                                                          Value(0),
                                                          Value(10),
                                                          Value(20),
                                                          Value(25),
                                                          Value(30),
                                                          Value(30)};

// Bishop mobility bonus in middle game and endgame, indexed by the number
// of attacked squares not occupied by friendly pieces.  X-ray attacks through
// queens are also included.
constexpr std::array<Value, 16> MidgameBishopMobilityBonus{Value(-30),
                                                           Value(-15),
                                                           Value(0),
                                                           Value(15),
                                                           Value(30),
                                                           Value(45),
                                                           Value(58),
                                                           Value(66),
                                                           Value(72),
                                                           Value(76),
                                                           Value(78),
                                                           Value(80),
                                                           Value(81),
                                                           Value(82),
                                                           Value(83),
                                                           Value(83)};

constexpr std::array<Value, 16> EndgameBishopMobilityBonus{Value(-30),
                                                           Value(-15),
                                                           Value(0),
                                                           Value(15),
                                                           Value(30),
                                                           Value(45),
                                                           Value(58),
                                                           Value(66),
                                                           Value(72),
                                                           Value(76),
                                                           Value(78),
                                                           Value(80),
                                                           Value(81),
                                                           Value(82),
                                                           Value(83),
                                                           Value(83)};

// Rook mobility bonus in middle game and endgame, indexed by the number
// of attacked squares not occupied by friendly pieces.  X-ray attacks through
// queens and rooks are also included.
constexpr std::array<Value, 16> MidgameRookMobilityBonus{Value(-18),
                                                         Value(-12),
                                                         Value(-6),
                                                         Value(0),
                                                         Value(6),
                                                         Value(12),
                                                         Value(16),
                                                         Value(21),
                                                         Value(24),
                                                         Value(27),
                                                         Value(28),
                                                         Value(29),
                                                         Value(30),
                                                         Value(31),
                                                         Value(32),
                                                         Value(33)};

constexpr std::array<Value, 16> EndgameRookMobilityBonus{Value(-30),
                                                         Value(-18),
                                                         Value(-6),
                                                         Value(6),
                                                         Value(18),
                                                         Value(30),
                                                         Value(42),
                                                         Value(54),
                                                         Value(66),
                                                         Value(74),
                                                         Value(78),
                                                         Value(80),
                                                         Value(81),
                                                         Value(82),
                                                         Value(83),
                                                         Value(83)};

// Queen mobility bonus in middle game and endgame, indexed by the number
// of attacked squares not occupied by friendly pieces.
constexpr std::array<Value, 32> MidgameQueenMobilityBonus{Value(-10), Value(-8), Value(-6),
                                                          Value(-4),  Value(-2), Value(0),
                                                          Value(2),   Value(4),  Value(6),
                                                          Value(8),   Value(10), Value(12),
                                                          Value(13),  Value(14), Value(15),
                                                          Value(16),  Value(16), Value(16),
                                                          Value(16),  Value(16), Value(16),
                                                          Value(16),  Value(16), Value(16),
                                                          Value(16),  Value(16), Value(16),
                                                          Value(16),  Value(16), Value(16),
                                                          Value(16),  Value(16)};

constexpr std::array<Value, 32> EndgameQueenMobilityBonus{Value(-20), Value(-15), Value(-10),
                                                          Value(-5),  Value(0),   Value(5),
                                                          Value(10),  Value(15),  Value(19),
                                                          Value(23),  Value(27),  Value(29),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30),  Value(30),
                                                          Value(30),  Value(30)};

// Outpost bonuses for knights and bishops, indexed by square (from white's
// point of view).
constexpr std::array<Value, 64>
    KnightOutpostBonus{Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(5), Value(10), Value(10),
                       Value(5),  Value(0),  Value(0),  Value(0),  Value(5), Value(20), Value(30),
                       Value(30), Value(20), Value(5),  Value(0),  Value(0), Value(10), Value(30),
                       Value(40), Value(40), Value(30), Value(10), Value(0), Value(0),  Value(5),
                       Value(20), Value(20), Value(20), Value(20), Value(5), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0)};

constexpr std::array<Value, 64>
    BishopOutpostBonus{Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(5), Value(5),  Value(5),
                       Value(5),  Value(0),  Value(0),  Value(0),  Value(5), Value(10), Value(10),
                       Value(10), Value(10), Value(5),  Value(0),  Value(0), Value(10), Value(20),
                       Value(20), Value(20), Value(20), Value(10), Value(0), Value(0),  Value(5),
                       Value(8),  Value(8),  Value(8),  Value(8),  Value(5), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0),  Value(0),  Value(0),  Value(0),  Value(0), Value(0),  Value(0),
                       Value(0)};

// Bonus for unstoppable passed pawns:
constexpr Value UnstoppablePawnValue{0x500};

// Rooks and queens on the 7th rank:
constexpr Value MidgameRookOn7thBonus{50};
constexpr Value EndgameRookOn7thBonus{100};
constexpr Value MidgameQueenOn7thBonus{25};
constexpr Value EndgameQueenOn7thBonus{50};

// Rooks on open files:
constexpr Value RookOpenFileBonus{40};
constexpr Value RookHalfOpenFileBonus{20};

// Penalty for rooks trapped inside a friendly king which has lost the
// right to castle:
constexpr Value TrappedRookPenalty{180};

// Penalty for a bishop on a7/h7 (a2/h2 for black) which is trapped by
// enemy pawns:
constexpr Value TrappedBishopA7H7Penalty{300};

// Bitboard masks for detecting trapped bishops on a7/h7 (a2/h2 for black):
constexpr std::array<Bitboard, 2> MaskA7H7{((1ULL << SQ_A7) | (1ULL << SQ_H7)),
                                           ((1ULL << SQ_A2) | (1ULL << SQ_H2))};

// Penalty for a bishop on a1/h1 (a8/h8 for black) which is trapped by
// a friendly pawn on b2/g2 (b7/g7 for black).  This can obviously only
// happen in Chess960 games.
constexpr Value TrappedBishopA1H1Penalty{100};

// Bitboard masks for detecting trapped bishops on a1/h1 (a8/h8 for black):
constexpr std::array<Bitboard, 2> MaskA1H1{((1ULL << SQ_A1) | (1ULL << SQ_H1)),
                                           ((1ULL << SQ_A8) | (1ULL << SQ_H8))};

// The SpaceMask[color] contains area of the board which is consdered by
// the space evaluation.  In the middle game, each side is given a bonus
// based on how many squares inside this area are safe and available for
// friendly minor pieces.
constexpr std::array<Bitboard, 2>
    SpaceMask{(1ULL << SQ_C2) | (1ULL << SQ_D2) | (1ULL << SQ_E2) | (1ULL << SQ_F2)
                  | (1ULL << SQ_C3) | (1ULL << SQ_D3) | (1ULL << SQ_E3) | (1ULL << SQ_F3)
                  | (1ULL << SQ_C4) | (1ULL << SQ_D4) | (1ULL << SQ_E4) | (1ULL << SQ_F4),
              (1ULL << SQ_C7) | (1ULL << SQ_D7) | (1ULL << SQ_E7) | (1ULL << SQ_F7)
                  | (1ULL << SQ_C6) | (1ULL << SQ_D6) | (1ULL << SQ_E6) | (1ULL << SQ_F6)
                  | (1ULL << SQ_C5) | (1ULL << SQ_D5) | (1ULL << SQ_E5) | (1ULL << SQ_F5)};

/// King safety constants and variables.  The king safety scores are taken
/// from the array SafetyTable[].  Various little "meta-bonuses" measuring
/// the strength of the attack are added up into an integer, which is used
/// as an index to SafetyTable[].

// Attack weights for each piece type.
constexpr std::int32_t QueenAttackWeight{5};
constexpr std::int32_t RookAttackWeight{3};
constexpr std::int32_t BishopAttackWeight{2};
constexpr std::int32_t KnightAttackWeight{2};

// Bonuses for safe checks for each piece type.
std::int32_t QueenContactCheckBonus{3};
std::int32_t QueenCheckBonus{2};
std::int32_t RookCheckBonus{1};
std::int32_t BishopCheckBonus{1};
std::int32_t KnightCheckBonus{1};
std::int32_t DiscoveredCheckBonus{3};

// Scan for queen contact mates?
constexpr bool QueenContactMates{true};

// Bonus for having a mate threat.
std::int32_t MateThreatBonus{3};

// InitKingDanger[] contains bonuses based on the position of the defending
// king.
constexpr std::array<std::int32_t, 64> InitKingDanger{
    2,  0,  2,  5,  5,  2,  0,  2,  2,  2,  4,  8,  8,  4,  2,  2,  7,  10, 12,
    12, 12, 12, 10, 7,  15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
};

// SafetyTable[] contains the actual king safety scores.  It is initialized
// in init_safety().
std::array<Value, 100> SafetyTable{0};

// Pawn and material hash tables, indexed by the current thread id:
std::unique_ptr<IPawnInfoTable> PawnTable{PawnInfoTableFactory::Create()};

std::vector<std::unique_ptr<IMaterialInfoTable>> MaterialTable{};

// Array which gives the number of nonzero bits in an 8-bit integer:
constexpr std::array<std::uint8_t, 256> BitCount8Bit{[]() {
    std::array<std::uint8_t, 256> result{};
    for (const auto &[index, value] : result | std::views::enumerate) {
        value = std::popcount(static_cast<std::size_t>(index));
    }
    return result;
}()};

// Function prototypes:
void evaluate_knight(const IPosition &p, Square s, Color us, EvalInfo &ei);
void evaluate_bishop(const IPosition &p, Square s, Color us, EvalInfo &ei);
void evaluate_rook(const IPosition &p, Square s, Color us, EvalInfo &ei);
void evaluate_queen(const IPosition &p, Square s, Color us, EvalInfo &ei);
void evaluate_king(const IPosition &p, Square s, Color us, EvalInfo &ei);

void evaluate_passed_pawns(const IPosition &pos, EvalInfo &ei);
void evaluate_trapped_bishop_a7h7(const IPosition &pos, Square s, Color us, EvalInfo &ei);
void evaluate_trapped_bishop_a1h1(const IPosition &pos, Square s, Color us, EvalInfo &ei);
void evaluate_space(const IPosition &pos, Color us, EvalInfo &ei);

Value apply_weight(const Value v, const std::int32_t w);
Value scale_by_game_phase(Value mv,
                          Value ev,
                          IGamePhase::phase ph,
                          const std::array<ScaleFactor, 2> &sf);

std::uint8_t count_1s_8bit(const Bitboard b);

int compute_weight(const std::int32_t uciWeight, const std::int32_t internalWeight);
void init_safety();

} // namespace

////
//// Functions
////

/// evaluate() is the main evaluation function.  It always computes two
/// values, an endgame score and a middle game score, and interpolates
/// between them based on the remaining material.

Value evaluate(const IPosition &pos, EvalInfo &ei, int threadID)
{
    std::array<ScaleFactor, 2> factor = {SCALE_FACTOR_NORMAL, SCALE_FACTOR_NORMAL};
    ei = {};

    assert(pos.is_ok());
    assert(threadID >= 0 && threadID < THREAD_MAX);

    const Color stm{pos.side_to_move()};

    // Initialize by reading the incrementally updated scores included in the
    // position object (material + piece square tables):
    ei.mgValue = evalQuickMg->Evaluate(pos);
    ei.egValue = evalQuickEg->Evaluate(pos);

    // Probe the material hash table:
    ei.mi = &(MaterialTable[threadID]->get_material_info(pos));
    ei.mgValue += ei.mi->mg_value();
    ei.egValue += ei.mi->eg_value();

    factor[std::to_underlying(Color::WHITE)] = ei.mi->scale_factor(pos, Color::WHITE);
    factor[std::to_underlying(Color::BLACK)] = ei.mi->scale_factor(pos, Color::BLACK);

    // If we have a specialized evaluation function for the current material
    // configuration, call it and return:
    if (ei.mi->specialized_eval_exists()) {
        return ei.mi->evaluate(pos);
    }

    const auto phase{gamePhaseCalc->GetGamePhase(pos)};

    // Probe the pawn hash table:
    ei.pi = &(PawnTable->get_pawn_info(pos));
    ei.mgValue += apply_weight(ei.pi->mg_value(), WeightPawnStructureMidgame);
    ei.egValue += apply_weight(ei.pi->eg_value(), WeightPawnStructureEndgame);

    // Initialize king attack bitboards and king attack zones for both sides:
    ei.attackedBy[std::to_underlying(Color::WHITE)][KING] = pos.king_attacks(
        pos.king_square(Color::WHITE));
    ei.attackedBy[std::to_underlying(Color::BLACK)][KING] = pos.king_attacks(
        pos.king_square(Color::BLACK));
    ei.attackZone[std::to_underlying(Color::WHITE)]
        = ei.attackedBy[std::to_underlying(Color::BLACK)][KING]
          | (ei.attackedBy[std::to_underlying(Color::BLACK)][KING] >> 8);
    ei.attackZone[std::to_underlying(Color::BLACK)]
        = ei.attackedBy[std::to_underlying(Color::WHITE)][KING]
          | (ei.attackedBy[std::to_underlying(Color::WHITE)][KING] << 8);

    // Initialize pawn attack bitboards for both sides:
    ei.attackedBy[std::to_underlying(Color::WHITE)][PAWN] = ((pos.pawns(Color::WHITE) << 9)
                                                             & ~FileABB)
                                                            | ((pos.pawns(Color::WHITE) << 7)
                                                               & ~FileHBB);
    ei.attackCount[std::to_underlying(Color::WHITE)]
        += bitCounter->count_1s_max_15(ei.attackedBy[std::to_underlying(Color::WHITE)][PAWN]
                                       & ei.attackedBy[std::to_underlying(Color::BLACK)][KING])
           / 2;
    ei.attackedBy[std::to_underlying(Color::BLACK)][PAWN] = ((pos.pawns(Color::BLACK) >> 7)
                                                             & ~FileABB)
                                                            | ((pos.pawns(Color::BLACK) >> 9)
                                                               & ~FileHBB);
    ei.attackCount[std::to_underlying(Color::BLACK)]
        += bitCounter->count_1s_max_15(ei.attackedBy[std::to_underlying(Color::BLACK)][PAWN]
                                       & ei.attackedBy[std::to_underlying(Color::WHITE)][KING])
           / 2;

    // Evaluate pieces:
    for (const auto c : GetAllColorsRange()) {
        // Knights
        for (const auto i : std::views::iota(0u, pos.knight_count(c))) {
            evaluate_knight(pos, pos.knight_list(c, i), c, ei);
        }

        // Bishops
        for (const auto i : std::views::iota(0u, pos.bishop_count(c))) {
            evaluate_bishop(pos, pos.bishop_list(c, i), c, ei);
        }

        // Rooks
        for (const auto i : std::views::iota(0u, pos.rook_count(c))) {
            evaluate_rook(pos, pos.rook_list(c, i), c, ei);
        }

        // Queens
        for (const auto i : std::views::iota(0u, pos.queen_count(c))) {
            evaluate_queen(pos, pos.queen_list(c, i), c, ei);
        }

        // Some special patterns:
        {
            // Trapped bishops on a7/h7/a2/h2
            const Bitboard b = pos.bishops(c) & MaskA7H7[std::to_underlying(c)];
            std::ranges::for_each(GetAllFlaggedSquares(b), [&pos, &c, &ei](const Square &sq) {
                evaluate_trapped_bishop_a7h7(pos, sq, c, ei);
            });
        }

        // Trapped bishops on a1/h1/a8/h8 in Chess960:
        if (Chess960) {
            const Bitboard b = pos.bishops(c) & MaskA1H1[std::to_underlying(c)];
            std::ranges::for_each(GetAllFlaggedSquares(b), [&pos, &c, &ei](const Square &sq) {
                evaluate_trapped_bishop_a1h1(pos, sq, c, ei);
            });
        }

        ei.attackedBy[std::to_underlying(c)][0] = ei.attackedBy[std::to_underlying(c)][PAWN]
                                                  | ei.attackedBy[std::to_underlying(c)][KNIGHT]
                                                  | ei.attackedBy[std::to_underlying(c)][BISHOP]
                                                  | ei.attackedBy[std::to_underlying(c)][ROOK]
                                                  | ei.attackedBy[std::to_underlying(c)][QUEEN]
                                                  | ei.attackedBy[std::to_underlying(c)][KING];
    }

    // Kings.  Kings are evaluated after all other pieces for both sides,
    // because we need complete attack information for all pieces when computing
    // the king safety evaluation.
    for (const auto c : GetAllColorsRange()) {
        evaluate_king(pos, pos.king_square(c), c, ei);
    }

    // Evaluate passed pawns.  We evaluate passed pawns for both sides at once,
    // because we need to know which side promotes first in positions where
    // both sides have an unstoppable passed pawn.
    if (ei.pi->passed_pawns())
        evaluate_passed_pawns(pos, ei);

    // Middle-game specific evaluation terms
    if (phase > IGamePhase::PHASE_ENDGAME) {
        // Pawn storms in positions with opposite castling.
        if (square_file(pos.king_square(Color::WHITE)) >= FILE_E
            && square_file(pos.king_square(Color::BLACK)) <= FILE_D)
            ei.mgValue += ei.pi->queenside_storm_value(Color::WHITE)
                          - ei.pi->kingside_storm_value(Color::BLACK);
        else if (square_file(pos.king_square(Color::WHITE)) <= FILE_D
                 && square_file(pos.king_square(Color::BLACK)) >= FILE_E)
            ei.mgValue += ei.pi->kingside_storm_value(Color::WHITE)
                          - ei.pi->queenside_storm_value(Color::BLACK);

        // Evaluate space for both sides.
        if (ei.mi->space_weight() > 0) {
            evaluate_space(pos, Color::WHITE, ei);
            evaluate_space(pos, Color::BLACK, ei);
        }
    }

    // Mobility
    ei.mgValue += apply_weight(ei.mgMobility, WeightMobilityMidgame);
    ei.egValue += apply_weight(ei.egMobility, WeightMobilityEndgame);

    // If we don't already have an unusual scale factor, check for opposite
    // colored bishop endgames, and use a lower scale for those:
    if (phase < IGamePhase::PHASE_MIDGAME && pos.opposite_colored_bishops()
        && ((factor[std::to_underlying(Color::WHITE)] == SCALE_FACTOR_NORMAL
             && ei.egValue > Value(0))
            || (factor[std::to_underlying(Color::BLACK)] == SCALE_FACTOR_NORMAL
                && ei.egValue < Value(0)))) {
        if (evalQuickNonPawnMaterial->EvaluateFromColorPerspective(pos, Color::WHITE)
                + evalQuickNonPawnMaterial->EvaluateFromColorPerspective(pos, Color::BLACK)
            == 2 * BishopValueMidgame) {
            // Only the two bishops
            if (pos.pawn_count(Color::WHITE) + pos.pawn_count(Color::BLACK) == 1) {
                // KBP vs KB with only a single pawn; almost certainly a draw.
                if (factor[std::to_underlying(Color::WHITE)] == SCALE_FACTOR_NORMAL)
                    factor[std::to_underlying(Color::WHITE)] = ScaleFactor(8);
                if (factor[std::to_underlying(Color::BLACK)] == SCALE_FACTOR_NORMAL)
                    factor[std::to_underlying(Color::BLACK)] = ScaleFactor(8);
            } else {
                // At least two pawns
                if (factor[std::to_underlying(Color::WHITE)] == SCALE_FACTOR_NORMAL)
                    factor[std::to_underlying(Color::WHITE)] = ScaleFactor(32);
                if (factor[std::to_underlying(Color::BLACK)] == SCALE_FACTOR_NORMAL)
                    factor[std::to_underlying(Color::BLACK)] = ScaleFactor(32);
            }
        } else {
            // Endgame with opposite-colored bishops, but also other pieces.
            // Still a bit drawish, but not as drawish as with only the two
            // bishops.
            if (factor[std::to_underlying(Color::WHITE)] == SCALE_FACTOR_NORMAL) {
                factor[std::to_underlying(Color::WHITE)] = static_cast<ScaleFactor>(50);
            }
            if (factor[std::to_underlying(Color::BLACK)] == SCALE_FACTOR_NORMAL) {
                factor[std::to_underlying(Color::BLACK)] = static_cast<ScaleFactor>(50);
            }
        }
    }

    // Interpolate between the middle game and the endgame score, and
    // return:
    Value value = scale_by_game_phase(ei.mgValue, ei.egValue, phase, factor);

    if (!ei.mateThreat[std::to_underlying(stm)]->IsNone()) {
        return 8 * QueenValueMidgame - Sign[std::to_underlying(stm)] * value;
    } else {
        return Sign[std::to_underlying(stm)] * value;
    }
}

/// quick_evaluate() does a very approximate evaluation of the current position.
/// It currently considers only material and piece square table scores.  Perhaps
/// we should add scores from the pawn and material hash tables?

Value quick_evaluate(const IPosition &pos)
{
    Color stm;
    Value mgValue, egValue;
    constexpr std::array<ScaleFactor, 2> factor = {SCALE_FACTOR_NORMAL, SCALE_FACTOR_NORMAL};

    assert(pos.is_ok());

    stm = pos.side_to_move();

    mgValue = evalQuickMg->Evaluate(pos);
    egValue = evalQuickEg->Evaluate(pos);
    const auto phase{gamePhaseCalc->GetGamePhase(pos)};

    Value value = scale_by_game_phase(mgValue, egValue, phase, factor);

    return Sign[std::to_underlying(stm)] * value;
}

/// init_eval() initializes various tables used by the evaluation function.

void init_eval(int threads)
{
    assert(threads <= THREAD_MAX);

    if (MaterialTable.size() > threads) {
        MaterialTable.resize(threads);
    }
    while (MaterialTable.size() < threads) {
        MaterialTable.push_back(MaterialInfoTableFactory::Create());
    }
}

/// read_weights() reads evaluation weights from the corresponding UCI
/// parameters.

void read_weights(Color sideToMove)
{
    WeightMobilityMidgame = compute_weight(get_option_value_int("Mobility (Middle Game)"),
                                           WeightMobilityMidgameInternal);
    WeightMobilityEndgame = compute_weight(get_option_value_int("Mobility (Endgame)"),
                                           WeightMobilityEndgameInternal);
    WeightPawnStructureMidgame = compute_weight(get_option_value_int(
                                                    "Pawn Structure (Middle Game)"),
                                                WeightPawnStructureMidgameInternal);
    WeightPawnStructureEndgame = compute_weight(get_option_value_int("Pawn Structure (Endgame)"),
                                                WeightPawnStructureEndgameInternal);
    WeightPassedPawnsMidgame = compute_weight(get_option_value_int("Passed Pawns (Middle Game)"),
                                              WeightPassedPawnsMidgameInternal);
    WeightPassedPawnsEndgame = compute_weight(get_option_value_int("Passed Pawns (Endgame)"),
                                              WeightPassedPawnsEndgameInternal);
    WeightKingSafety[std::to_underlying(sideToMove)] = compute_weight(get_option_value_int(
                                                                          "Cowardice"),
                                                                      WeightKingSafetyInternal);
    WeightKingSafety[std::to_underlying(opposite_color(sideToMove))]
        = compute_weight(get_option_value_int("Aggressiveness"), WeightKingSafetyInternal);
    WeightSpace = compute_weight(get_option_value_int("Space"), WeightSpaceInternal);

    init_safety();
}

namespace {

// evaluate_knight() assigns bonuses and penalties to a knight of a given
// color on a given square.

void evaluate_knight(const IPosition &p, Square s, Color us, EvalInfo &ei)
{
    Color them = opposite_color(us);
    Bitboard b = p.knight_attacks(s);
    ei.attackedBy[std::to_underlying(us)][KNIGHT] |= b;

    // King attack
    if (b & ei.attackZone[std::to_underlying(us)]) {
        ei.attackCount[std::to_underlying(us)]++;
        ei.attackWeight[std::to_underlying(us)] += KnightAttackWeight;
        Bitboard bb = (b & ei.attackedBy[std::to_underlying(them)][KING]);
        if (bb)
            ei.attacked[std::to_underlying(us)] += bitCounter->count_1s_max_15(bb);
    }

    // Mobility
    int mob = bitCounter->count_1s_max_15(b & ~p.pieces_of_color(us));
    ei.mgMobility += Sign[std::to_underlying(us)] * MidgameKnightMobilityBonus[mob];
    ei.egMobility += Sign[std::to_underlying(us)] * EndgameKnightMobilityBonus[mob];

    // Knight outposts:
    if (p.square_is_weak(s, them)) {
        Value v, bonus;

        // Initial bonus based on square:
        v = bonus = KnightOutpostBonus[relative_square(us, s)];

        // Increase bonus if supported by pawn, especially if the opponent has
        // no minor piece which can exchange the outpost piece:
        if (v && p.pawn_attacks(them, s) & p.pawns(us)) {
            bonus += v / 2;
            if (p.knight_count(them) == 0
                && (SquaresByColorBB[std::to_underlying(square_color(s))] & p.bishops(them))
                       == EmptyBoardBB) {
                bonus += v;
            }
        }

        ei.mgValue += Sign[std::to_underlying(us)] * bonus;
        ei.egValue += Sign[std::to_underlying(us)] * bonus;
    }
}

// evaluate_bishop() assigns bonuses and penalties to a bishop of a given
// color on a given square.

void evaluate_bishop(const IPosition &p, Square s, Color us, EvalInfo &ei)
{
    Color them = opposite_color(us);
    Bitboard b = slidingAttacks->bishop_attacks_bb(s, p.occupied_squares() & ~p.queens(us));

    ei.attackedBy[std::to_underlying(us)][BISHOP] |= b;

    // King attack
    if (b & ei.attackZone[std::to_underlying(us)]) {
        ei.attackCount[std::to_underlying(us)]++;
        ei.attackWeight[std::to_underlying(us)] += BishopAttackWeight;
        Bitboard bb = (b & ei.attackedBy[std::to_underlying(them)][KING]);
        if (bb)
            ei.attacked[std::to_underlying(us)] += bitCounter->count_1s_max_15(bb);
    }

    // Mobility:
    int mob = bitCounter->count_1s_max_15(b & ~p.pieces_of_color(us));
    ei.mgMobility += Sign[std::to_underlying(us)] * MidgameBishopMobilityBonus[mob];
    ei.egMobility += Sign[std::to_underlying(us)] * EndgameBishopMobilityBonus[mob];

    // Bishop outposts:
    if (p.square_is_weak(s, them)) {
        // Initial bonus based on square:
        const Value v{BishopOutpostBonus[relative_square(us, s)]};

        Value bonus{v};

        // Increase bonus if supported by pawn, especially if the opponent has
        // no minor piece which can exchange the outpost piece:
        if (v && p.pawn_attacks(them, s) & p.pawns(us)) {
            bonus += v / 2;
            if (p.knight_count(them) == 0
                && (SquaresByColorBB[std::to_underlying(square_color(s))] & p.bishops(them))
                       == EmptyBoardBB) {
                bonus += v;
            }
        }

        ei.mgValue += Sign[std::to_underlying(us)] * bonus;
        ei.egValue += Sign[std::to_underlying(us)] * bonus;
    }
}

// evaluate_rook() assigns bonuses and penalties to a rook of a given
// color on a given square.

void evaluate_rook(const IPosition &p, Square s, Color us, EvalInfo &ei)
{
    Color them = opposite_color(us);

    // Open and half-open files:
    File f = square_file(s);
    if (ei.pi->file_is_half_open(us, f)) {
        if (ei.pi->file_is_half_open(them, f)) {
            ei.mgValue += Sign[std::to_underlying(us)] * RookOpenFileBonus;
            ei.egValue += Sign[std::to_underlying(us)] * RookOpenFileBonus;
        } else {
            ei.mgValue += Sign[std::to_underlying(us)] * RookHalfOpenFileBonus;
            ei.egValue += Sign[std::to_underlying(us)] * RookHalfOpenFileBonus;
        }
    }

    // Rook on 7th rank:
    if (pawn_rank(us, s) == RANK_7 && pawn_rank(us, p.king_square(them)) == RANK_8) {
        ei.mgValue += Sign[std::to_underlying(us)] * MidgameRookOn7thBonus;
        ei.egValue += Sign[std::to_underlying(us)] * EndgameRookOn7thBonus;
    }

    Bitboard b = slidingAttacks->rook_attacks_bb(s, p.occupied_squares() & ~p.rooks_and_queens(us));
    ei.attackedBy[std::to_underlying(us)][ROOK] |= b;

    // King attack
    if (b & ei.attackZone[std::to_underlying(us)]) {
        ei.attackCount[std::to_underlying(us)]++;
        ei.attackWeight[std::to_underlying(us)] += RookAttackWeight;
        Bitboard bb = (b & ei.attackedBy[std::to_underlying(them)][KING]);
        if (bb)
            ei.attacked[std::to_underlying(us)] += bitCounter->count_1s_max_15(bb);
    }

    // Mobility
    int mob = bitCounter->count_1s_max_15(b & ~p.pieces_of_color(us));
    ei.mgMobility += Sign[std::to_underlying(us)] * MidgameRookMobilityBonus[mob];
    ei.egMobility += Sign[std::to_underlying(us)] * EndgameRookMobilityBonus[mob];

    // Penalize rooks which are trapped inside a king which has lost the
    // right to castle:
    if (mob <= 6 && !ei.pi->file_is_half_open(us, f)) {
        Square ksq = p.king_square(us);
        if (square_file(ksq) >= FILE_E && square_file(s) > square_file(ksq)
            && (pawn_rank(us, ksq) == RANK_1 || square_rank(ksq) == square_rank(s))) {
            // Is there a half-open file between the king and the edge of the
            // board?
            if (!(ei.pi->has_open_file_to_right(us, square_file(ksq)))) {
                ei.mgValue -= p.can_castle(us)
                                  ? Sign[std::to_underlying(us)]
                                        * ((TrappedRookPenalty - mob * 16) / 2)
                                  : Sign[std::to_underlying(us)] * (TrappedRookPenalty - mob * 16);
            }
        } else if (square_file(ksq) <= FILE_D && square_file(s) < square_file(ksq)
                   && (pawn_rank(us, ksq) == RANK_1 || square_rank(ksq) == square_rank(s))) {
            // Is there a half-open file between the king and the edge of the
            // board?
            if (!(ei.pi->has_open_file_to_left(us, square_file(ksq)))) {
                ei.mgValue -= p.can_castle(us)
                                  ? Sign[std::to_underlying(us)]
                                        * ((TrappedRookPenalty - mob * 16) / 2)
                                  : Sign[std::to_underlying(us)] * (TrappedRookPenalty - mob * 16);
            }
        }
    }
}

// evaluate_queen() assigns bonuses and penalties to a queen of a given
// color on a given square.

void evaluate_queen(const IPosition &p, Square s, Color us, EvalInfo &ei)
{
    Color them = opposite_color(us);

    // Queen on 7th rank:
    if (pawn_rank(us, s) == RANK_7 && pawn_rank(us, p.king_square(them)) == RANK_8) {
        ei.mgValue += Sign[std::to_underlying(us)] * MidgameQueenOn7thBonus;
        ei.egValue += Sign[std::to_underlying(us)] * EndgameQueenOn7thBonus;
    }

    Bitboard b = p.queen_attacks(s);
    ei.attackedBy[std::to_underlying(us)][QUEEN] |= b;

    // King attack
    if (b & ei.attackZone[std::to_underlying(us)]) {
        ei.attackCount[std::to_underlying(us)]++;
        ei.attackWeight[std::to_underlying(us)] += QueenAttackWeight;
        Bitboard bb = (b & ei.attackedBy[std::to_underlying(them)][KING]);
        if (bb)
            ei.attacked[std::to_underlying(us)] += bitCounter->count_1s_max_15(bb);
    }

    // Mobility
    int mob = bitCounter->count_1s(b & ~p.pieces_of_color(us));
    ei.mgMobility += Sign[std::to_underlying(us)] * MidgameQueenMobilityBonus[mob];
    ei.egMobility += Sign[std::to_underlying(us)] * EndgameQueenMobilityBonus[mob];
}

// evaluate_king() assigns bonuses and penalties to a king of a given
// color on a given square.

void evaluate_king(const IPosition &p, Square s, Color us, EvalInfo &ei)
{
    int shelter = 0, sign = Sign[std::to_underlying(us)];

    // King shelter.
    if (pawn_rank(us, s) <= RANK_4) {
        Bitboard pawns = p.pawns(us) & this_and_neighboring_files_bb(s);
        Rank r = square_rank(s);
        for (int i = 0; i < 3; i++)
            shelter += count_1s_8bit(pawns >> ((r + (i + 1) * sign) * 8)) * (64 >> i);
        ei.mgValue += sign * Value(shelter);
    }

    // King safety.  This is quite complicated, and is almost certainly far
    // from optimally tuned.
    Color them = opposite_color(us);
    if (p.queen_count(them) >= 1 && ei.attackCount[std::to_underlying(them)] >= 2
        && evalQuickNonPawnMaterial->EvaluateFromColorPerspective(p, them)
               >= QueenValueMidgame + RookValueMidgame
        && ei.attacked[std::to_underlying(them)]) {
        // Is it the attackers turn to move?
        bool sente = (them == p.side_to_move());

        // Find the attacked squares around the king which has no defenders
        // apart from the king itself:
        Bitboard undefended = ei.attacked_by(them) & ~ei.attacked_by(us, PAWN)
                              & ~ei.attacked_by(us, KNIGHT) & ~ei.attacked_by(us, BISHOP)
                              & ~ei.attacked_by(us, ROOK) & ~ei.attacked_by(us, QUEEN)
                              & ei.attacked_by(us, KING);
        Bitboard occ = p.occupied_squares();

        // Initialize the 'attackUnits' variable, which is used later on as an
        // index to the SafetyTable[] array.  The initial value is based on the
        // number and types of the attacking pieces, the number of attacked and
        // undefended squares around the king, the square of the king, and the
        // quality of the pawn shelter.
        std::int32_t attackUnits = std::min((std::int32_t{ei.attackCount[std::to_underlying(them)]}
                                             * ei.attackWeight[std::to_underlying(them)])
                                                / 2,
                                            25)
                                   + (ei.attacked[std::to_underlying(them)]
                                      + bitCounter->count_1s_max_15(undefended))
                                         * 3
                                   + InitKingDanger[relative_square(us, s)] - (shelter >> 5);

        // Analyse safe queen contact checks:
        {
            Bitboard b{undefended & ei.attacked_by(them, QUEEN) & ~p.pieces_of_color(them)};
            if (b) {
                Bitboard attackedByOthers = ei.attacked_by(them, PAWN)
                                            | ei.attacked_by(them, KNIGHT)
                                            | ei.attacked_by(them, BISHOP)
                                            | ei.attacked_by(them, ROOK);
                b &= attackedByOthers;
                if (b) {
                    // The bitboard b now contains the squares available for safe queen
                    // contact checks.
                    const auto count{bitCounter->count_1s_max_15(b)};
                    attackUnits += QueenContactCheckBonus * count * (sente ? 2 : 1);

                    // Is there a mate threat?
                    if (QueenContactMates && !p.is_check()) {
                        const Bitboard escapeSquares{p.king_attacks(s) & ~p.pieces_of_color(us)
                                                     & ~attackedByOthers};
                        while (b) {
                            Square from, to = popBit->pop_1st_bit(b);
                            if (!(escapeSquares
                                  & (~(slidingAttacks->queen_attacks_bb(to,
                                                                        occ & clear_mask_bb(s)))))) {
                                // We have a mate, unless the queen is pinned or there
                                // is an X-ray attack through the queen.
                                for (int i = 0; i < p.queen_count(them); i++) {
                                    from = p.queen_list(them, i);
                                    if (bit_is_set(p.queen_attacks(from), to)
                                        && !bit_is_set(p.pinned_pieces(them), from)
                                        && !(slidingAttacks
                                                 ->rook_attacks_bb(to, occ & clear_mask_bb(from))
                                             & p.rooks_and_queens(us))
                                        && !(slidingAttacks
                                                 ->rook_attacks_bb(to, occ & clear_mask_bb(from))
                                             & p.rooks_and_queens(us)))
                                        ei.mateThreat[std::to_underlying(them)]
                                            = MoveFactory::Create(from, to);
                                }
                            }
                        }
                    }
                }
            }
        }

        // Analyse safe distance checks:
        if (QueenCheckBonus > 0 || RookCheckBonus > 0) {
            const Bitboard b{p.rook_attacks(s) & ~p.pieces_of_color(them) & ~ei.attacked_by(us)};

            // Queen checks
            {
                const Bitboard b2{b & ei.attacked_by(them, QUEEN)};
                if (b2) {
                    attackUnits += QueenCheckBonus * bitCounter->count_1s_max_15(b2);
                }
            }

            // Rook checks
            {
                const Bitboard b2{b & ei.attacked_by(them, ROOK)};
                if (b2) {
                    attackUnits += RookCheckBonus * bitCounter->count_1s_max_15(b2);
                }
            }
        }
        if (QueenCheckBonus > 0 || BishopCheckBonus > 0) {
            const Bitboard b{p.bishop_attacks(s) & ~p.pieces_of_color(them) & ~ei.attacked_by(us)};

            // Queen checks
            {
                const Bitboard b2{b & ei.attacked_by(them, QUEEN)};
                if (b2) {
                    attackUnits += QueenCheckBonus * bitCounter->count_1s_max_15(b2);
                }
            }

            // Bishop checks
            {
                const Bitboard b2{b & ei.attacked_by(them, BISHOP)};
                if (b2) {
                    attackUnits += BishopCheckBonus * bitCounter->count_1s_max_15(b2);
                }
            }
        }
        if (KnightCheckBonus > 0) {
            const Bitboard b{p.knight_attacks(s) & ~p.pieces_of_color(them) & ~ei.attacked_by(us)};
            // Knight checks
            const Bitboard b2{b & ei.attacked_by(them, KNIGHT)};
            if (b2) {
                attackUnits += KnightCheckBonus * bitCounter->count_1s_max_15(b2);
            }
        }

        // Analyse discovered checks (only for non-pawns right now, consider
        // adding pawns later).
        if (DiscoveredCheckBonus) {
            const Bitboard b{p.discovered_check_candidates(them) & ~p.pawns()};
            if (b) {
                attackUnits += DiscoveredCheckBonus * bitCounter->count_1s_max_15(b)
                               * (sente ? 2 : 1);
            }
        }

        // Has a mate threat been found?  We don't do anything here if the
        // side with the mating move is the side to move, because in that
        // case the mating side will get a huge bonus at the end of the main
        // evaluation function instead.
        if (!ei.mateThreat[std::to_underlying(them)]->IsNone()) {
            attackUnits += MateThreatBonus;
        }

        // Ensure that attackUnits is between 0 and 99, in order to avoid array
        // out of bounds errors:
        if (attackUnits < 0)
            attackUnits = 0;
        if (attackUnits >= 100)
            attackUnits = 99;

        // Finally, extract the king safety score from the SafetyTable[] array.
        // Add the score to the evaluation, and also to ei.futilityMargin.  The
        // reason for adding the king safety score to the futility margin is
        // that the king safety scores can sometimes be very big, and that
        // capturing a single attacking piece can therefore result in a score
        // change far bigger than the value of the captured piece.
        Value v = apply_weight(SafetyTable[attackUnits], WeightKingSafety[std::to_underlying(us)]);
        ei.mgValue -= sign * v;
        if (us == p.side_to_move())
            ei.futilityMargin += v;
    }
}

// evaluate_passed_pawns() evaluates the passed pawns for both sides.

void evaluate_passed_pawns(const IPosition &pos, EvalInfo &ei)
{
    std::array<bool, 2> hasUnstoppable{false, false};
    std::array<std::int32_t, 2> movesToGo{100, 100};

    for (const auto us : GetAllColorsRange()) {
        const Color them{opposite_color(us)};
        const Square ourKingSq{pos.king_square(us)};
        const Square theirKingSq{pos.king_square(them)};

        const Bitboard b{ei.pi->passed_pawns() & pos.pawns(us)};

        for (const auto &s : GetAllFlaggedSquares(b)) {
            assert(pos.piece_on(s) == pawn_of_color(us));
            assert(pos.pawn_is_passed(us, s));

            int r = int(pawn_rank(us, s) - RANK_2);
            int tr = std::max(0, r * (r - 1));
            Square blockSq = s + pawn_push(us);

            // Base bonus based on rank:
            Value mbonus = Value(20 * tr);
            Value ebonus = Value(10 + r * r * 10);

            // Adjust bonus based on king proximity:
            ebonus -= Value(square_distance(ourKingSq, blockSq) * 3 * tr);
            if (IsSquareWithDeltaValid(blockSq, pawn_push(us))) {
                ebonus -= Value(square_distance(ourKingSq, blockSq + pawn_push(us)) * 1 * tr);
            }
            ebonus += Value(square_distance(theirKingSq, blockSq) * 6 * tr);

            // If the pawn is free to advance, increase bonus:
            if (pos.square_is_empty(blockSq)) {
                const Bitboard b2 = squares_in_front_of(us, s);
                Bitboard b3 = b2 & ei.attacked_by(them);
                const Bitboard b4 = b2 & ei.attacked_by(us);

                // If there is an enemy rook or queen attacking the pawn from behind,
                // add all X-ray attacks by the rook or queen:
                if (bit_is_set(ei.attacked_by(them, ROOK) | ei.attacked_by(them, QUEEN), s)
                    && squares_behind(us, s) & pos.rooks_and_queens(them)) {
                    b3 = b2;
                }

                if ((b2 & pos.pieces_of_color(them)) == EmptyBoardBB) {
                    // There are no enemy pieces in the pawn's path!  Are any of the
                    // squares in the pawn's path attacked by the enemy?
                    if (b3 == EmptyBoardBB) {
                        // No enemy attacks, huge bonus!
                        ebonus += Value(tr * ((b2 == b4) ? 17 : 15));
                    } else {
                        // OK, there are enemy attacks.  Are those squares which are
                        // attacked by the enemy also attacked by us?  If yes, big bonus
                        // (but smaller than when there are no enemy attacks), if no,
                        // somewhat smaller bonus.
                        ebonus += Value(tr * (((b3 & b4) == b3) ? 13 : 8));
                    }
                } else {
                    // There are some enemy pieces in the pawn's path.  While this is
                    // sad, we still assign a moderate bonus if all squares in the path
                    // which are either occupied by or attacked by enemy pieces are
                    // also attacked by us.
                    if (((b3 | (b2 & pos.pieces_of_color(them))) & ~b4) == EmptyBoardBB) {
                        ebonus += Value(tr * 6);
                    }
                }
                // At last, add a small bonus when there are no *friendly* pieces
                // in the pawn's path:
                if ((b2 & pos.pieces_of_color(us)) == EmptyBoardBB) {
                    ebonus += Value(tr);
                }
            }

            // If the pawn is supported by a friendly pawn, increase bonus.
            const Bitboard b2 = pos.pawns(us) & neighboring_files_bb(s);
            if (b2 & rank_bb(s)) {
                ebonus += Value(r * 20);
            } else if (pos.pawn_attacks(them, s) & b2) {
                ebonus += Value(r * 12);
            }

            // If the other side has only a king, check whether the pawn is
            // unstoppable:
            if (evalQuickNonPawnMaterial->EvaluateFromColorPerspective(pos, them) == Value(0)) {
                const Square qsq{relative_square(us, make_square(square_file(s), RANK_8))};
                auto d = square_distance(s, qsq) - square_distance(theirKingSq, qsq)
                         + ((us == pos.side_to_move()) ? 0 : 1);

                if (d < 0) {
                    int mtg = RANK_8 - pawn_rank(us, s);
                    int blockerCount = bitCounter->count_1s_max_15(squares_in_front_of(us, s)
                                                                   & pos.occupied_squares());
                    mtg += blockerCount;
                    d += blockerCount;
                    if (d < 0) {
                        hasUnstoppable[std::to_underlying(us)] = true;
                        movesToGo[std::to_underlying(us)]
                            = std::min(movesToGo[std::to_underlying(us)], mtg);
                    }
                }
            }
            // Rook pawns are a special case:  They are sometimes worse, and
            // sometimes better than other passed pawns.  It is difficult to find
            // good rules for determining whether they are good or bad.  For now,
            // we try the following:  Increase the value for rook pawns if the
            // other side has no pieces apart from a knight, and decrease the
            // value if the other side has a rook or queen.
            if ((square_file(s) == FILE_A) || (square_file(s) == FILE_H)) {
                if ((evalQuickNonPawnMaterial->EvaluateFromColorPerspective(pos, them)
                     == KnightValueMidgame)
                    && (pos.knight_count(them) == 1)) {
                    ebonus += ebonus / 4;
                } else if (pos.rooks_and_queens(them)) {
                    ebonus -= ebonus / 4;
                }
            }

            // Add the scores for this pawn to the middle game and endgame eval.
            ei.mgValue += apply_weight(Sign[std::to_underlying(us)] * mbonus,
                                       WeightPassedPawnsMidgame);
            ei.egValue += apply_weight(Sign[std::to_underlying(us)] * ebonus,
                                       WeightPassedPawnsEndgame);
        }
    }

    // Does either side have an unstoppable passed pawn?
    if (hasUnstoppable[std::to_underlying(Color::WHITE)]
        && !hasUnstoppable[std::to_underlying(Color::BLACK)]) {
        ei.egValue += UnstoppablePawnValue
                      - Value(0x40 * movesToGo[std::to_underlying(Color::WHITE)]);
    } else if (hasUnstoppable[std::to_underlying(Color::BLACK)]
               && !hasUnstoppable[std::to_underlying(Color::WHITE)]) {
        ei.egValue -= UnstoppablePawnValue
                      - Value(0x40 * movesToGo[std::to_underlying(Color::BLACK)]);
    } else if (hasUnstoppable[std::to_underlying(Color::BLACK)]
               && hasUnstoppable[std::to_underlying(Color::WHITE)]) {
        // Both sides have unstoppable pawns!  Try to find out who queens
        // first.  We begin by transforming 'movesToGo' to the number of
        // plies until the pawn queens for both sides:
        movesToGo[std::to_underlying(Color::WHITE)] *= 2;
        movesToGo[std::to_underlying(Color::BLACK)] *= 2;
        movesToGo[std::to_underlying(pos.side_to_move())]--;

        // If one side queens at least three plies before the other, that
        // side wins:
        if (movesToGo[std::to_underlying(Color::WHITE)]
            <= movesToGo[std::to_underlying(Color::BLACK)] - 3) {
            ei.egValue += UnstoppablePawnValue
                          - Value(0x40 * (movesToGo[std::to_underlying(Color::WHITE)] / 2));
        } else if (movesToGo[std::to_underlying(Color::BLACK)]
                   <= movesToGo[std::to_underlying(Color::WHITE)] - 3) {
            ei.egValue -= UnstoppablePawnValue
                          - Value(0x40 * (movesToGo[std::to_underlying(Color::BLACK)] / 2));
        }

        // We could also add some rules about the situation when one side
        // queens exactly one ply before the other:  Does the first queen
        // check the opponent's king, or attack the opponent's queening square?
        // This is slightly tricky to get right, because it is possible that
        // the opponent's king has moved somewhere before the first pawn queens.
    }
}

// evaluate_trapped_bishop_a7h7() determines whether a bishop on a7/h7
// (a2/h2 for black) is trapped by enemy pawns, and assigns a penalty
// if it is.

void evaluate_trapped_bishop_a7h7(const IPosition &pos, Square s, Color us, EvalInfo &ei)
{
    const Piece pawn = pawn_of_color(opposite_color(us));

    assert(square_is_ok(s));
    assert(pos.piece_on(s) == bishop_of_color(us));

    const Square b6{(square_file(s) == FILE_A) ? relative_square(us, SQ_B6)
                                               : relative_square(us, SQ_G6)};

    const Square b8{(square_file(s) == FILE_A) ? relative_square(us, SQ_B8)
                                               : relative_square(us, SQ_G8)};

    if (pos.piece_on(b6) == pawn && pos.see(s, b6) < 0 && pos.see(s, b8) < 0) {
        ei.mgValue -= Sign[std::to_underlying(us)] * TrappedBishopA7H7Penalty;
        ei.egValue -= Sign[std::to_underlying(us)] * TrappedBishopA7H7Penalty;
    }
}

// evaluate_trapped_bishop_a1h1() determines whether a bishop on a1/h1
// (a8/h8 for black) is trapped by a friendly pawn on b2/g2 (b7/g7 for
// black), and assigns a penalty if it is.  This pattern can obviously
// only occur in Chess960 games.

void evaluate_trapped_bishop_a1h1(const IPosition &pos, Square s, Color us, EvalInfo &ei)
{
    Piece pawn = pawn_of_color(us);
    Square b2, b3, c3;

    assert(Chess960);
    assert(square_is_ok(s));
    assert(pos.piece_on(s) == bishop_of_color(us));

    if (square_file(s) == FILE_A) {
        b2 = relative_square(us, SQ_B2);
        b3 = relative_square(us, SQ_B3);
        c3 = relative_square(us, SQ_C3);
    } else {
        b2 = relative_square(us, SQ_G2);
        b3 = relative_square(us, SQ_G3);
        c3 = relative_square(us, SQ_F3);
    }

    if (pos.piece_on(b2) == pawn) {
        Value penalty;

        if (!pos.square_is_empty(b3))
            penalty = 2 * TrappedBishopA1H1Penalty;
        else if (pos.piece_on(c3) == pawn)
            penalty = TrappedBishopA1H1Penalty;
        else
            penalty = TrappedBishopA1H1Penalty / 2;

        ei.mgValue -= Sign[std::to_underlying(us)] * penalty;
        ei.egValue -= Sign[std::to_underlying(us)] * penalty;
    }
}

// evaluate_space() computes the space evaluation for a given side.  The
// space evaluation is a simple bonus based on the number of safe squares
// available for minor pieces on the central four files on ranks 2--4.  Safe
// squares one, two or three squares behind a friendly pawn are counted
// twice.  Finally, the space bonus is scaled by a weight taken from the
// material hash table.

void evaluate_space(const IPosition &pos, Color us, EvalInfo &ei)
{
    Color them = opposite_color(us);

    // Find the safe squares for our pieces inside the area defined by
    // SpaceMask[us].  A square is unsafe it is attacked by an enemy
    // pawn, or if it is undefended and attacked by an enemy piece.

    Bitboard safeSquares = SpaceMask[std::to_underlying(us)] & ~pos.pawns(us)
                           & ~ei.attacked_by(them, PAWN)
                           & ~(~ei.attacked_by(us) & ei.attacked_by(them));

    // Find all squares which are at most three squares behind some friendly
    // pawn.
    Bitboard behindFriendlyPawns = pos.pawns(us);
    if (us == Color::WHITE) {
        behindFriendlyPawns |= (behindFriendlyPawns >> 8);
        behindFriendlyPawns |= (behindFriendlyPawns >> 16);
    } else {
        behindFriendlyPawns |= (behindFriendlyPawns << 8);
        behindFriendlyPawns |= (behindFriendlyPawns << 16);
    }

    int space = bitCounter->count_1s_max_15(safeSquares)
                + bitCounter->count_1s_max_15(behindFriendlyPawns & safeSquares);

    ei.mgValue += Sign[std::to_underlying(us)]
                  * apply_weight(Value(space * ei.mi->space_weight()), WeightSpace);
}

// apply_weight applies() an evaluation weight to a value.

inline Value apply_weight(const Value v, const std::int32_t w)
{
    return (v * w) / 0x100;
}

// scale_by_game_phase() interpolates between a middle game and an endgame
// score, based on game phase.  It also scales the return value by a
// ScaleFactor array.

Value scale_by_game_phase(Value mv,
                          Value ev,
                          IGamePhase::phase ph,
                          const std::array<ScaleFactor, 2> &sf)
{
    assert(mv > -VALUE_INFINITE && mv < VALUE_INFINITE);
    assert(ev > -VALUE_INFINITE && ev < VALUE_INFINITE);
    assert(ph >= IGamePhase::PHASE_ENDGAME && ph <= IGamePhase::PHASE_MIDGAME);

    if (ev > Value(0)) {
        ev = apply_scale_factor(ev, sf[std::to_underlying(Color::WHITE)]);
    } else {
        ev = apply_scale_factor(ev, sf[std::to_underlying(Color::BLACK)]);
    }

    Value result = Value(int((mv * ph + ev * (128 - ph)) / 128));
    return Value(int(result) & ~(GrainSize - 1));
}

// count_1s_8bit() counts the number of nonzero bits in the 8 least
// significant bits of an integer.  This function is used by the king
// shield evaluation.

std::uint8_t count_1s_8bit(const Bitboard b)
{
    return BitCount8Bit[b & 0b1111'1111];
}

// compute_weight() computes the value of an evaluation weight, by combining
// an UCI-configurable weight with an internal weight.

int compute_weight(const std::int32_t uciWeight, const std::int32_t internalWeight)
{
    const std::int32_t uciWeightTmp{(uciWeight * 0x100) / 100};
    return (uciWeight * internalWeight) / 0x100;
}

// init_safety() initizes the king safety evaluation, based on UCI
// parameters.  It is called from read_weights().

void init_safety()
{
    double a, b;
    int maxSlope, peak, i, j;

    QueenContactCheckBonus = get_option_value_int("Queen Contact Check Bonus");
    QueenCheckBonus = get_option_value_int("Queen Check Bonus");
    RookCheckBonus = get_option_value_int("Rook Check Bonus");
    BishopCheckBonus = get_option_value_int("Bishop Check Bonus");
    KnightCheckBonus = get_option_value_int("Knight Check Bonus");
    DiscoveredCheckBonus = get_option_value_int("Discovered Check Bonus");
    MateThreatBonus = get_option_value_int("Mate Threat Bonus");

    a = get_option_value_int("King Safety Coefficient") / 100.0;
    b = get_option_value_int("King Safety X Intercept") * 1.0;
    maxSlope = get_option_value_int("King Safety Max Slope");
    peak = (get_option_value_int("King Safety Max Value") * 256) / 100;

    for (i = 0; i < 100; i++) {
        if (i < b)
            SafetyTable[i] = Value(0);
        else if (get_option_value_string("King Safety Curve") == "Quadratic")
            SafetyTable[i] = Value((int) (a * (i - b) * (i - b)));
        else if (get_option_value_string("King Safety Curve") == "Linear")
            SafetyTable[i] = Value((int) (100 * a * (i - b)));
    }

    for (i = 0; i < 99; i++)
        if (SafetyTable[i + 1] - SafetyTable[i] > maxSlope) {
            for (j = i + 1; j < 100; j++)
                SafetyTable[j] = SafetyTable[j - 1] + Value(maxSlope);
        }
    for (i = 0; i < 100; i++)
        if (SafetyTable[i] > Value(peak))
            SafetyTable[i] = Value(peak);
}

} // namespace

} // namespace Glaurung