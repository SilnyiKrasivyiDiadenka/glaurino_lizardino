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

#if !defined(TT_H_INCLUDED)
#define TT_H_INCLUDED

////
//// Includes
////

#include "depth.h"
#include "glaurino_lizardino/move/movefactory.h"
#include "glaurino_lizardino/positionhash/positionhashfactory.h"
#include "position.h"
#include "value.h"

namespace Glaurung {

////
//// Types
////

/// The TTEntry class is the class of transposition table entries.

class TTEntry
{
public:
    TTEntry();
    TTEntry(Key k, Value v, ValueType t, Depth d, const IMove &m, int generation);
    Key key() const;
    Depth depth() const;
    std::unique_ptr<IMove> move() const;
    Value value() const;
    ValueType type() const;
    int generation() const;

private:
    Key key_;
    std::uint32_t data;
    int16_t value_;
    int16_t depth_;

    std::uint32_t MoveToUint(const IMove &m);
};

/// The transposition table class.  This is basically just a huge array
/// containing TTEntry objects, and a few methods for writing new entries
/// and reading new ones.

class TranspositionTable
{
public:
    struct retrieveStructure
    {
        bool found{false};
        Value value{VALUE_NONE};
        Depth depth{0};
        std::unique_ptr<IMove> move{MoveFactory::CreateNone()};
        ValueType valueType{VALUE_TYPE_NONE};
    };

    TranspositionTable(unsigned mbSize);
    ~TranspositionTable();
    void set_size(unsigned mbSize);
    void clear();
    void store(const Position &pos, Value v, Depth d, const IMove &m, ValueType type);
    retrieveStructure retrieve(const Position &pos) const;
    void new_search();
    void insert_pv(const Position &pos, const MoveList &pv);
    int full();

private:
    unsigned size;
    int writes;
    TTEntry *entries;
    uint8_t generation;
    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};
};

////
//// Constants and variables
////

// Default transposition table size, in megabytes:
const int TTDefaultSize = 32;

} // namespace Glaurung

#endif // !defined(TT_H_INCLUDED)
