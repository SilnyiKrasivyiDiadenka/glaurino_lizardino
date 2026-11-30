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

#include "movegen.h"
#include <cassert>
#include <ranges>

namespace Glaurung {

////
//// Local definitions
////

namespace {

ScoredMoveList generate_white_pawn_captures(const Position &pos);
ScoredMoveList generate_black_pawn_captures(const Position &pos);
ScoredMoveList generate_white_pawn_noncaptures(const Position &pos);
ScoredMoveList generate_black_pawn_noncaptures(const Position &pos);
ScoredMoveList generate_knight_moves(const Position &pos, const Color side, const Bitboard target);
ScoredMoveList generate_bishop_moves(const Position &pos, const Color side, const Bitboard target);
ScoredMoveList generate_rook_moves(const Position &pos, const Color side, const Bitboard target);
ScoredMoveList generate_queen_moves(const Position &pos, const Color side, const Bitboard target);
ScoredMoveList generate_king_moves(const Position &pos, const Square from, const Bitboard target);
ScoredMoveList generate_castle_moves(const Position &pos, const Color us);

} // namespace

////
//// Functions
////

/// generate_captures generates() all pseudo-legal captures and queen
/// promotions.

ScoredMoveList generate_captures(const Position &pos)
{
    ScoredMoveList result{};
    const Color us = pos.side_to_move();
    const Bitboard target = pos.pieces_of_color(opposite_color(us));

    assert(pos.is_ok());
    assert(!pos.is_check());

    if (us == WHITE) {
        std::ranges::move(generate_white_pawn_captures(pos), std::back_inserter(result));
    } else {
        std::ranges::move(generate_black_pawn_captures(pos), std::back_inserter(result));
    }
    std::ranges::move(generate_knight_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_bishop_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_rook_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_queen_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_king_moves(pos, pos.king_square(us), target),
                      std::back_inserter(result));

    return result;
}

/// generate_noncaptures() generates all pseudo-legal non-captures and
/// underpromotions.

ScoredMoveList generate_noncaptures(const Position &pos)
{
    ScoredMoveList result{};
    const Color us = pos.side_to_move();
    const Bitboard target = pos.empty_squares();

    assert(pos.is_ok());
    assert(!pos.is_check());

    if (us == WHITE) {
        std::ranges::move(generate_white_pawn_noncaptures(pos), std::back_inserter(result));
    } else {
        std::ranges::move(generate_black_pawn_noncaptures(pos), std::back_inserter(result));
    }
    std::ranges::move(generate_knight_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_bishop_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_rook_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_queen_moves(pos, us, target), std::back_inserter(result));
    std::ranges::move(generate_king_moves(pos, pos.king_square(us), target),
                      std::back_inserter(result));
    std::ranges::move(generate_castle_moves(pos, us), std::back_inserter(result));

    return result;
}

/// generate_checks() generates all pseudo-legal non-capturing, non-promoting
/// checks, except castling moves (will add this later).

ScoredMoveList generate_checks(const Position &pos, Bitboard dc)
{
    ScoredMoveList result{};

    assert(pos.is_ok());
    assert(!pos.is_check());

    const Color us = pos.side_to_move();
    const Color them = opposite_color(us);

    const Square ksq = pos.king_square(them);
    assert(pos.piece_on(ksq) == king_of_color(them));

    dc = pos.discovered_check_candidates(us);
    const Bitboard emptySquares = pos.empty_squares();

    // Pawn moves.  This is somewhat messy, and we use separate code for white
    // and black, because we can't shift by negative numbers in C/C++.  :-(

    if (us == WHITE) {
        // Pawn moves which give discovered check.  This is possible only if the
        // pawn is not on the same file as the enemy king, because we don't
        // generate captures.

        // Find all friendly pawns not on the enemy king's file:
        const Bitboard b0 = pos.pawns(us) & ~file_bb(ksq);

        {
            const Bitboard b1 = b0;
            const Bitboard b2 = ((b1 & dc) << 8) & ~Rank8BB & emptySquares;

            {
                // Discovered checks, single pawn pushes:
                Bitboard b3 = b2;
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_N, to)});
                }
            }
            {
                // Discovered checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank3BB) << 8) & emptySquares;
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_N - DELTA_N, to)});
                }
            }
        }

        {
            // Direct checks.  These are possible only for pawns on neighboring files
            // of the enemy king:
            const Bitboard b1 = b0 & (~dc & neighboring_files_bb(ksq));

            const Bitboard b2 = (b1 << 8) & emptySquares;

            {
                // Direct checks, single pawn pushes:
                Bitboard b3 = b2 & pos.black_pawn_attacks(ksq);
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_N, to)});
                }
            }
            {
                // Direct checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank3BB) << 8) & emptySquares & pos.black_pawn_attacks(ksq);
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_N - DELTA_N, to)});
                }
            }
        }
    } else { // (us == BLACK)

        // Pawn moves which give discovered check.  This is possible only if the
        // pawn is not on the same file as the enemy king, because we don't
        // generate captures.

        // Find all friendly pawns not on the enemy king's file:
        const Bitboard b0 = pos.pawns(us) & ~file_bb(ksq);

        {
            const Bitboard b1 = b0;

            const Bitboard b2 = ((b1 & dc) >> 8) & ~Rank1BB & emptySquares;
            {
                // Discovered checks, single pawn pushes:
                Bitboard b3 = b2;
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_S, to)});
                }
            }
            {
                // Discovered checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank6BB) >> 8) & emptySquares;
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_S - DELTA_S, to)});
                }
            }
        }
        {
            // Direct checks.  These are possible only for pawns on neighboring files
            // of the enemy king:
            const Bitboard b1 = b0 & (~dc & neighboring_files_bb(ksq));

            const Bitboard b2 = (b1 >> 8) & emptySquares;
            {
                // Direct checks, single pawn pushes:
                Bitboard b3 = b2 & pos.white_pawn_attacks(ksq);
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_S, to)});
                }
            }
            {
                // Direct checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank6BB) >> 8) & emptySquares & pos.white_pawn_attacks(ksq);
                while (b3) {
                    const Square to = pop_1st_bit(&b3);
                    result.push_back(ScoredMove{.move = make_move(to - DELTA_S - DELTA_S, to)});
                }
            }
        }
    }

    {
        // Knight moves
        const Bitboard b1 = pos.knights(us);
        if (b1) {
            {
                // Discovered knight checks:
                Bitboard b2 = b1 & dc;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.knight_attacks(from) & emptySquares;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Direct knight checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.knight_attacks(ksq) & emptySquares;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.knight_attacks(from) & checkSqs;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }
        }
    }

    {
        // Bishop moves
        const Bitboard b1 = pos.bishops(us);
        if (b1) {
            {
                // Discovered bishop checks:
                Bitboard b2 = b1 & dc;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.bishop_attacks(from) & emptySquares;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Direct bishop checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.bishop_attacks(ksq) & emptySquares;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.bishop_attacks(from) & checkSqs;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }
        }
    }

    {
        // Rook moves
        const Bitboard b1 = pos.rooks(us);
        if (b1) {
            {
                // Discovered rook checks:
                Bitboard b2 = b1 & dc;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.rook_attacks(from) & emptySquares;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Direct rook checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.rook_attacks(ksq) & emptySquares;
                while (b2) {
                    const Square from = pop_1st_bit(&b2);
                    Bitboard b3 = pos.rook_attacks(from) & checkSqs;
                    while (b3) {
                        const Square to = pop_1st_bit(&b3);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }
        }
    }

    {
        // Queen moves
        Bitboard b1 = pos.queens(us);
        if (b1) {
            // Discovered queen checks are impossible!

            // Direct queen checks:
            const Bitboard checkSqs = pos.queen_attacks(ksq) & emptySquares;
            while (b1) {
                const Square from = pop_1st_bit(&b1);
                Bitboard b2 = pos.queen_attacks(from) & checkSqs;
                while (b2) {
                    const Square to = pop_1st_bit(&b2);
                    result.push_back(ScoredMove{.move = make_move(from, to)});
                }
            }
        }
    }

    {
        // King moves
        const Square from = pos.king_square(us);
        if (bit_is_set(dc, from)) {
            Bitboard b1 = pos.king_attacks(from) & emptySquares & ~QueenPseudoAttacks[ksq];
            while (b1) {
                const Square to = pop_1st_bit(&b1);
                result.push_back(ScoredMove{.move = make_move(from, to)});
            }
        }
    }

    // TODO: Castling moves!

    return result;
}

/// generate_evasions() generates all check evasions when the side to move is
/// in check.  Unlike the other move generation functions, this one generates
/// only legal moves. This
/// function is very ugly, and needs cleaning up some time later.  FIXME

ScoredMoveList generate_evasions(const Position &pos)
{
    ScoredMoveList result{};
    const Bitboard checkers = pos.checkers();

    assert(pos.is_ok());
    assert(pos.is_check());

    const Color us = pos.side_to_move();
    const Color them = opposite_color(us);

    const Square ksq = pos.king_square(us);
    assert(pos.piece_on(ksq) == king_of_color(us));

    {
        // Generate evasions for king:
        Bitboard b1 = pos.king_attacks(ksq) & ~pos.pieces_of_color(us);
        Bitboard b2 = pos.occupied_squares();
        clear_bit(&b2, ksq);
        while (b1) {
            const Square to = pop_1st_bit(&b1);

            // Make sure to is not attacked by the other side.  This is a bit ugly,
            // because we can't use Position::square_is_attacked.  Instead we use
            // the low-level bishop_attacks_bb and rook_attacks_bb with the bitboard
            // b2 (the occupied squares with the king removed) in order to test whether
            // the king will remain in check on the destination square.
            if (((pos.pawn_attacks(us, to) & pos.pawns(them)) == EmptyBoardBB)
                && ((pos.knight_attacks(to) & pos.knights(them)) == EmptyBoardBB)
                && ((pos.king_attacks(to) & pos.kings(them)) == EmptyBoardBB)
                && ((bishop_attacks_bb(to, b2) & pos.bishops_and_queens(them)) == EmptyBoardBB)
                && ((rook_attacks_bb(to, b2) & pos.rooks_and_queens(them)) == EmptyBoardBB))
                result.push_back(ScoredMove{.move = make_move(ksq, to)});
        }
    }

    // Generate evasions for other pieces only if not double check.  We use a
    // simple bit twiddling hack here rather than calling count_1s in order to
    // save some time (we know that pos.checkers() has at most two nonzero bits).
    if (!(checkers & (checkers - 1))) {
        Square checksq = first_1(checkers);
        assert(pos.color_of_piece_on(checksq) == them);

        // Find pinned pieces:
        const Bitboard pinned = pos.pinned_pieces(us);

        // Generate captures of the checking piece:

        {
            // Pawn captures:
            Bitboard b1 = pos.pawn_attacks(them, checksq) & pos.pawns(us) & ~pinned;
            while (b1) {
                const Square from = pop_1st_bit(&b1);
                if (pawn_rank(us, checksq) == RANK_8) {
                    result.push_back(ScoredMove{.move = make_promotion_move(from, checksq, QUEEN)});
                    result.push_back(ScoredMove{.move = make_promotion_move(from, checksq, ROOK)});
                    result.push_back(ScoredMove{.move = make_promotion_move(from, checksq, BISHOP)});
                    result.push_back(ScoredMove{.move = make_promotion_move(from, checksq, KNIGHT)});
                } else
                    result.push_back(ScoredMove{.move = make_move(from, checksq)});
            }
        }

        {
            // Knight captures:
            Bitboard b1 = pos.knight_attacks(checksq) & pos.knights(us) & ~pinned;
            while (b1) {
                const Square from = pop_1st_bit(&b1);
                result.push_back(ScoredMove{.move = make_move(from, checksq)});
            }
        }

        {
            // Bishop and queen captures:
            Bitboard b1 = pos.bishop_attacks(checksq) & pos.bishops_and_queens(us) & ~pinned;
            while (b1) {
                const Square from = pop_1st_bit(&b1);
                result.push_back(ScoredMove{.move = make_move(from, checksq)});
            }
        }

        {
            // Rook and queen captures:
            Bitboard b1 = pos.rook_attacks(checksq) & pos.rooks_and_queens(us) & ~pinned;
            while (b1) {
                const Square from = pop_1st_bit(&b1);
                result.push_back(ScoredMove{.move = make_move(from, checksq)});
            }
        }

        // Blocking check evasions are possible only if the checking piece is
        // a slider:
        if (checkers & pos.sliders()) {
            Bitboard blockSquares = squares_between(checksq, ksq);
            assert((pos.occupied_squares() & blockSquares) == EmptyBoardBB);

            // Pawn moves.  Because a blocking evasion can never be a capture, we
            // only generate pawn pushes.  As so often, the code for pawns is a bit
            // ugly, and uses separate clauses for white and black pawns. :-(
            if (us == WHITE) {
                // Find non-pinned pawns:
                const Bitboard b1 = pos.pawns(WHITE) & ~pinned;

                {
                    // Single pawn pushes.  We don't have to AND with empty squares here,
                    // because the blocking squares will always be empty.
                    Bitboard b2 = (b1 << 8) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        assert(pos.piece_on(to) == EMPTY);
                        if (square_rank(to) == RANK_8) {
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_N, to, QUEEN)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_N, to, ROOK)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_N, to, BISHOP)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_N, to, KNIGHT)});
                        } else
                            result.push_back(ScoredMove{.move = make_move(to - DELTA_N, to)});
                    }
                }
                {
                    // Double pawn pushes.
                    Bitboard b2 = (((b1 << 8) & pos.empty_squares() & Rank3BB) << 8) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        assert(pos.piece_on(to) == EMPTY);
                        assert(square_rank(to) == RANK_4);
                        result.push_back(ScoredMove{.move = make_move(to - DELTA_N - DELTA_N, to)});
                    }
                }
            } else { // (us == BLACK)
                // Find non-pinned pawns:
                const Bitboard b1 = pos.pawns(BLACK) & ~pinned;

                {
                    // Single pawn pushes.  We don't have to AND with empty squares here,
                    // because the blocking squares will always be empty.
                    Bitboard b2 = (b1 >> 8) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        assert(pos.piece_on(to) == EMPTY);
                        if (square_rank(to) == RANK_1) {
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_S, to, QUEEN)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_S, to, ROOK)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_S, to, BISHOP)});
                            result.push_back(
                                ScoredMove{.move = make_promotion_move(to - DELTA_S, to, KNIGHT)});
                        } else
                            result.push_back(ScoredMove{.move = make_move(to - DELTA_S, to)});
                    }
                }
                {
                    // Double pawn pushes.
                    Bitboard b2 = (((b1 >> 8) & pos.empty_squares() & Rank6BB) >> 8) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        assert(pos.piece_on(to) == EMPTY);
                        assert(square_rank(to) == RANK_5);
                        result.push_back(ScoredMove{.move = make_move(to - DELTA_S - DELTA_S, to)});
                    }
                }
            }

            {
                // Knight moves
                Bitboard b1 = pos.knights(us) & ~pinned;
                while (b1) {
                    const Square from = pop_1st_bit(&b1);
                    Bitboard b2 = pos.knight_attacks(from) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Bishop moves
                Bitboard b1 = pos.bishops(us) & ~pinned;
                while (b1) {
                    const Square from = pop_1st_bit(&b1);
                    Bitboard b2 = pos.bishop_attacks(from) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Rook moves
                Bitboard b1 = pos.rooks(us) & ~pinned;
                while (b1) {
                    const Square from = pop_1st_bit(&b1);
                    Bitboard b2 = pos.rook_attacks(from) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }

            {
                // Queen moves
                Bitboard b1 = pos.queens(us) & ~pinned;
                while (b1) {
                    const Square from = pop_1st_bit(&b1);
                    Bitboard b2 = pos.queen_attacks(from) & blockSquares;
                    while (b2) {
                        const Square to = pop_1st_bit(&b2);
                        result.push_back(ScoredMove{.move = make_move(from, to)});
                    }
                }
            }
        }

        // Finally, the ugly special case of en passant captures.  An en passant
        // capture can only be a check evasion if the check is not a discovered
        // check.  If pos.ep_square() is set, the last move made must have been
        // a double pawn push.  If, furthermore, the checking piece is a pawn,
        // an en passant check evasion may be possible.
        if ((pos.ep_square() != SQ_NONE) && (checkers & pos.pawns(them))) {
            const Square to = pos.ep_square();
            Bitboard b1 = pos.pawn_attacks(them, to) & pos.pawns(us);
            assert(b1 != EmptyBoardBB);
            b1 &= ~pinned;
            while (b1) {
                const Square from = pop_1st_bit(&b1);

                // Before generating the move, we have to make sure it is legal.
                // This is somewhat tricky, because the two disappearing pawns may
                // cause new "discovered checks".  We test this by removing the
                // two relevant bits from the occupied squares bitboard, and using
                // the low-level bitboard functions for bishop and rook attacks.
                Bitboard b2 = pos.occupied_squares();
                clear_bit(&b2, from);
                clear_bit(&b2, checksq);
                if (((bishop_attacks_bb(ksq, b2) & pos.bishops_and_queens(them)) == EmptyBoardBB)
                    && ((rook_attacks_bb(ksq, b2) & pos.rooks_and_queens(them)) == EmptyBoardBB))
                    result.push_back(ScoredMove{.move = make_ep_move(from, to)});
            }
        }
    }

    return result;
}

