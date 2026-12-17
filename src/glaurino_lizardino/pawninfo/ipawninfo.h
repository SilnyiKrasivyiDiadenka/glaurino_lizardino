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

#ifndef IPAWNINFO_H
#define IPAWNINFO_H

#include "../../bitboard.h"
#include "../../color.h"
#include "../../value.h"

namespace Glaurung {

/// PawnInfo is a class which contains various information about a pawn
/// structure.  Currently, it only includes a middle game and an end game
/// pawn structure evaluation, and a bitboard of passed pawns.  We may want
/// to add further information in the future.  A lookup to the pawn hash table
/// (performed by calling the get_pawn_info method in a PawnInfoTable object)
/// returns a pointer to a PawnInfo object.

class IPawnInfo
{
public:
    struct info
    {
        Bitboard passedPawns{EmptyBoardBB};
        Value mgValue{VALUE_DRAW};
        Value egValue{VALUE_DRAW};
        std::array<Value, 2> ksStormValue{VALUE_DRAW, VALUE_DRAW};
        std::array<Value, 2> qsStormValue{VALUE_DRAW, VALUE_DRAW};
        std::array<std::uint8_t, 2> halfOpenFiles{0b1111'1111, 0b1111'1111};
    };

    virtual ~IPawnInfo() = default;

    virtual Value mg_value() const = 0;
    virtual Value eg_value() const = 0;
    virtual Value kingside_storm_value(const Color c) const = 0;
    virtual Value queenside_storm_value(const Color c) const = 0;
    virtual Bitboard passed_pawns() const = 0;
    virtual bool file_is_half_open(const Color c, const File f) const = 0;
    virtual bool has_open_file_to_left(const Color c, const File f) const = 0;
    virtual bool has_open_file_to_right(const Color c, const File f) const = 0;
};

} // namespace Glaurung

#endif // IPAWNINFO_H
