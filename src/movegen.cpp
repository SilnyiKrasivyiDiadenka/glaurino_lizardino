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
#include "glaurino_lizardino/move/movefactory.h"
#include "glaurino_lizardino/popbit/popbitfactory.h"
#include "glaurino_lizardino/slidingattacksgen/slidingattacksgenfactory.h"
#include <cassert>
#include <ranges>

namespace Glaurung {

////
//// Local definitions
////

namespace {

MoveList generate_white_pawn_captures(const IPosition &pos);
MoveList generate_black_pawn_captures(const IPosition &pos);
MoveList generate_white_pawn_noncaptures(const IPosition &pos);
MoveList generate_black_pawn_noncaptures(const IPosition &pos);
MoveList generate_knight_moves(const IPosition &pos, const Color side, const Bitboard target);
MoveList generate_bishop_moves(const IPosition &pos, const Color side, const Bitboard target);
MoveList generate_rook_moves(const IPosition &pos, const Color side, const Bitboard target);
MoveList generate_queen_moves(const IPosition &pos, const Color side, const Bitboard target);
MoveList generate_king_moves(const IPosition &pos, const Square from, const Bitboard target);
MoveList generate_castle_moves(const IPosition &pos, const Color us);

} // namespace

namespace {
auto popBit = PopBitFactory::Create();
std::unique_ptr<ISlidingAttacksGen> slidingAttacks{SlidingAttacksGenFactory::Create()};
}

////
//// Functions
////

/// generate_captures generates() all pseudo-legal captures and queen
/// promotions.

MoveList generate_captures(const IPosition &pos)
{
    MoveList result{};
    const Color us = pos.side_to_move();
    const Bitboard target = pos.pieces_of_color(opposite_color(us));

    assert(pos.is_ok());
    assert(!pos.is_check());

    if (us == Color::WHITE) {
        result.append_range(std::views::as_rvalue(generate_white_pawn_captures(pos)));
    } else {
        result.append_range(std::views::as_rvalue(generate_black_pawn_captures(pos)));
    }
    result.append_range(std::views::as_rvalue(generate_knight_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_bishop_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_rook_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_queen_moves(pos, us, target)));
    result.append_range(
        std::views::as_rvalue(generate_king_moves(pos, pos.king_square(us), target)));

    return result;
}

/// generate_noncaptures() generates all pseudo-legal non-captures and
/// underpromotions.

MoveList generate_noncaptures(const IPosition &pos)
{
    MoveList result{};
    const Color us = pos.side_to_move();
    const Bitboard target = pos.empty_squares();

    assert(pos.is_ok());
    assert(!pos.is_check());

    if (us == Color::WHITE) {
        result.append_range(std::views::as_rvalue(generate_white_pawn_noncaptures(pos)));
    } else {
        result.append_range(std::views::as_rvalue(generate_black_pawn_noncaptures(pos)));
    }
    result.append_range(std::views::as_rvalue(generate_knight_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_bishop_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_rook_moves(pos, us, target)));
    result.append_range(std::views::as_rvalue(generate_queen_moves(pos, us, target)));
    result.append_range(
        std::views::as_rvalue(generate_king_moves(pos, pos.king_square(us), target)));
    result.append_range(std::views::as_rvalue(generate_castle_moves(pos, us)));

    return result;
}

/// generate_checks() generates all pseudo-legal non-capturing, non-promoting
/// checks, except castling moves (will add this later).

MoveList generate_checks(const IPosition &pos, const Bitboard dc)
{
    MoveList result{};

    assert(pos.is_ok());
    assert(!pos.is_check());

    const Color us = pos.side_to_move();
    const Color them = opposite_color(us);

    const Square ksq = pos.king_square(them);
    assert(pos.piece_on(ksq) == king_of_color(them));

    const Bitboard emptySquares = pos.empty_squares();

    // Pawn moves.  This is somewhat messy, and we use separate code for white
    // and black, because we can't shift by negative numbers in C/C++.  :-(

    if (us == Color::WHITE) {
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
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::N, to);
                      }));
            }
            {
                // Discovered checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank3BB) << 8) & emptySquares;
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::N - SquareDelta::N, to);
                      }));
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
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::N, to);
                      }));
            }
            {
                // Direct checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank3BB) << 8) & emptySquares & pos.black_pawn_attacks(ksq);
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::N - SquareDelta::N, to);
                      }));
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
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::S, to);
                      }));
            }
            {
                // Discovered checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank6BB) >> 8) & emptySquares;
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::S - SquareDelta::S, to);
                      }));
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
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::S, to);
                      }));
            }
            {
                // Direct checks, double pawn pushes:
                Bitboard b3 = ((b2 & Rank6BB) >> 8) & emptySquares & pos.white_pawn_attacks(ksq);
                result.append_range(
                    GetAllFlaggedSquares(b3)
                    | std::views::transform([](const Square &to) -> std::unique_ptr<IMove> {
                          return MoveFactory::Create(to - SquareDelta::S - SquareDelta::S, to);
                      }));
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
                result.append_range(
                    GetAllFlaggedSquares(b2)
                    | std::views::transform([&pos, &emptySquares](const Square &from) {
                          Bitboard b3 = pos.knight_attacks(from) & emptySquares;
                          return GetAllFlaggedSquares(b3)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Direct knight checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.knight_attacks(ksq) & emptySquares;
                result.append_range(GetAllFlaggedSquares(b2)
                                    | std::views::transform([&pos, &checkSqs](const Square &from) {
                                          Bitboard b3 = pos.knight_attacks(from) & checkSqs;
                                          return GetAllFlaggedSquares(b3)
                                                 | std::views::transform(
                                                     [&from](const Square &to)
                                                         -> std::unique_ptr<IMove> {
                                                         return MoveFactory::Create(from, to);
                                                     });
                                      })
                                    | std::views::join);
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
                result.append_range(
                    GetAllFlaggedSquares(b2)
                    | std::views::transform([&pos, &emptySquares](const Square &from) {
                          Bitboard b3 = pos.bishop_attacks(from) & emptySquares;
                          return GetAllFlaggedSquares(b3)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Direct bishop checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.bishop_attacks(ksq) & emptySquares;
                result.append_range(GetAllFlaggedSquares(b2)
                                    | std::views::transform([&pos, &checkSqs](const Square &from) {
                                          Bitboard b3 = pos.bishop_attacks(from) & checkSqs;
                                          return GetAllFlaggedSquares(b3)
                                                 | std::views::transform(
                                                     [&from](const Square &to)
                                                         -> std::unique_ptr<IMove> {
                                                         return MoveFactory::Create(from, to);
                                                     });
                                      })
                                    | std::views::join);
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
                result.append_range(
                    GetAllFlaggedSquares(b2)
                    | std::views::transform([&pos, &emptySquares](const Square &from) {
                          Bitboard b3 = pos.rook_attacks(from) & emptySquares;
                          return GetAllFlaggedSquares(b3)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Direct rook checks:
                Bitboard b2 = b1 & ~dc;
                const Bitboard checkSqs = pos.rook_attacks(ksq) & emptySquares;
                result.append_range(GetAllFlaggedSquares(b2)
                                    | std::views::transform([&pos, &checkSqs](const Square &from) {
                                          Bitboard b3 = pos.rook_attacks(from) & checkSqs;
                                          return GetAllFlaggedSquares(b3)
                                                 | std::views::transform(
                                                     [&from](const Square &to)
                                                         -> std::unique_ptr<IMove> {
                                                         return MoveFactory::Create(from, to);
                                                     });
                                      })
                                    | std::views::join);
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
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&pos, &checkSqs](const Square &from) {
                      Bitboard b2 = pos.queen_attacks(from) & checkSqs;
                      return GetAllFlaggedSquares(b2)
                             | std::views::transform(
                                 [&from](const Square &to) -> std::unique_ptr<IMove> {
                                     return MoveFactory::Create(from, to);
                                 });
                  })
                | std::views::join);
        }
    }

    {
        // King moves
        const Square from = pos.king_square(us);
        if (bit_is_set(dc, from)) {
            Bitboard b1 = pos.king_attacks(from) & emptySquares & ~QueenPseudoAttacks[ksq];
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(from, to);
                  }));
        }
    }

    // TODO: Castling moves!

    return result;
}

/// generate_evasions() generates all check evasions when the side to move is
/// in check.  Unlike the other move generation functions, this one generates
/// only legal moves. This
/// function is very ugly, and needs cleaning up some time later.  FIXME

MoveList generate_evasions(const IPosition &pos)
{
    MoveList result{};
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
        result.append_range(
            GetAllFlaggedSquares(b1) | std::views::filter([&pos, &us, &them, &b2](const Square &to) {
                // Make sure to is not attacked by the other side.  This is a bit ugly,
                // because we can't use Position::square_is_attacked.  Instead we use
                // the low-level bishop_attacks_bb and rook_attacks_bb with the bitboard
                // b2 (the occupied squares with the king removed) in order to test whether
                // the king will remain in check on the destination square.
                return ((pos.pawn_attacks(us, to) & pos.pawns(them)) == EmptyBoardBB)
                       && ((pos.knight_attacks(to) & pos.knights(them)) == EmptyBoardBB)
                       && ((pos.king_attacks(to) & pos.kings(them)) == EmptyBoardBB)
                       && ((slidingAttacks->bishop_attacks_bb(to, b2) & pos.bishops_and_queens(them))
                           == EmptyBoardBB)
                       && ((slidingAttacks->rook_attacks_bb(to, b2) & pos.rooks_and_queens(them))
                           == EmptyBoardBB);
            })
            | std::views::transform([&ksq](const Square &to) -> std::unique_ptr<IMove> {
                  return MoveFactory::Create(ksq, to);
              }));
    }

    // Generate evasions for other pieces only if not double check.  We use a
    // simple bit twiddling hack here rather than calling count_1s in order to
    // save some time (we know that pos.checkers() has at most two nonzero bits).
    if (!(checkers & (checkers - 1))) {
        const Square checksq = popBit->first_1(checkers);
        assert(pos.color_of_piece_on(checksq) == them);

        // Find pinned pieces:
        const Bitboard pinned = pos.pinned_pieces(us);

        // Generate captures of the checking piece:

        {
            // Pawn captures:
            Bitboard b1 = pos.pawn_attacks(them, checksq) & pos.pawns(us) & ~pinned;
            result.append_range(std::views::as_rvalue(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&us, &checksq](const Square &from) -> MoveList {
                      MoveList result;
                      if (pawn_rank(us, checksq) == RANK_8) {
                          result.push_back(MoveFactory::CreatePromotion(from, checksq, QUEEN));
                          result.push_back(MoveFactory::CreatePromotion(from, checksq, ROOK));
                          result.push_back(MoveFactory::CreatePromotion(from, checksq, BISHOP));
                          result.push_back(MoveFactory::CreatePromotion(from, checksq, KNIGHT));
                      } else {
                          result.push_back(MoveFactory::Create(from, checksq));
                      }
                      return result;
                  })
                | std::views::join));
        }

        {
            // Knight captures:
            Bitboard b1 = pos.knight_attacks(checksq) & pos.knights(us) & ~pinned;
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&checksq](const Square &from) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(from, checksq);
                  }));
        }

        {
            // Bishop and queen captures:
            Bitboard b1 = pos.bishop_attacks(checksq) & pos.bishops_and_queens(us) & ~pinned;
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&checksq](const Square &from) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(from, checksq);
                  }));
        }

        {
            // Rook and queen captures:
            Bitboard b1 = pos.rook_attacks(checksq) & pos.rooks_and_queens(us) & ~pinned;
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::transform([&checksq](const Square &from) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(from, checksq);
                  }));
        }

        // Blocking check evasions are possible only if the checking piece is
        // a slider:
        if (checkers & pos.sliders()) {
            Bitboard blockSquares = squares_between(checksq, ksq);
            assert((pos.occupied_squares() & blockSquares) == EmptyBoardBB);

            // Pawn moves.  Because a blocking evasion can never be a capture, we
            // only generate pawn pushes.  As so often, the code for pawns is a bit
            // ugly, and uses separate clauses for white and black pawns. :-(
            if (us == Color::WHITE) {
                // Find non-pinned pawns:
                const Bitboard b1 = pos.pawns(Color::WHITE) & ~pinned;

                {
                    // Single pawn pushes.  We don't have to AND with empty squares here,
                    // because the blocking squares will always be empty.
                    Bitboard b2 = (b1 << 8) & blockSquares;
                    result.append_range(std::views::as_rvalue(
                        GetAllFlaggedSquares(b2)
                        | std::views::transform([&us, &checksq, &pos](const Square &to) -> MoveList {
                              assert(pos.piece_on(to) == EMPTY);
                              MoveList result;
                              if (square_rank(to) == RANK_8) {
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::N, to, QUEEN));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::N, to, ROOK));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::N, to, BISHOP));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::N, to, KNIGHT));
                              } else {
                                  result.push_back(MoveFactory::Create(to - SquareDelta::N, to));
                              }
                              return result;
                          })
                        | std::views::join));
                }
                {
                    // Double pawn pushes.
                    Bitboard b2 = (((b1 << 8) & pos.empty_squares() & Rank3BB) << 8) & blockSquares;
                    result.append_range(
                        GetAllFlaggedSquares(b2)
                        | std::views::transform([&checksq,
                                                 &pos](const Square &to) -> std::unique_ptr<IMove> {
                              assert(pos.piece_on(to) == EMPTY);
                              assert(square_rank(to) == RANK_4);
                              return MoveFactory::Create(to - SquareDelta::N - SquareDelta::N, to);
                          }));
                }
            } else { // (us == BLACK)
                // Find non-pinned pawns:
                const Bitboard b1 = pos.pawns(Color::BLACK) & ~pinned;

                {
                    // Single pawn pushes.  We don't have to AND with empty squares here,
                    // because the blocking squares will always be empty.
                    Bitboard b2 = (b1 >> 8) & blockSquares;
                    result.append_range(std::views::as_rvalue(
                        GetAllFlaggedSquares(b2)
                        | std::views::transform([&us, &checksq, &pos](const Square &to) -> MoveList {
                              assert(pos.piece_on(to) == EMPTY);
                              MoveList result;
                              if (square_rank(to) == RANK_1) {
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::S, to, QUEEN));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::S, to, ROOK));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::S, to, BISHOP));
                                  result.push_back(
                                      MoveFactory::CreatePromotion(to - SquareDelta::S, to, KNIGHT));
                              } else {
                                  result.push_back(MoveFactory::Create(to - SquareDelta::S, to));
                              }
                              return result;
                          })
                        | std::views::join));
                }
                {
                    // Double pawn pushes.
                    Bitboard b2 = (((b1 >> 8) & pos.empty_squares() & Rank6BB) >> 8) & blockSquares;
                    result.append_range(
                        GetAllFlaggedSquares(b2)
                        | std::views::transform([&checksq,
                                                 &pos](const Square &to) -> std::unique_ptr<IMove> {
                              assert(pos.piece_on(to) == EMPTY);
                              assert(square_rank(to) == RANK_5);
                              return MoveFactory::Create(to - SquareDelta::S - SquareDelta::S, to);
                          }));
                }
            }

            {
                // Knight moves
                Bitboard b1 = pos.knights(us) & ~pinned;
                result.append_range(
                    GetAllFlaggedSquares(b1)
                    | std::views::transform([&pos, &blockSquares](const Square &from) {
                          Bitboard b2 = pos.knight_attacks(from) & blockSquares;
                          return GetAllFlaggedSquares(b2)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Bishop moves
                Bitboard b1 = pos.bishops(us) & ~pinned;
                result.append_range(
                    GetAllFlaggedSquares(b1)
                    | std::views::transform([&pos, &blockSquares](const Square &from) {
                          Bitboard b2 = pos.bishop_attacks(from) & blockSquares;
                          return GetAllFlaggedSquares(b2)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Rook moves
                Bitboard b1 = pos.rooks(us) & ~pinned;
                result.append_range(
                    GetAllFlaggedSquares(b1)
                    | std::views::transform([&pos, &blockSquares](const Square &from) {
                          Bitboard b2 = pos.rook_attacks(from) & blockSquares;
                          return GetAllFlaggedSquares(b2)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
            }

            {
                // Queen moves
                Bitboard b1 = pos.queens(us) & ~pinned;
                result.append_range(
                    GetAllFlaggedSquares(b1)
                    | std::views::transform([&pos, &blockSquares](const Square &from) {
                          Bitboard b2 = pos.queen_attacks(from) & blockSquares;
                          return GetAllFlaggedSquares(b2)
                                 | std::views::transform(
                                     [&from](const Square &to) -> std::unique_ptr<IMove> {
                                         return MoveFactory::Create(from, to);
                                     });
                      })
                    | std::views::join);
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
            result.append_range(
                GetAllFlaggedSquares(b1)
                | std::views::filter([&pos, &checksq, &ksq, &them, &to](const Square &from) {
                      // Before generating the move, we have to make sure it is legal.
                      // This is somewhat tricky, because the two disappearing pawns may
                      // cause new "discovered checks".  We test this by removing the
                      // two relevant bits from the occupied squares bitboard, and using
                      // the low-level bitboard functions for bishop and rook attacks.
                      Bitboard b2 = pos.occupied_squares();
                      clear_bit(&b2, from);
                      clear_bit(&b2, checksq);
                      return ((slidingAttacks->bishop_attacks_bb(ksq, b2)
                               & pos.bishops_and_queens(them))
                              == EmptyBoardBB)
                             && ((slidingAttacks->rook_attacks_bb(ksq, b2)
                                  & pos.rooks_and_queens(them))
                                 == EmptyBoardBB);
                  })
                | std::views::transform([&to](const Square &from) -> std::unique_ptr<IMove> {
                      return MoveFactory::CreateEp(from, to);
                  }));
        }
    }

    return result;
}

/// generate_legal_moves() computes a complete list of legal moves in the
/// current position.  This function is not very fast, and should be used
/// only in situations where performance is unimportant.  It wouldn't be
/// very hard to write an efficient legal move generator, but for the moment
/// we don't need it.

MoveList generate_legal_moves(const IPosition &pos)
{
    MoveList result{};
    assert(pos.is_ok());

    if (pos.is_check()) {
        result.append_range(std::views::as_rvalue(generate_evasions(pos)));
    } else {
        const Bitboard pinned = pos.pinned_pieces(pos.side_to_move());

        // Generate pseudo-legal moves:
        result.append_range(std::views::as_rvalue(generate_captures(pos)));
        result.append_range(std::views::as_rvalue(generate_noncaptures(pos)));

        // Remove illegal moves from the list:
        std::erase_if(result,
                      [&pos, &pinned](const auto &it) { return !pos.move_is_legal(*it, pinned); });
    }

    return result;
}

/// generate_move_if_legal() takes a position and a (not necessarily
/// pseudo-legal) move and a pinned pieces bitboard as input, and tests
/// whether the move is legal.  If the move is legal, the move itself is
/// returned.  If not, the function returns MOVE_NONE.  This function must
/// only be used when the side to move is not in check.

std::unique_ptr<IMove> generate_move_if_legal(const IPosition &pos,
                                              const IMove &m,
                                              const Bitboard pinned)
{
    assert(pos.is_ok());
    assert(!pos.is_check());
    assert(m.IsOk());

    const Color us = pos.side_to_move();
    const Color them = opposite_color(us);
    const Square from = m.SquareFrom();
    const Piece pc = pos.piece_on(from);

    // If the from square is not occupied by a piece belonging to the side to
    // move, the move is obviously not legal.
    if (color_of_piece(pc) != us) {
        return MoveFactory::CreateNone();
    }

    const Square to = m.SquareTo();

    // En passant moves:
    if (m.IsEp()) {
        // The piece must be a pawn:
        if (type_of_piece(pc) != PAWN) {
            return MoveFactory::CreateNone();
        }

        // The destination square must be the en passant square:
        if (to != pos.ep_square()) {
            return MoveFactory::CreateNone();
        }

        assert(pos.square_is_empty(to));
        assert(pos.piece_on(to - pawn_push(us)) == pawn_of_color(them));

        // The move is pseudo-legal.  If it is legal, return it.
        if (pos.move_is_legal(m)) {
            return m.Clone();
        } else {
            return MoveFactory::CreateNone();
        }
    }

    // Castling moves:
    else if (m.IsShortCastle()) {
        // The piece must be a king:
        if (type_of_piece(pc) != KING) {
            return MoveFactory::CreateNone();
        }

        // The side to move must still have the right to castle kingside:
        if (!pos.can_castle_kingside(us)) {
            return MoveFactory::CreateNone();
        }

        assert(from == pos.king_square(us));
        assert(to == pos.initial_kr_square(us));
        assert(pos.piece_on(to) == rook_of_color(us));

        const Square g1 = relative_square(us, SQ_G1);
        const Square f1 = relative_square(us, SQ_F1);
        bool illegal = false;

        for (const auto s : GetAllSquaresRange() | std::views::filter([&from, &g1](const auto &it) {
                                return (it >= std::min(from, g1)) && (it <= std::max(from, g1));
                            })) {
            if (((s != from) && (s != to) && (!pos.square_is_empty(s)))
                || pos.square_is_attacked(s, them)) {
                illegal = true;
                break;
            }
        }

        for (const auto s : GetAllSquaresRange() | std::views::filter([&to, &f1](const auto &it) {
                                return (it >= std::min(to, f1)) && (it <= std::max(to, f1));
                            })) {
            if ((s != from) && (s != to) && (!pos.square_is_empty(s))) {
                illegal = true;
                break;
            }
        }

        if (!illegal) {
            return m.Clone();
        } else {
            return MoveFactory::CreateNone();
        }
    } else if (m.IsLongCastle()) {
        // The piece must be a king:
        if (type_of_piece(pc) != KING) {
            return MoveFactory::CreateNone();
        }

        // The side to move must still have the right to castle kingside:
        if (!pos.can_castle_queenside(us)) {
            return MoveFactory::CreateNone();
        }

        assert(from == pos.king_square(us));
        assert(to == pos.initial_qr_square(us));
        assert(pos.piece_on(to) == rook_of_color(us));

        const Square c1 = relative_square(us, SQ_C1);
        const Square d1 = relative_square(us, SQ_D1);
        bool illegal = false;

        for (const auto s : GetAllSquaresRange() | std::views::filter([&from, &c1](const auto &it) {
                                return (it >= std::min(from, c1)) && (it <= std::max(from, c1));
                            })) {
            if (((s != from) && (s != to) && (!pos.square_is_empty(s)))
                || pos.square_is_attacked(s, them)) {
                illegal = true;
                break;
            }
        }
        for (const auto s : GetAllSquaresRange() | std::views::filter([&to, &d1](const auto &it) {
                                return (it >= std::min(to, d1)) && (it <= std::max(to, d1));
                            })) {
            if ((s != from) && (s != to) && (!pos.square_is_empty(s))) {
                illegal = true;
                break;
            }
        }
        if ((square_file(to) == FILE_B)
            && ((pos.piece_on(to + SquareDelta::W) == rook_of_color(them))
                || (pos.piece_on(to + SquareDelta::W) == queen_of_color(them)))) {
            illegal = true;
        }

        if (!illegal) {
            return m.Clone();
        } else {
            return MoveFactory::CreateNone();
        }
    }

    // Normal moves
    else {
        // The destination square cannot be occupied by a friendly piece:
        if ((pos.piece_on(to) != EMPTY) && (pos.color_of_piece_on(to) == us)) {
            return MoveFactory::CreateNone();
        }

        // Proceed according to the type of the moving piece.
        switch (type_of_piece(pc)) {
        case PAWN:
            // Pawn moves, as usual, are somewhat messy.
            if (us == Color::WHITE) {
                // If the destination square is on the 8th rank, the move must be a
                // promotion.
                if ((square_rank(to) == RANK_8) && (!m.IsPromotion())) {
                    return MoveFactory::CreateNone();
                }

                // Proceed according to the square delta between the source and
                // destionation squares.
                switch (CalcSquareDelta(to, from)) {
                case SquareDelta::NW:
                case SquareDelta::NE:
                    // Capture.  The destination square must be occupied by an enemy piece
                    // (en passant captures was handled earlier).
                    if (pos.color_of_piece_on(to) != them) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                case SquareDelta::N:
                    // Pawn push.  The destination square must be empty.
                    if (!pos.square_is_empty(to)) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                case SquareDelta::NN:
                    // Double pawn push.  The destination square must be on the fourth
                    // rank, and both the destination square and the square between the
                    // source and destination squares must be empty.
                    if ((square_rank(to) != RANK_4) || (!pos.square_is_empty(to))
                        || (!pos.square_is_empty(from + SquareDelta::N))) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                default:
                    return MoveFactory::CreateNone();
                }
            } else { // (us == BLACK)
                // If the destination square is on the 1st rank, the move must be a
                // promotion.
                if ((square_rank(to) == RANK_1) && (!m.IsPromotion())) {
                    return MoveFactory::CreateNone();
                }

                // Proceed according to the square delta between the source and
                // destionation squares.
                switch (CalcSquareDelta(to, from)) {
                case SquareDelta::SW:
                case SquareDelta::SE:
                    // Capture.  The destination square must be occupied by an enemy piece
                    // (en passant captures was handled earlier).
                    if (pos.color_of_piece_on(to) != them) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                case SquareDelta::S:
                    // Pawn push.  The destination square must be empty.
                    if (!pos.square_is_empty(to)) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                case SquareDelta::SS:
                    // Double pawn push.  The destination square must be on the fifth
                    // rank, and both the destination square and the square between the
                    // source and destination squares must be empty.
                    if ((square_rank(to) != RANK_5) || (!pos.square_is_empty(to))
                        || (!pos.square_is_empty(from + SquareDelta::S))) {
                        return MoveFactory::CreateNone();
                    }
                    break;

                default:
                    return MoveFactory::CreateNone();
                }
            }
            // The move is pseudo-legal.  Return it if it is legal.
            if (pos.move_is_legal(m)) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        case KNIGHT:
            if (pos.knight_attacks_square(from, to) && pos.move_is_legal(m) && (!m.IsPromotion())) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        case BISHOP:
            if (pos.bishop_attacks_square(from, to) && pos.move_is_legal(m) && (!m.IsPromotion())) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        case ROOK:
            if (pos.rook_attacks_square(from, to) && pos.move_is_legal(m) && (!m.IsPromotion())) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        case QUEEN:
            if (pos.queen_attacks_square(from, to) && pos.move_is_legal(m) && (!m.IsPromotion())) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        case KING:
            if (pos.king_attacks_square(from, to) && pos.move_is_legal(m) && (!m.IsPromotion())) {
                return m.Clone();
            } else {
                return MoveFactory::CreateNone();
            }
            break;

        default:
            assert(false);
        }
    }

    assert(false);
    return MoveFactory::CreateNone();
}

namespace {

MoveList generate_white_pawn_captures(const IPosition &pos)
{
    MoveList result{};
    const Bitboard pawns = pos.pawns(Color::WHITE);
    const Bitboard enemyPieces = pos.pieces_of_color(Color::BLACK);

    {
        // Captures in the a1-h8 direction:
        const Bitboard b1 = (pawns << 9) & ~FileABB & enemyPieces;

        {
            // Promotions:
            const Bitboard b2 = b1 & Rank8BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::CreatePromotion(sq - SquareDelta::NE, sq, QUEEN);
                  }));
        }

        {
            // Non-promotions:
            const Bitboard b2 = b1 & ~Rank8BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::NE, sq);
                  }));
        }
    }

    {
        // Captures in the h1-a8 direction:
        const Bitboard b1 = (pawns << 7) & ~FileHBB & enemyPieces;

        {
            // Promotions:
            const Bitboard b2 = b1 & Rank8BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::CreatePromotion(sq - SquareDelta::NW, sq, QUEEN);
                  }));
        }

        {
            // Non-promotions:
            const Bitboard b2 = b1 & ~Rank8BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::NW, sq);
                  }));
        }
    }

    {
        // Non-capturing promotions:
        const Bitboard b1 = (pawns << 8) & pos.empty_squares() & Rank8BB;
        result.append_range(
            GetAllFlaggedSquares(b1)
            | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                  return MoveFactory::CreatePromotion(sq - SquareDelta::N, sq, QUEEN);
              }));
    }

    // En passant captures:
    if (pos.ep_square() != SQ_NONE) {
        assert(square_rank(pos.ep_square()) == RANK_6);
        const Bitboard b1 = pawns & pos.black_pawn_attacks(pos.ep_square());
        assert(b1 != EmptyBoardBB);
        result.append_range(
            GetAllFlaggedSquares(b1)
            | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                  return MoveFactory::CreateEp(sq, pos.ep_square());
              }));
    }

    return result;
}