/// generate_legal_moves() computes a complete list of legal moves in the
/// current position.  This function is not very fast, and should be used
/// only in situations where performance is unimportant.  It wouldn't be
/// very hard to write an efficient legal move generator, but for the moment
/// we don't need it.

ScoredMoveList generate_legal_moves(const Position &pos)
{
    ScoredMoveList result{};
    assert(pos.is_ok());

    if (pos.is_check())
        std::ranges::move(generate_evasions(pos), std::back_inserter(result));
    else {
        const Bitboard pinned = pos.pinned_pieces(pos.side_to_move());

        // Generate pseudo-legal moves:
        std::ranges::move(generate_captures(pos), std::back_inserter(result));
        std::ranges::move(generate_noncaptures(pos), std::back_inserter(result));

        // Remove illegal moves from the list:
        std::erase_if(result, [&pos, &pinned](const auto &it) {
            return !pos.move_is_legal(it.move, pinned);
        });
    }

    return result;
}

/// generate_move_if_legal() takes a position and a (not necessarily
/// pseudo-legal) move and a pinned pieces bitboard as input, and tests
/// whether the move is legal.  If the move is legal, the move itself is
/// returned.  If not, the function returns MOVE_NONE.  This function must
/// only be used when the side to move is not in check.

Move generate_move_if_legal(const Position &pos, const Move m, const Bitboard pinned)
{
    assert(pos.is_ok());
    assert(!pos.is_check());
    assert(move_is_ok(m));

    const Color us = pos.side_to_move();
    const Color them = opposite_color(us);
    const Square from = move_from(m);
    const Piece pc = pos.piece_on(from);

    // If the from square is not occupied by a piece belonging to the side to
    // move, the move is obviously not legal.
    if (color_of_piece(pc) != us)
        return MOVE_NONE;

    const Square to = move_to(m);

    // En passant moves:
    if (move_is_ep(m)) {
        // The piece must be a pawn:
        if (type_of_piece(pc) != PAWN) {
            return MOVE_NONE;
        }

        // The destination square must be the en passant square:
        if (to != pos.ep_square()) {
            return MOVE_NONE;
        }

        assert(pos.square_is_empty(to));
        assert(pos.piece_on(to - pawn_push(us)) == pawn_of_color(them));

        // The move is pseudo-legal.  If it is legal, return it.
        if (pos.move_is_legal(m)) {
            return m;
        } else {
            return MOVE_NONE;
        }
    }

    // Castling moves:
    else if (move_is_short_castle(m)) {
        // The piece must be a king:
        if (type_of_piece(pc) != KING) {
            return MOVE_NONE;
        }

        // The side to move must still have the right to castle kingside:
        if (!pos.can_castle_kingside(us)) {
            return MOVE_NONE;
        }

        assert(from == pos.king_square(us));
        assert(to == pos.initial_kr_square(us));
        assert(pos.piece_on(to) == rook_of_color(us));

        const Square g1 = relative_square(us, SQ_G1);
        const Square f1 = relative_square(us, SQ_F1);
        bool illegal = false;

        for (Square s = std::min(from, g1); s <= std::max(from, g1); s++) {
            if (((s != from) && (s != to) && (!pos.square_is_empty(s)))
                || pos.square_is_attacked(s, them)) {
                illegal = true;
                break;
            }
        }

        for (Square s = std::min(to, f1); s <= std::max(to, f1); s++) {
            if ((s != from) && (s != to) && (!pos.square_is_empty(s))) {
                illegal = true;
                break;
            }
        }

        if (!illegal) {
            return m;
        } else {
            return MOVE_NONE;
        }
    } else if (move_is_long_castle(m)) {
        // The piece must be a king:
        if (type_of_piece(pc) != KING) {
            return MOVE_NONE;
        }

        // The side to move must still have the right to castle kingside:
        if (!pos.can_castle_queenside(us)) {
            return MOVE_NONE;
        }

        assert(from == pos.king_square(us));
        assert(to == pos.initial_qr_square(us));
        assert(pos.piece_on(to) == rook_of_color(us));

        const Square c1 = relative_square(us, SQ_C1);
        const Square d1 = relative_square(us, SQ_D1);
        bool illegal = false;

        for (Square s = std::min(from, c1); s <= std::max(from, c1); s++) {
            if (((s != from) && (s != to) && (!pos.square_is_empty(s)))
                || pos.square_is_attacked(s, them)) {
                illegal = true;
                break;
            }
        }
        for (Square s = std::min(to, d1); s <= std::max(to, d1); s++) {
            if ((s != from) && (s != to) && (!pos.square_is_empty(s))) {
                illegal = true;
                break;
            }
        }
        if ((square_file(to) == FILE_B)
            && ((pos.piece_on(to + DELTA_W) == rook_of_color(them))
                || (pos.piece_on(to + DELTA_W) == queen_of_color(them)))) {
            illegal = true;
        }

        if (!illegal) {
            return m;
        } else {
            return MOVE_NONE;
        }
    }

    // Normal moves
    else {
        // The destination square cannot be occupied by a friendly piece:
        if (pos.color_of_piece_on(to) == us) {
            return MOVE_NONE;
        }

        // Proceed according to the type of the moving piece.
        switch (type_of_piece(pc)) {
        case PAWN:
            // Pawn moves, as usual, are somewhat messy.
            if (us == WHITE) {
                // If the destination square is on the 8th rank, the move must be a
                // promotion.
                if ((square_rank(to) == RANK_8) && (!move_promotion(m))) {
                    return MOVE_NONE;
                }

                // Proceed according to the square delta between the source and
                // destionation squares.
                switch (to - from) {
                case DELTA_NW:
                case DELTA_NE:
                    // Capture.  The destination square must be occupied by an enemy piece
                    // (en passant captures was handled earlier).
                    if (pos.color_of_piece_on(to) != them) {
                        return MOVE_NONE;
                    }
                    break;

                case DELTA_N:
                    // Pawn push.  The destination square must be empty.
                    if (!pos.square_is_empty(to)) {
                        return MOVE_NONE;
                    }
                    break;

                case DELTA_NN:
                    // Double pawn push.  The destination square must be on the fourth
                    // rank, and both the destination square and the square between the
                    // source and destination squares must be empty.
                    if ((square_rank(to) != RANK_4) || (!pos.square_is_empty(to))
                        || (!pos.square_is_empty(from + DELTA_N))) {
                        return MOVE_NONE;
                    }
                    break;

                default:
                    return MOVE_NONE;
                }
            } else { // (us == BLACK)
                // If the destination square is on the 1st rank, the move must be a
                // promotion.
                if ((square_rank(to) == RANK_1) && (!move_promotion(m))) {
                    return MOVE_NONE;
                }

                // Proceed according to the square delta between the source and
                // destionation squares.
                switch (to - from) {
                case DELTA_SW:
                case DELTA_SE:
                    // Capture.  The destination square must be occupied by an enemy piece
                    // (en passant captures was handled earlier).
                    if (pos.color_of_piece_on(to) != them) {
                        return MOVE_NONE;
                    }
                    break;

                case DELTA_S:
                    // Pawn push.  The destination square must be empty.
                    if (!pos.square_is_empty(to)) {
                        return MOVE_NONE;
                    }
                    break;

                case DELTA_SS:
                    // Double pawn push.  The destination square must be on the fifth
                    // rank, and both the destination square and the square between the
                    // source and destination squares must be empty.
                    if ((square_rank(to) != RANK_5) || (!pos.square_is_empty(to))
                        || (!pos.square_is_empty(from + DELTA_S))) {
                        return MOVE_NONE;
                    }
                    break;

                default:
                    return MOVE_NONE;
                }
            }
            // The move is pseudo-legal.  Return it if it is legal.
            if (pos.move_is_legal(m)) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        case KNIGHT:
            if (pos.knight_attacks_square(from, to) && pos.move_is_legal(m)
                && (!move_promotion(m))) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        case BISHOP:
            if (pos.bishop_attacks_square(from, to) && pos.move_is_legal(m)
                && (!move_promotion(m))) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        case ROOK:
            if (pos.rook_attacks_square(from, to) && pos.move_is_legal(m) && (!move_promotion(m))) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        case QUEEN:
            if (pos.queen_attacks_square(from, to) && pos.move_is_legal(m) && (!move_promotion(m))) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        case KING:
            if (pos.king_attacks_square(from, to) && pos.move_is_legal(m) && (!move_promotion(m))) {
                return m;
            } else {
                return MOVE_NONE;
            }
            break;

        default:
            assert(false);
        }
    }

    assert(false);
    return MOVE_NONE;
}

