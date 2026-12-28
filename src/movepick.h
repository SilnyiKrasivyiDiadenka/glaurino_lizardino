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

#if !defined MOVEPICK_H_INCLUDED
#define MOVEPICK_H_INCLUDED

////
//// Includes
////

#include "depth.h"
#include "glaurino_lizardino/move/movefactory.h"
#include "glaurino_lizardino/movegen/movegenfactory.h"
#include "glaurino_lizardino/position/iposition.h"
#include <array>
#include <mutex>

namespace Glaurung {

////
//// Types
////

/// MovePicker is a class which is used to pick one legal move at a time from
/// the current position.  It is initialized with a Position object and a few
/// moves we have reason to believe are good.  The most important method is
/// MovePicker::pick_next_move(), which returns a new legal move each time it
/// is called, until there are no legal moves left, when MOVE_NONE is returned.
/// In order to improve the efficiency of the alpha beta algorithm, MovePicker
/// attempts to return the moves which are most likely to be strongest first.

class MovePicker
{
public:
    MovePicker(const IPosition &p,
               const bool pvnode,
               const IMove &ttm,
               const IMove &mk,
               const IMove &k1,
               const IMove &k2,
               const Depth dpth);

    std::unique_ptr<IMove> get_next_move();
    std::unique_ptr<IMove> get_next_move(std::mutex &mtx);
    int number_of_moves() const;
    int current_move_score() const;
    Bitboard discovered_check_candidates() const;

    void init_phase_table();

private:
    void score_captures();
    void score_noncaptures();
    void score_evasions();
    void score_qcaptures();
    std::unique_ptr<IMove> pick_move_from_list();

    const IPosition &pos_;
    const std::unique_ptr<IMove> ttMove_{MoveFactory::CreateNone()};
    const std::unique_ptr<IMove> mateKiller_{MoveFactory::CreateNone()};
    const std::unique_ptr<IMove> killer1_{MoveFactory::CreateNone()};
    const std::unique_ptr<IMove> killer2_{MoveFactory::CreateNone()};
    const Bitboard pinned_;
    const Bitboard dc_;
    const bool pvNode_;
    const Depth depth_;

    ScoredMoveList moves_;
    ScoredMoveList badCaptures_;
    int phaseIndex_;
    int movesPicked_;
    int badCapturesPicked_;
    bool finished_;

    std::unique_ptr<IMoveGen> moveGen_{MoveGenFactory::Create()};

    enum class MovegenPhase {
        PH_TT_MOVE,       // Transposition table move
        PH_MATE_KILLER,   // Mate killer from the current ply
        PH_GOOD_CAPTURES, // Queen promotions and captures with SEE values >= 0
        PH_BAD_CAPTURES,  // Queen promotions and captures with SEE valuse <= 0
        PH_KILLER_1,      // Killer move 1 from the current ply (not used yet).
        PH_KILLER_2,      // Killer move 2 from the current ply (not used yet).
        PH_NONCAPTURES,   // Non-captures and underpromotions
        PH_EVASIONS,      // Check evasions
        PH_QCAPTURES,     // Captures in quiescence search
        PH_QCHECKS,       // Checks in quiescence search
        PH_STOP
    };

    struct Phase
    {
        std::array<MovegenPhase, 13> PhaseTable;
        std::int8_t MainSearchPhaseIndex;
        std::int8_t EvasionsPhaseIndex;
        std::int8_t QsearchWithChecksPhaseIndex;
        std::int8_t QsearchWithoutChecksPhaseIndex;
    };

    static constexpr Phase s_phaseData_{[]() {
        Phase result;
        std::int8_t i{0};

        // Main search
        result.MainSearchPhaseIndex = -1;
        result.PhaseTable[i++] = MovegenPhase::PH_TT_MOVE;
        result.PhaseTable[i++] = MovegenPhase::PH_MATE_KILLER;
        result.PhaseTable[i++] = MovegenPhase::PH_GOOD_CAPTURES;
        // PH_KILLER_1 and PH_KILLER_2 are not yet used.
        // PhaseTable[i++] = PH_KILLER_1;
        // PhaseTable[i++] = PH_KILLER_2;
        result.PhaseTable[i++] = MovegenPhase::PH_NONCAPTURES;
        result.PhaseTable[i++] = MovegenPhase::PH_BAD_CAPTURES;
        result.PhaseTable[i++] = MovegenPhase::PH_STOP;

        // Check evasions
        result.EvasionsPhaseIndex = i - 1;
        result.PhaseTable[i++] = MovegenPhase::PH_EVASIONS;
        result.PhaseTable[i++] = MovegenPhase::PH_STOP;

        // Quiescence search with checks
        result.QsearchWithChecksPhaseIndex = i - 1;
        result.PhaseTable[i++] = MovegenPhase::PH_QCAPTURES;
        result.PhaseTable[i++] = MovegenPhase::PH_QCHECKS;
        result.PhaseTable[i++] = MovegenPhase::PH_STOP;

        // Quiescence search without checks
        result.QsearchWithoutChecksPhaseIndex = i - 1;
        result.PhaseTable[i++] = MovegenPhase::PH_QCAPTURES;
        result.PhaseTable[i++] = MovegenPhase::PH_STOP;

        return result;
    }()};
};

} // namespace Glaurung

#endif // !defined(MOVEPICK_H_INCLUDED)
