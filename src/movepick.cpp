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

#include "movepick.h"
#include "search.h"
#include "value.h"
#include <algorithm>
#include <cassert>
#include <ranges>

namespace Glaurung {

////
//// Functions
////

/// Constructor for the MovePicker class.  Apart from the position for which
/// it is asked to pick legal moves, MovePicker also wants some information
/// to help it to return the presumably good moves first, to decide which
/// moves to return (in the quiescence search, for instance, we only want to
/// search captures, promotions and some checks) and about how important good
/// move ordering is at the current node.

MovePicker::MovePicker(const IPosition &p,
                       const bool pvnode,
                       const IMove &ttm,
                       const IMove &mk,
                       const IMove &k1,
                       const IMove &k2,
                       const Depth dpth)
    : pos_(p)
    , ttMove_(ttm.Clone())
    , mateKiller_((mk == ttm) ? MoveFactory::CreateNone() : mk.Clone())
    , killer1_(k1.Clone())
    , killer2_(k2.Clone())
    , pinned_(p.pinned_pieces(p.side_to_move()))
    , dc_(p.discovered_check_candidates(p.side_to_move()))
    , pvNode_(pvnode)
    , depth_(dpth)
    , moves_({})
    , badCaptures_({})
    , phaseIndex_([&p, &dpth, this]() {
        if (p.is_check()) {
            return s_phaseData_.EvasionsPhaseIndex;
        } else if (dpth > Depth(0)) {
            return s_phaseData_.MainSearchPhaseIndex;
        } else if (dpth == Depth(0)) {
            return s_phaseData_.QsearchWithChecksPhaseIndex;
        } else {
            return s_phaseData_.QsearchWithoutChecksPhaseIndex;
        }
    }())
    , movesPicked_(0)
    , badCapturesPicked_(0)
    , finished_(false)
{}

/// MovePicker::get_next_move() is the most important method of the MovePicker
/// class.  It returns a new legal move every time it is called, until there
/// are no more moves left of the types we are interested in.

std::unique_ptr<IMove> MovePicker::get_next_move()
{
    while (true) {
        // If we already have a list of generated moves, pick the best move from
        // the list, and return it:
        auto move{this->pick_move_from_list()};
        if (!move->IsNone()) {
            assert(move->IsOk());
            return move;
        }

        // Next phase:
        phaseIndex_++;
        switch (s_phaseData_.PhaseTable[phaseIndex_]) {
        case MovegenPhase::PH_TT_MOVE:
            if (!ttMove_->IsNone()) {
                assert(ttMove_->IsOk());
                auto m{moveGen_->generate_move_if_legal(pos_, *ttMove_, pinned_)};
                if (!m->IsNone()) {
                    assert(m == ttMove_);
                    return m;
                }
            }
            break;

        case MovegenPhase::PH_MATE_KILLER:
            if (!mateKiller_->IsNone()) {
                assert(mateKiller_->IsOk());
                auto m{moveGen_->generate_move_if_legal(pos_, *mateKiller_, pinned_)};
                if (!m->IsNone()) {
                    assert(m == mateKiller_);
                    return m;
                }
            }
            break;

        case MovegenPhase::PH_GOOD_CAPTURES:
            // pinned = pos->pinned_pieces(pos->side_to_move());
            moves_ = MoveListToScoredMoveList(moveGen_->generate_captures(pos_));
            this->score_captures();
            movesPicked_ = 0;
            break;

        case MovegenPhase::PH_BAD_CAPTURES:
            badCapturesPicked_ = 0;
            break;

        case MovegenPhase::PH_NONCAPTURES:
            moves_ = MoveListToScoredMoveList(moveGen_->generate_noncaptures(pos_));
            this->score_noncaptures();
            movesPicked_ = 0;
            break;

        case MovegenPhase::PH_EVASIONS:
            assert(pos_.is_check());
            // pinned = pos->pinned_pieces(pos->side_to_move());
            moves_ = MoveListToScoredMoveList(moveGen_->generate_evasions(pos_));
            this->score_evasions();
            movesPicked_ = 0;
            break;

        case MovegenPhase::PH_QCAPTURES:
            // pinned = pos->pinned_pieces(pos->side_to_move());
            moves_ = MoveListToScoredMoveList(moveGen_->generate_captures(pos_));
            this->score_qcaptures();
            movesPicked_ = 0;
            break;

        case MovegenPhase::PH_QCHECKS:
            moves_ = MoveListToScoredMoveList(moveGen_->generate_checks(pos_, dc_));
            movesPicked_ = 0;
            break;

        case MovegenPhase::PH_STOP:
            return MoveFactory::CreateNone();

        default:
            assert(false);
            return MoveFactory::CreateNone();
            ;
        }
    }

    assert(false);

    return MoveFactory::CreateNone();
}

/// A variant of get_next_move() which takes a lock as a parameter, used to
/// prevent multiple threads from picking the same move at a split point.

std::unique_ptr<IMove> MovePicker::get_next_move(std::mutex &mtx)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (finished_) {
        return MoveFactory::CreateNone();
    }
    auto m{this->get_next_move()};
    if (m->IsNone()) {
        finished_ = true;
    }
    return m;
}

