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

#ifndef ITRANSPOSITIONTABLE_H
#define ITRANSPOSITIONTABLE_H

#include "../../depth.h"
#include "../move/movefactory.h"
#include "../position/iposition.h"

namespace Glaurung {

class ITranspositionTable
{
public:
    struct retrieveStructure
    {
        bool found{false};
        Value value{VALUE_NONE};
        Depth depth{0};
        std::unique_ptr<IMove> move{MoveFactory::CreateNone()};
        ValueType valueType{ValueType::VALUE_TYPE_NONE};

        retrieveStructure() = default;

        retrieveStructure(const bool found,
                          const Value value,
                          const Depth depth,
                          const IMove &move,
                          const ValueType valueType)
            : found(found)
            , value(value)
            , depth(depth)
            , move(move.Clone())
            , valueType(valueType)
        {}

        retrieveStructure(const retrieveStructure &other)
            : found(other.found)
            , value(other.value)
            , depth(other.depth)
            , move(other.move->Clone())
            , valueType(other.valueType)
        {}

        retrieveStructure &operator=(const retrieveStructure &other)
        {
            found = other.found;
            value = other.value;
            depth = other.depth;
            move = other.move->Clone();
            valueType = other.valueType;
            return *this;
        }
    };

    virtual ~ITranspositionTable() = default;

    /// TranspositionTable::set_size sets the size of the transposition table,
    /// measured in megabytes.
    virtual void set_size(const std::size_t mbSize) = 0;

    /// TranspositionTable::clear overwrites the entire transposition table
    /// with zeroes.  It is called whenever the table is resized, or when the
    /// user asks the program to clear the table (from the UCI interface).
    /// Perhaps we should also clear it when the "ucinewgame" command is recieved?
    virtual void clear() = 0;

    /// TranspositionTable::store writes a new entry containing a position,
    /// a value, a value type, a search depth, and a best move to the
    /// transposition table.  The transposition table is organized in clusters
    /// of four TTEntry objects, and when a new entry is written, it replaces
    /// the least valuable of the four entries in a cluster.  A TTEntry t1 is
    /// considered to be more valuable than a TTEntry t2 if t1 is from the
    /// current search and t2 is from a previous search, or if the depth of t1
    /// is bigger than the depth of t2.
    virtual void store(
        const IPosition &pos, const Value v, const Depth d, const IMove &m, const ValueType type)
        = 0;

    virtual void update_value(const IPosition &pos,
                              const Value v,
                              const Depth d,
                              const ValueType type)
        = 0;

    /// TranspositionTable::retrieve looks up the current position in the
    /// transposition table, and extracts the value, value type, depth and
    /// best move if the position is found.  The return value is true if
    /// the position is found, and false if it isn't.
    virtual retrieveStructure retrieve(const IPosition &pos) const = 0;

    /// TranspositionTable::new_search() is called at the beginning of every new
    /// search.  It increments the "generation" variable, which is used to
    /// distinguish transposition table entries from previous searches from
    /// entries from the current search.
    virtual void new_search() = 0;

    /// TranspositionTable::insert_pv() is called at the end of a search
    /// iteration, and inserts the PV back into the PV.  This makes sure the
    /// old PV moves are searched first, even if the old TT entries have been
    /// overwritten.
    virtual void insert_pv(const IPosition &pos, const MoveList &pv) = 0;

    /// TranspositionTable::full() returns the permill of all transposition table
    /// entries which have received at least one write during the current search.
    /// It is used to display the "info hashfull ..." information in UCI.
    virtual std::size_t full() const = 0;
};

} // namespace Glaurung

#endif // ITRANSPOSITIONTABLE_H