namespace {

ScoredMoveList generate_white_pawn_captures(const Position &pos)
{
    ScoredMoveList result{};
    const Bitboard pawns = pos.pawns(WHITE);
    const Bitboard enemyPieces = pos.pieces_of_color(BLACK);

    {
        // Captures in the a1-h8 direction:
        const Bitboard b1 = (pawns << 9) & ~FileABB & enemyPieces;

        {
            // Promotions:
            Bitboard b2 = b1 & Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NE, sq, QUEEN)});
            }
        }

        {
            // Non-promotions:
            Bitboard b2 = b1 & ~Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_NE, sq)});
            }
        }
    }

    {
        // Captures in the h1-a8 direction:
        const Bitboard b1 = (pawns << 7) & ~FileHBB & enemyPieces;

        {
            // Promotions:
            Bitboard b2 = b1 & Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NW, sq, QUEEN)});
            }
        }

        {
            // Non-promotions:
            Bitboard b2 = b1 & ~Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_NW, sq)});
            }
        }
    }

    {
        // Non-capturing promotions:
        Bitboard b1 = (pawns << 8) & pos.empty_squares() & Rank8BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_N, sq, QUEEN)});
        }
    }

    // En passant captures:
    if (pos.ep_square() != SQ_NONE) {
        assert(square_rank(pos.ep_square()) == RANK_6);
        Bitboard b1 = pawns & pos.black_pawn_attacks(pos.ep_square());
        assert(b1 != EmptyBoardBB);
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_ep_move(sq, pos.ep_square())});
        }
    }

    return result;
}