/// MovePicker::number_of_moves() simply returns the numOfMoves member
/// variable.  It is intended to be used in positions where the side to move
/// is in check, for detecting checkmates or situations where there is only
/// a single reply to check.

int MovePicker::number_of_moves() const
{
    return moves_.size();
}

/// MovePicker::score_captures(), MovePicker::score_noncaptures(),
/// MovePicker::score_evasions() and MovePicker::score_qcaptures() assign a
/// numerical move ordering score to each move in a move list.  The moves
/// with highest scores will be picked first by
/// MovePicker::pick_move_from_list().

void MovePicker::score_captures()
{
    // Winning and equal captures in the main search are ordered by MVV/LVA.
    // Suprisingly, this appears to perform slightly better than SEE based
    // move ordering.  The reason is probably that in a position with a winning
    // capture, capturing a more valuable (but sufficiently defended) piece
    // first usually doesn't hurt.  The opponent will have to recapture, and
    // the hanging piece will still be hanging (except in the unusual cases
    // where it is possible to recapture with the hanging piece).  Exchanging
    // big pieces before capturing a hanging piece probably helps to reduce
    // the subtree size.
    for (auto &it : moves_) {
        const int seeValue = pos_.see(*it.move);
        if (seeValue >= 0) {
            if (it.move->IsPromotion()) {
                it.score = QueenValueMidgame;
            } else {
                it.score = int(pos_.midgame_value_of_piece_on(it.move->SquareTo()))
                           - int(pos_.type_of_piece_on(it.move->SquareFrom()));
            }
        } else {
            it.score = seeValue;
        }
    }
}

void MovePicker::score_noncaptures()
{
    for (auto &it : moves_) {
        const auto &m{it.move};
        if (m == killer1_) {
            it.score = H->GetHistoryMax() + 2;
        } else if (m == killer2_) {
            it.score = H->GetHistoryMax() + 1;
        } else {
            it.score = H->MoveOrderingScore(pos_.piece_on(m->SquareFrom()), *m);
        }
    }
}

void MovePicker::score_evasions()
{
    for (auto &it : moves_) {
        const auto &m{it.move};
        if (m == ttMove_) {
            it.score = 2 * H->GetHistoryMax();
        } else if (!pos_.square_is_empty(m->SquareTo())) {
            int seeScore = pos_.see(*m);
            it.score = (seeScore >= 0) ? (seeScore + H->GetHistoryMax()) : seeScore;
        } else {
            it.score = H->MoveOrderingScore(pos_.piece_on(m->SquareFrom()), *m);
        }
    }
}

