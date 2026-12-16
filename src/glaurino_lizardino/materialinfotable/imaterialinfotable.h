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

#ifndef IMATERIALINFOTABLE_H
#define IMATERIALINFOTABLE_H

#include "../../position.h"
#include "../materialinfo/imaterialinfo.h"

namespace Glaurung {

/// The MaterialInfoTable class represents a pawn hash table.  It is basically
/// just an array of MaterialInfo objects and a few methods for accessing these
/// objects.  The most important method is get_material_info, which looks up a
/// position in the table and returns a pointer to a MaterialInfo object.

class IMaterialInfoTable
{
public:
    virtual ~IMaterialInfoTable() = default;

    /// MaterialInfoTable::clear() clears a material hash table
    virtual void clear() = 0;

    /// MaterialInfoTable::get_material_info() takes a position object as input,
    /// computes or looks up a MaterialInfo object, and returns a pointer to it.
    /// If the material configuration is not already present in the table, it
    /// is stored there, so we don't have to recompute everything when the
    /// same material configuration occurs again.
    virtual IMaterialInfo &get_material_info(const Position &pos) = 0;
};

} // namespace Glaurung

#endif // IMATERIALINFOTABLE_H
