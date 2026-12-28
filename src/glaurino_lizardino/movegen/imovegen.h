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

#ifndef IMOVEGEN_H
#define IMOVEGEN_H

#include "../move/imove.h"
#include "../position/iposition.h"

namespace Glaurung {

class IMoveGen
{
public:
    virtual ~IMoveGen() = default;

    /// generate_captures generates() all pseudo-legal captures and queen
    /// promotions.
    virtual MoveList generate_captures(const IPosition &pos) const = 0;

    /// generate_noncaptures() generates all pseudo-legal non-captures and
    /// underpromotions.
    virtual MoveList generate_noncaptures(const IPosition &pos) const = 0;

    /// generate_checks() generates all pseudo-legal non-capturing, non-promoting
    /// checks, except castling moves (will add this later).
    virtual MoveList generate_checks(const IPosition &pos, const Bitboard dc) const = 0;

    /// generate_evasions() generates all check evasions when the side to move is
    /// in check.  Unlike the other move generation functions, this one generates
    /// only legal moves.
    virtual MoveList generate_evasions(const IPosition &pos) const = 0;

    /// generate_legal_moves() computes a complete list of legal moves in the
    /// current position.  This function is not very fast, and should be used
    /// only in situations where performance is unimportant.  It wouldn't be
    /// very hard to write an efficient legal move generator, but for the moment
    /// we don't need it.
    virtual MoveList generate_legal_moves(const IPosition &pos) const = 0;

    /// generate_move_if_legal() takes a position and a (not necessarily
    /// pseudo-legal) move and a pinned pieces bitboard as input, and tests
    /// whether the move is legal.  If the move is legal, the move itself is
    /// returned.  If not, the function returns MOVE_NONE.  This function must
    /// only be used when the side to move is not in check.
    virtual std::unique_ptr<IMove> generate_move_if_legal(const IPosition &pos,
                                                          const IMove &m,
                                                          const Bitboard pinned) const = 0;
};

} // namespace Glaurung

#endif // IMOVEGEN_H