ScoredMoveList generate_black_pawn_captures(const Position &pos)
{
    ScoredMoveList result{};
    const Bitboard pawns = pos.pawns(BLACK);
    const Bitboard enemyPieces = pos.pieces_of_color(WHITE);

    {
        // Captures in the a8-h1 direction:
        const Bitboard b1 = (pawns >> 7) & ~FileABB & enemyPieces;

        {
            // Promotions:
            Bitboard b2 = b1 & Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SE, sq, QUEEN)});
            }
        }

        {
            // Non-promotions:
            Bitboard b2 = b1 & ~Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_SE, sq)});
            }
        }
    }

    {
        // Captures in the h8-a1 direction:
        const Bitboard b1 = (pawns >> 9) & ~FileHBB & enemyPieces;

        {
            // Promotions:
            Bitboard b2 = b1 & Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SW, sq, QUEEN)});
            }
        }

        {
            // Non-promotions:
            Bitboard b2 = b1 & ~Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_SW, sq)});
            }
        }
    }

    {
        // Non-capturing promotions:
        Bitboard b1 = (pawns >> 8) & pos.empty_squares() & Rank1BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_S, sq, QUEEN)});
        }
    }

    // En passant captures:
    if (pos.ep_square() != SQ_NONE) {
        assert(square_rank(pos.ep_square()) == RANK_3);
        Bitboard b1 = pawns & pos.white_pawn_attacks(pos.ep_square());
        assert(b1 != EmptyBoardBB);
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_ep_move(sq, pos.ep_square())});
        }
    }

    return result;
}

