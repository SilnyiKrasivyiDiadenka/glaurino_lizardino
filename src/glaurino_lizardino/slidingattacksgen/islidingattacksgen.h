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

#ifndef ISLIDINGATTACKSGEN_H
#define ISLIDINGATTACKSGEN_H

#include "../../bitboard.h"

namespace Glaurung {

class ISlidingAttacksGen
{
public:
    virtual ~ISlidingAttacksGen() = default;

    /// Functions for computing sliding attack bitboards.  rook_attacks_bb(),
    /// bishop_attacks_bb() and queen_attacks_bb() all take a square and a
    /// bitboard of occupied squares as input, and return a bitboard representing
    /// all squares attacked by a rook, bishop or queen on the given square.
    virtual Bitboard rook_attacks_bb(const Square s, const Bitboard blockers) const = 0;
    virtual Bitboard bishop_attacks_bb(const Square s, const Bitboard blockers) const = 0;
    virtual Bitboard queen_attacks_bb(const Square s, const Bitboard blockers) const = 0;
};

} // namespace Glaurung

#endif // ISLIDINGATTACKSGEN_H
