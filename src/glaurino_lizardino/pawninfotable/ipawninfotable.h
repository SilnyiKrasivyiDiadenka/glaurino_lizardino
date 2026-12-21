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

#ifndef IPAWNINFOTABLE_H
#define IPAWNINFOTABLE_H

#include "../../glaurino_lizardino/position/iposition.h"
#include "../pawninfo/ipawninfo.h"

namespace Glaurung {

/// The PawnInfoTable class represents a pawn hash table.  It is basically
/// just an array of PawnInfo objects and a few methods for accessing these
/// objects.  The most important method is get_pawn_info, which looks up a
/// position in the table and returns a pointer to a PawnInfo object.

class IPawnInfoTable
{
public:
    virtual ~IPawnInfoTable() = default;

    /// PawnInfoTable::clear() clears the pawn hash table
    virtual void clear() = 0;

    /// PawnInfoTable::get_pawn_info() takes a position object as input, computes
    /// a PawnInfo object, and returns a pointer to it.  The result is also
    /// stored in a hash table, so we don't have to recompute everything when
    /// the same pawn structure occurs again.
    virtual IPawnInfo &get_pawn_info(const IPosition &pos) = 0;
};

} // namespace Glaurung

#endif // IPAWNINFOTABLE_H