ScoredMoveList generate_white_pawn_noncaptures(const Position &pos)
{
    ScoredMoveList result{};
    const Bitboard pawns = pos.pawns(WHITE);
    const Bitboard enemyPieces = pos.pieces_of_color(BLACK);
    const Bitboard emptySquares = pos.empty_squares();

    {
        // Underpromotion captures in the a1-h8 direction:
        Bitboard b1 = (pawns << 9) & ~FileABB & enemyPieces & Rank8BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NE, sq, ROOK)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NE, sq, BISHOP)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NE, sq, KNIGHT)});
        }
    }

    {
        // Underpromotion captures in the h1-a8 direction:
        Bitboard b1 = (pawns << 7) & ~FileHBB & enemyPieces & Rank8BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NW, sq, ROOK)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NW, sq, BISHOP)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_NW, sq, KNIGHT)});
        }
    }

    {
        // Single pawn pushes:
        const Bitboard b1 = (pawns << 8) & emptySquares;
        {
            Bitboard b2 = b1 & Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_N, sq, ROOK)});
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_N, sq, BISHOP)});
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_N, sq, KNIGHT)});
            }
        }

        {
            Bitboard b2 = b1 & ~Rank8BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_N, sq)});
            }
        }

        {
            // Double pawn pushes:
            Bitboard b2 = ((b1 & Rank3BB) << 8) & emptySquares;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_N - DELTA_N, sq)});
            }
        }
    }

    return result;
}

