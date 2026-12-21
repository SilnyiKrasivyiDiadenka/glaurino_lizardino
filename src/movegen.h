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

#if !defined(MOVEGEN_H_INCLUDED)
#define MOVEGEN_H_INCLUDED

////
//// Includes
////

#include "glaurino_lizardino/position/iposition.h"

namespace Glaurung {

////
//// Prototypes
////

extern MoveList generate_captures(const IPosition &pos);
extern MoveList generate_noncaptures(const IPosition &pos);
extern MoveList generate_checks(const IPosition &pos, const Bitboard dc);
extern MoveList generate_evasions(const IPosition &pos);
extern MoveList generate_legal_moves(const IPosition &pos);
extern std::unique_ptr<IMove> generate_move_if_legal(const IPosition &pos,
                                                     const IMove &m,
                                                     const Bitboard pinned);

} // namespace Glaurung

#endif // !defined(MOVEGEN_H_INCLUDED)