void MovePicker::score_qcaptures()
{
    // Use MVV/LVA ordering.
    for (auto &it : moves_) {
        const auto &m{it.move};
        if (m->IsPromotion()) {
            it.score = QueenValueMidgame;
        } else {
            it.score = int(pos_.midgame_value_of_piece_on(m->SquareTo()))
                       - int(pos_.midgame_value_of_piece_on(m->SquareTo())) / 64;
        }
    }
}

/// MovePicker::pick_move_from_list() picks the move with the biggest score
/// from a list of generated moves (moves[] or badCaptures[], depending on
/// the current move generation phase).  It takes care not to return the
/// transposition table move if that has already been serched previously.
/// While picking captures in the PH_GOOD_CAPTURES phase (i.e. while picking
/// non-losing captures in the main search), it moves all captures with
/// negative SEE values to the badCaptures[] array.

std::unique_ptr<IMove> MovePicker::pick_move_from_list()
{
    if ((phaseIndex_ >= 0) && (phaseIndex_ < s_phaseData_.PhaseTable.size())) {
        switch (s_phaseData_.PhaseTable[phaseIndex_]) {
        case MovegenPhase::PH_GOOD_CAPTURES:
            assert(!pos_.is_check());
            assert(movesPicked_ >= 0);
            while (movesPicked_ < moves_.size()) {
                {
                    std::vector<bool> movesDeletionFlags(moves_.size(), false);
                    for (const auto &it :
                         moves_ | std::views::enumerate | std::views::drop(movesPicked_)) {
                        const auto &[itIndex, itValue] = it;
                        if (itValue.score < 0) {
                            // Losing capture, move it to the badCaptures[] array
                            assert(badCaptures_.size() < 63);
                            badCaptures_.push_back(itValue);
                            movesDeletionFlags[itIndex] = true;
                        }
                    }
                    moves_ = moves_ | std::views::enumerate
                             | std::views::filter([&movesDeletionFlags](const auto &it) {
                                   const auto &[index, _] = it;
                                   return !movesDeletionFlags[index];
                               })
                             | std::views::transform([](const auto &it) -> ScoredMove {
                                   const auto &[_, value] = it;
                                   return value;
                               })
                             | std::ranges::to<ScoredMoveList>();
                }

                {
                    int bestScore{-10000000};
                    std::size_t bestIndex{0};
                    bool bestScoreFound{false};
                    for (const auto &it :
                         moves_ | std::views::enumerate | std::views::drop(movesPicked_)) {
                        const auto &[itIndex, itValue] = it;
                        if (itValue.score > bestScore) {
                            bestIndex = itIndex;
                            bestScore = itValue.score;
                            bestScoreFound = true;
                        }
                    }
                    if (bestScoreFound) { // Found a good capture
                        std::swap(moves_[movesPicked_], moves_[bestIndex]);
                        auto &move{moves_[movesPicked_++].move};
                        if ((move != ttMove_) && (move != mateKiller_)
                            && pos_.move_is_legal(*move, pinned_)) {
                            return move->Clone();
                        }
                    }
                }
            }
            break;

        case MovegenPhase::PH_NONCAPTURES:
            assert(!pos_.is_check());
            assert(movesPicked_ >= 0);
            while (movesPicked_ < moves_.size()) {
                int bestScore{-10000000};
                std::size_t bestIndex{0};
                bool bestScoreFound{false};

                // If this is a PV node or we have only picked a few moves, scan
                // the entire move list for the best move.  If many moves have already
                // been searched and it is not a PV node, we are probably failing low
                // anyway, so we just pick the first move from the list.
                if (pvNode_ || (movesPicked_ < 12)) {
                    for (const auto &it :
                         moves_ | std::views::enumerate | std::views::drop(movesPicked_)) {
                        const auto &[itIndex, itValue] = it;
                        if (itValue.score > bestScore) {
                            bestIndex = itIndex;
                            bestScore = itValue.score;
                            bestScoreFound = true;
                        }
                    }
                } else {
                    bestIndex = movesPicked_;
                    if (movesPicked_ >= 0) {
                        bestScoreFound = true;
                    }
                }

                if (bestScoreFound) {
                    std::swap(moves_[movesPicked_], moves_[bestIndex]);
                    const auto &move{moves_[movesPicked_++].move};
                    if ((move != ttMove_) && (move != mateKiller_)
                        && pos_.move_is_legal(*move, pinned_)) {
                        return move->Clone();
                    }
                }
            }
            break;

        case MovegenPhase::PH_EVASIONS:
            assert(pos_.is_check());
            assert(movesPicked_ >= 0);
            while (movesPicked_ < moves_.size()) {
                int bestScore{-10000000};
                std::size_t bestIndex{0};
                bool bestScoreFound{false};

                for (const auto &it :
                     moves_ | std::views::enumerate | std::views::drop(movesPicked_)) {
                    const auto &[itIndex, itValue] = it;
                    if (itValue.score > bestScore) {
                        bestIndex = itIndex;
                        bestScore = itValue.score;
                        bestScoreFound = true;
                    }
                }

                if (bestScoreFound) {
                    std::swap(moves_[movesPicked_], moves_[bestIndex]);
                    return moves_[movesPicked_++].move->Clone();
                }
            }
            break;

        case MovegenPhase::PH_BAD_CAPTURES:
            assert(!pos_.is_check());
            assert(badCapturesPicked_ >= 0);
            // It's probably a good idea to use SEE move ordering here, instead
            // of just picking the first move.  FIXME
            while (badCapturesPicked_ < badCaptures_.size()) {
                const auto &move{badCaptures_[badCapturesPicked_++].move};
                if ((move != ttMove_) && (move != mateKiller_)
                    && pos_.move_is_legal(*move, pinned_)) {
                    return move->Clone();
                }
            }
            break;

        case MovegenPhase::PH_QCAPTURES:
            assert(!pos_.is_check());
            assert(movesPicked_ >= 0);
            while (movesPicked_ < moves_.size()) {
                int bestScore{-10000000};
                std::size_t bestIndex{0};
                bool bestScoreFound{false};

                if (movesPicked_ < 4) {
                    bestIndex = -1;
                    for (const auto &it :
                         moves_ | std::views::enumerate | std::views::drop(movesPicked_)) {
                        const auto &[itIndex, itValue] = it;
                        if (itValue.score > bestScore) {
                            bestIndex = itIndex;
                            bestScore = itValue.score;
                            bestScoreFound = true;
                        }
                    }
                } else {
                    bestIndex = movesPicked_;
                    if (movesPicked_ >= 0) {
                        bestScoreFound = true;
                    }
                }

                if (bestScoreFound) {
                    std::swap(moves_[movesPicked_], moves_[bestIndex]);

                    const auto &move = moves_[movesPicked_++].move;
                    // Remember to change the line below if we decide to hash the qsearch!
                    // Maybe also postpone the legality check until after futility pruning?
                    if (/* move != ttMove && */ pos_.move_is_legal(*move, pinned_))
                        return move->Clone();
                }
            }
            break;

        case MovegenPhase::PH_QCHECKS:
            assert(!pos_.is_check());
            assert(movesPicked_ >= 0);
            // Perhaps we should do something better than just picking the first
            // move here?  FIXME
            while (movesPicked_ < moves_.size()) {
                const auto &move = moves_[movesPicked_++].move;
                // Remember to change the line below if we decide to hash the qsearch!
                if (/* move != ttMove && */ pos_.move_is_legal(*move, pinned_))
                    return move->Clone();
            }
            break;

        default:
            break;
        }
    }

    return MoveFactory::CreateNone();
}

/// MovePicker::discovered_check_candidates() returns a bitboard containing
/// all pieces which can possibly give discovered check.  This bitboard is
/// computed by the constructor function.

Bitboard MovePicker::discovered_check_candidates() const
{
    return dc_;
}

} // namespace Glaurung