ScoredMoveList generate_black_pawn_noncaptures(const Position &pos)
{
    ScoredMoveList result{};
    const Bitboard pawns = pos.pawns(BLACK);
    const Bitboard enemyPieces = pos.pieces_of_color(WHITE);
    const Bitboard emptySquares = pos.empty_squares();

    {
        // Underpromotion captures in the a8-h1 direction:
        Bitboard b1 = (pawns >> 7) & ~FileABB & enemyPieces & Rank1BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SE, sq, ROOK)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SE, sq, BISHOP)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SE, sq, KNIGHT)});
        }
    }

    {
        // Underpromotion captures in the h8-a1 direction:
        Bitboard b1 = (pawns >> 9) & ~FileHBB & enemyPieces & Rank1BB;
        while (b1) {
            const Square sq = pop_1st_bit(&b1);
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SW, sq, ROOK)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SW, sq, BISHOP)});
            result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_SW, sq, KNIGHT)});
        }
    }

    {
        // Single pawn pushes:
        const Bitboard b1 = (pawns >> 8) & emptySquares;
        {
            Bitboard b2 = b1 & Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_S, sq, ROOK)});
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_S, sq, BISHOP)});
                result.push_back(ScoredMove{.move = make_promotion_move(sq - DELTA_S, sq, KNIGHT)});
            }
        }

        {
            Bitboard b2 = b1 & ~Rank1BB;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_S, sq)});
            }
        }

        {
            // Double pawn pushes:
            Bitboard b2 = ((b1 & Rank6BB) >> 8) & emptySquares;
            while (b2) {
                const Square sq = pop_1st_bit(&b2);
                result.push_back(ScoredMove{.move = make_move(sq - DELTA_S - DELTA_S, sq)});
            }
        }
    }

    return result;
}