MoveList generate_black_pawn_captures(const IPosition &pos)
{
    MoveList result{};
    const Bitboard pawns = pos.pawns(Color::BLACK);
    const Bitboard enemyPieces = pos.pieces_of_color(Color::WHITE);

    {
        // Captures in the a8-h1 direction:
        const Bitboard b1 = (pawns >> 7) & ~FileABB & enemyPieces;

        {
            // Promotions:
            const Bitboard b2 = b1 & Rank1BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::CreatePromotion(sq - SquareDelta::SE, sq, QUEEN);
                  }));
        }

        {
            // Non-promotions:
            const Bitboard b2 = b1 & ~Rank1BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::SE, sq);
                  }));
        }
    }

    {
        // Captures in the h8-a1 direction:
        const Bitboard b1 = (pawns >> 9) & ~FileHBB & enemyPieces;

        {
            // Promotions:
            const Bitboard b2 = b1 & Rank1BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::CreatePromotion(sq - SquareDelta::SW, sq, QUEEN);
                  }));
        }

        {
            // Non-promotions:
            const Bitboard b2 = b1 & ~Rank1BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::SW, sq);
                  }));
        }
    }

    {
        // Non-capturing promotions:
        const Bitboard b1 = (pawns >> 8) & pos.empty_squares() & Rank1BB;
        result.append_range(
            GetAllFlaggedSquares(b1)
            | std::views::transform([](const Square &sq) -> std::unique_ptr<IMove> {
                  return MoveFactory::CreatePromotion(sq - SquareDelta::S, sq, QUEEN);
              }));
    }

    // En passant captures:
    if (pos.ep_square() != SQ_NONE) {
        assert(square_rank(pos.ep_square()) == RANK_3);
        const Bitboard b1 = pawns & pos.white_pawn_attacks(pos.ep_square());
        assert(b1 != EmptyBoardBB);
        result.append_range(
            GetAllFlaggedSquares(b1)
            | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                  return MoveFactory::CreateEp(sq, pos.ep_square());
              }));
    }

    return result;
}