ScoredMoveList generate_knight_moves(const Position &pos, const Color side, const Bitboard target)
{
    ScoredMoveList result{};
    for (const auto i : std::views::iota(0, pos.knight_count(side))) {
        const Square from = pos.knight_list(side, i);
        Bitboard b = pos.knight_attacks(from) & target;
        while (b) {
            const Square to = pop_1st_bit(&b);
            result.push_back(ScoredMove{.move = make_move(from, to)});
        }
    }
    return result;
}

ScoredMoveList generate_bishop_moves(const Position &pos, const Color side, const Bitboard target)
{
    ScoredMoveList result{};
    for (const auto i : std::views::iota(0, pos.bishop_count(side))) {
        const Square from = pos.bishop_list(side, i);
        Bitboard b = pos.bishop_attacks(from) & target;
        while (b) {
            const Square to = pop_1st_bit(&b);
            result.push_back(ScoredMove{.move = make_move(from, to)});
        }
    }
    return result;
}

ScoredMoveList generate_rook_moves(const Position &pos, const Color side, const Bitboard target)
{
    ScoredMoveList result{};
    for (const auto i : std::views::iota(0, pos.rook_count(side))) {
        const Square from = pos.rook_list(side, i);
        Bitboard b = pos.rook_attacks(from) & target;
        while (b) {
            const Square to = pop_1st_bit(&b);
            result.push_back(ScoredMove{.move = make_move(from, to)});
        }
    }
    return result;
}