MoveList generate_white_pawn_noncaptures(const IPosition &pos)
{
    MoveList result{};
    const Bitboard pawns = pos.pawns(Color::WHITE);
    const Bitboard enemyPieces = pos.pieces_of_color(Color::BLACK);
    const Bitboard emptySquares = pos.empty_squares();

    {
        // Underpromotion captures in the a1-h8 direction:
        const Bitboard b1 = (pawns << 9) & ~FileABB & enemyPieces & Rank8BB;
        result.append_range(std::views::as_rvalue(
            GetAllFlaggedSquares(b1) | std::views::transform([&pos](const Square &sq) -> MoveList {
                MoveList result;
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NE, sq, ROOK));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NE, sq, BISHOP));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NE, sq, KNIGHT));
                return result;
            })
            | std::views::join));
    }

    {
        // Underpromotion captures in the h1-a8 direction:
        const Bitboard b1 = (pawns << 7) & ~FileHBB & enemyPieces & Rank8BB;
        result.append_range(std::views::as_rvalue(
            GetAllFlaggedSquares(b1) | std::views::transform([&pos](const Square &sq) -> MoveList {
                MoveList result;
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NW, sq, ROOK));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NW, sq, BISHOP));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::NW, sq, KNIGHT));
                return result;
            })
            | std::views::join));
    }

    {
        // Single pawn pushes:
        const Bitboard b1 = (pawns << 8) & emptySquares;
        {
            const Bitboard b2 = b1 & Rank8BB;
            result.append_range(std::views::as_rvalue(
                GetAllFlaggedSquares(b2) | std::views::transform([&pos](const Square &sq) -> MoveList {
                    MoveList result;
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::N, sq, ROOK));
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::N, sq, BISHOP));
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::N, sq, KNIGHT));
                    return result;
                })
                | std::views::join));
        }

        {
            Bitboard b2 = b1 & ~Rank8BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::N, sq);
                  }));
        }

        {
            // Double pawn pushes:
            Bitboard b2 = ((b1 & Rank3BB) << 8) & emptySquares;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::N - SquareDelta::N, sq);
                  }));
        }
    }

    return result;
}

MoveList generate_black_pawn_noncaptures(const IPosition &pos)
{
    MoveList result{};
    const Bitboard pawns = pos.pawns(Color::BLACK);
    const Bitboard enemyPieces = pos.pieces_of_color(Color::WHITE);
    const Bitboard emptySquares = pos.empty_squares();

    {
        // Underpromotion captures in the a8-h1 direction:
        const Bitboard b1 = (pawns >> 7) & ~FileABB & enemyPieces & Rank1BB;
        result.append_range(std::views::as_rvalue(
            GetAllFlaggedSquares(b1) | std::views::transform([&pos](const Square &sq) -> MoveList {
                MoveList result;
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SE, sq, ROOK));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SE, sq, BISHOP));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SE, sq, KNIGHT));
                return result;
            })
            | std::views::join));
    }

    {
        // Underpromotion captures in the h8-a1 direction:
        const Bitboard b1 = (pawns >> 9) & ~FileHBB & enemyPieces & Rank1BB;
        result.append_range(std::views::as_rvalue(
            GetAllFlaggedSquares(b1) | std::views::transform([&pos](const Square &sq) -> MoveList {
                MoveList result;
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SW, sq, ROOK));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SW, sq, BISHOP));
                result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::SW, sq, KNIGHT));
                return result;
            })
            | std::views::join));
    }

    {
        // Single pawn pushes:
        const Bitboard b1 = (pawns >> 8) & emptySquares;
        {
            const Bitboard b2 = b1 & Rank1BB;
            result.append_range(std::views::as_rvalue(
                GetAllFlaggedSquares(b2) | std::views::transform([&pos](const Square &sq) -> MoveList {
                    MoveList result;
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::S, sq, ROOK));
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::S, sq, BISHOP));
                    result.push_back(MoveFactory::CreatePromotion(sq - SquareDelta::S, sq, KNIGHT));
                    return result;
                })
                | std::views::join));
        }

        {
            const Bitboard b2 = b1 & ~Rank1BB;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::S, sq);
                  }));
        }

        {
            // Double pawn pushes:
            const Bitboard b2 = ((b1 & Rank6BB) >> 8) & emptySquares;
            result.append_range(
                GetAllFlaggedSquares(b2)
                | std::views::transform([&pos](const Square &sq) -> std::unique_ptr<IMove> {
                      return MoveFactory::Create(sq - SquareDelta::S - SquareDelta::S, sq);
                  }));
        }
    }

    return result;
}