ScoredMoveList generate_queen_moves(const Position &pos, const Color side, const Bitboard target)
{
    ScoredMoveList result{};
    for (const auto i : std::views::iota(0, pos.queen_count(side))) {
        const Square from = pos.queen_list(side, i);
        Bitboard b = pos.queen_attacks(from) & target;
        while (b) {
            const Square to = pop_1st_bit(&b);
            result.push_back(ScoredMove{.move = make_move(from, to)});
        }
    }
    return result;
}

ScoredMoveList generate_king_moves(const Position &pos, const Square from, const Bitboard target)
{
    ScoredMoveList result{};
    Bitboard b = pos.king_attacks(from) & target;
    while (b) {
        const Square to = pop_1st_bit(&b);
        result.push_back(ScoredMove{.move = make_move(from, to)});
    }
    return result;
}

ScoredMoveList generate_castle_moves(const Position &pos, const Color us)
{
    ScoredMoveList result{};
    if (pos.can_castle(us)) {
        const Color them = opposite_color(us);
        const Square ksq = pos.king_square(us);
        assert(pos.piece_on(ksq) == king_of_color(us));

        if (pos.can_castle_kingside(us)) {
            const Square rsq = pos.initial_kr_square(us);
            const Square g1 = relative_square(us, SQ_G1);
            const Square f1 = relative_square(us, SQ_F1);
            bool illegal = false;

            assert(pos.piece_on(rsq) == rook_of_color(us));

            for (Square s = std::min(ksq, g1); s <= std::max(ksq, g1); s++) {
                if (((s != ksq) && (s != rsq) && pos.square_is_occupied(s))
                    || pos.square_is_attacked(s, them)) {
                    illegal = true;
                    break;
                }
            }
            for (Square s = std::min(rsq, f1); s <= std::max(rsq, f1); s++) {
                if ((s != ksq) && (s != rsq) && pos.square_is_occupied(s)) {
                    illegal = true;
                    break;
                }
            }

            if (!illegal) {
                result.push_back(ScoredMove{.move = make_castle_move(ksq, rsq)});
            }
        }

        if (pos.can_castle_queenside(us)) {
            const Square rsq = pos.initial_qr_square(us);
            const Square c1 = relative_square(us, SQ_C1);
            const Square d1 = relative_square(us, SQ_D1);
            bool illegal = false;

            assert(pos.piece_on(rsq) == rook_of_color(us));

            for (Square s = std::min(ksq, c1); s <= std::max(ksq, c1); s++) {
                if (((s != ksq) && (s != rsq) && pos.square_is_occupied(s))
                    || pos.square_is_attacked(s, them)) {
                    illegal = true;
                    break;
                }
            }
            for (Square s = std::min(rsq, d1); s <= std::max(rsq, d1); s++) {
                if ((s != ksq) && (s != rsq) && pos.square_is_occupied(s)) {
                    illegal = true;
                    break;
                }
            }
            if ((square_file(rsq) == FILE_B)
                && ((pos.piece_on(relative_square(us, SQ_A1)) == rook_of_color(them))
                    || (pos.piece_on(relative_square(us, SQ_A1)) == queen_of_color(them)))) {
                {
                    illegal = true;
                }
            }

            if (!illegal) {
                result.push_back(ScoredMove{.move = make_castle_move(ksq, rsq)});
            }
        }
    }

    return result;
}

} // namespace

} // namespace Glaurung