MoveList generate_knight_moves(const IPosition &pos, const Color side, const Bitboard target)
{
    return std::views::iota(0u, pos.knight_count(side))
           | std::views::transform([&pos, &side, &target](const auto &i) -> MoveList {
                 const Square from = pos.knight_list(side, i);
                 const Bitboard b = pos.knight_attacks(from) & target;
                 return GetAllFlaggedSquares(b)
                        | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                              return MoveFactory::Create(from, to);
                          })
                        | std::ranges::to<MoveList>();
             })
           | std::views::join | std::views::as_rvalue | std::ranges::to<MoveList>();
}

MoveList generate_bishop_moves(const IPosition &pos, const Color side, const Bitboard target)
{
    return std::views::iota(0u, pos.bishop_count(side))
           | std::views::transform([&pos, &side, &target](const auto &i) -> MoveList {
                 const Square from = pos.bishop_list(side, i);
                 const Bitboard b = pos.bishop_attacks(from) & target;
                 return GetAllFlaggedSquares(b)
                        | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                              return MoveFactory::Create(from, to);
                          })
                        | std::ranges::to<MoveList>();
             })
           | std::views::join | std::views::as_rvalue | std::ranges::to<MoveList>();
}

MoveList generate_rook_moves(const IPosition &pos, const Color side, const Bitboard target)
{
    return std::views::iota(0u, pos.rook_count(side))
           | std::views::transform([&pos, &side, &target](const auto &i) -> MoveList {
                 const Square from = pos.rook_list(side, i);
                 const Bitboard b = pos.rook_attacks(from) & target;
                 return GetAllFlaggedSquares(b)
                        | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                              return MoveFactory::Create(from, to);
                          })
                        | std::ranges::to<MoveList>();
             })
           | std::views::join | std::views::as_rvalue | std::ranges::to<MoveList>();
}

MoveList generate_queen_moves(const IPosition &pos, const Color side, const Bitboard target)
{
    return std::views::iota(0u, pos.queen_count(side))
           | std::views::transform([&pos, &side, &target](const auto &i) -> MoveList {
                 const Square from = pos.queen_list(side, i);
                 const Bitboard b = pos.queen_attacks(from) & target;
                 return GetAllFlaggedSquares(b)
                        | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                              return MoveFactory::Create(from, to);
                          })
                        | std::ranges::to<MoveList>();
             })
           | std::views::join | std::views::as_rvalue | std::ranges::to<MoveList>();
}

MoveList generate_king_moves(const IPosition &pos, const Square from, const Bitboard target)
{
    const Bitboard b = pos.king_attacks(from) & target;
    return GetAllFlaggedSquares(b)
           | std::views::transform([&from](const Square &to) -> std::unique_ptr<IMove> {
                 return MoveFactory::Create(from, to);
             })
           | std::ranges::to<MoveList>();
}

MoveList generate_castle_moves(const IPosition &pos, const Color us)
{
    MoveList result{};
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

            for (const auto s :
                 GetAllSquaresRange() | std::views::filter([&ksq, &g1](const auto &it) {
                     return (it >= std::min(ksq, g1)) && (it <= std::max(ksq, g1));
                 })) {
                if (((s != ksq) && (s != rsq) && pos.square_is_occupied(s))
                    || pos.square_is_attacked(s, them)) {
                    illegal = true;
                    break;
                }
            }
            for (const auto s :
                 GetAllSquaresRange() | std::views::filter([&rsq, &f1](const auto &it) {
                     return (it >= std::min(rsq, f1)) && (it <= std::max(rsq, f1));
                 })) {
                if ((s != ksq) && (s != rsq) && pos.square_is_occupied(s)) {
                    illegal = true;
                    break;
                }
            }

            if (!illegal) {
                result.push_back(MoveFactory::CreateCastle(ksq, rsq));
            }
        }

        if (pos.can_castle_queenside(us)) {
            const Square rsq = pos.initial_qr_square(us);
            const Square c1 = relative_square(us, SQ_C1);
            const Square d1 = relative_square(us, SQ_D1);
            bool illegal = false;

            assert(pos.piece_on(rsq) == rook_of_color(us));

            for (const auto s :
                 GetAllSquaresRange() | std::views::filter([&ksq, &c1](const auto &it) {
                     return (it >= std::min(ksq, c1)) && (it <= std::max(ksq, c1));
                 })) {
                if (((s != ksq) && (s != rsq) && pos.square_is_occupied(s))
                    || pos.square_is_attacked(s, them)) {
                    illegal = true;
                    break;
                }
            }
            for (const auto s :
                 GetAllSquaresRange() | std::views::filter([&rsq, &d1](const auto &it) {
                     return (it >= std::min(rsq, d1)) && (it <= std::max(rsq, d1));
                 })) {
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
                result.push_back(MoveFactory::CreateCastle(ksq, rsq));
            }
        }
    }

    return result;
}

} // namespace

} // namespace Glaurung
