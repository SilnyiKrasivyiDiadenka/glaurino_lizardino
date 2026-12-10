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

#include "tt.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>

namespace Glaurung {

////
//// Functions
////

/// Constructor

TranspositionTable::TranspositionTable(unsigned mbSize)
{
    size = 0;
    generation = 0;
    writes = 0;
    entries = 0;
    this->set_size(mbSize);
}

/// Destructor

TranspositionTable::~TranspositionTable()
{
    delete[] entries;
}

/// TranspositionTable::set_size sets the size of the transposition table,
/// measured in megabytes.

void TranspositionTable::set_size(unsigned mbSize)
{
    unsigned newSize;

    assert(mbSize >= 4 && mbSize <= 1024);

    for (newSize = 1024; newSize * 4 * (sizeof(TTEntry)) <= (mbSize << 20); newSize *= 2)
        ;
    newSize /= 2;

    if (newSize != size) {
        size = newSize;
        delete[] entries;
        entries = new TTEntry[size * 4];
        if (entries == NULL) {
            std::cerr << "Failed to allocate " << mbSize << " MB for transposition table."
                      << std::endl;
            exit(EXIT_FAILURE);
        }
        this->clear();
    }
}

/// TranspositionTable::clear overwrites the entire transposition table
/// with zeroes.  It is called whenever the table is resized, or when the
/// user asks the program to clear the table (from the UCI interface).
/// Perhaps we should also clear it when the "ucinewgame" command is recieved?

void TranspositionTable::clear()
{
    std::memset(entries, 0, size * 4 * sizeof(TTEntry));
}

/// TranspositionTable::store writes a new entry containing a position,
/// a value, a value type, a search depth, and a best move to the
/// transposition table.  The transposition table is organized in clusters
/// of four TTEntry objects, and when a new entry is written, it replaces
/// the least valuable of the four entries in a cluster.  A TTEntry t1 is
/// considered to be more valuable than a TTEntry t2 if t1 is from the
/// current search and t2 is from a previous search, or if the depth of t1
/// is bigger than the depth of t2.

void TranspositionTable::store(const Position &pos, Value v, Depth d, const IMove &m, ValueType type)
{
    TTEntry *tte, *replace;

    auto mTmp{m.Clone()};

    const auto posHash{posHasher_->ComputeHash(pos)};

    tte = replace = entries + int(posHash & (size - 1)) * 4;
    for (int i = 0; i < 4; i++) {
        if ((tte + i)->key() == posHash) {
            if (mTmp->IsNone()) {
                mTmp = (tte + i)->move();
            }
            *(tte + i) = TTEntry(posHash, v, type, d, m, generation);
            return;
        }
        if (replace->generation() == generation) {
            if ((tte + i)->generation() != generation || (tte + i)->depth() < replace->depth()) {
                replace = tte + i;
            }
        } else if ((tte + i)->generation() != generation && (tte + i)->depth() < replace->depth()) {
            replace = tte + i;
        }
    }
    *replace = TTEntry(posHash, v, type, d, *mTmp, generation);
    writes++;
}

/// TranspositionTable::retrieve looks up the current position in the
/// transposition table, and extracts the value, value type, depth and
/// best move if the position is found.  The return value is true if
/// the position is found, and false if it isn't.

TranspositionTable::retrieveStructure TranspositionTable::retrieve(const Position &pos) const
{
    TTEntry *tte;
    retrieveStructure result{.found = false};

    const auto posHash{posHasher_->ComputeHash(pos)};

    tte = entries + int(posHash & (size - 1)) * 4;
    for (int i = 0; i < 4 && !result.found; i++) {
        if ((tte + i)->key() == posHash) {
            tte = tte + i;
            result.found = true;
        }
    }
    if (!result.found) {
        return result;
    }

    result.value = tte->value();
    result.valueType = tte->type();
    result.depth = tte->depth();
    result.move = tte->move();

    return result;
}

/// TranspositionTable::new_search() is called at the beginning of every new
/// search.  It increments the "generation" variable, which is used to
/// distinguish transposition table entries from previous searches from
/// entries from the current search.

void TranspositionTable::new_search()
{
    generation++;
    writes = 0;
}

/// TranspositionTable::insert_pv() is called at the end of a search
/// iteration, and inserts the PV back into the PV.  This makes sure the
/// old PV moves are searched first, even if the old TT entries have been
/// overwritten.

void TranspositionTable::insert_pv(const Position &pos, const MoveList &pv)
{
    auto p = pos.clone();
    for (const auto &move : pv) {
        store(*p.get(), VALUE_NONE, Depth(0), *move, VALUE_TYPE_NONE);
        p->do_move(*move);
    }
}

/// TranspositionTable::full() returns the permill of all transposition table
/// entries which have received at least one write during the current search.
/// It is used to display the "info hashfull ..." information in UCI.

int TranspositionTable::full()
{
    double N = double(size) * 4.0;
    return int(1000 * (1 - exp(writes * log(1.0 - 1.0 / N))));
}

/// Constructors

TTEntry::TTEntry() {}

TTEntry::TTEntry(Key k, Value v, ValueType t, Depth d, const IMove &m, int generation)
{
    key_ = k;
    data = MoveToUint(m) | (t << 20) | (generation << 23);
    value_ = v;
    depth_ = int16_t(d);
}

std::uint32_t TTEntry::MoveToUint(const IMove &m)
{
    std::uint32_t result = (m.SquareTo() & 0b0011'1111) | ((m.SquareFrom() & 0b0011'1111) << 6)
                           | ((m.PromotionPieceType() & 0b0111) << 12)
                           | ((m.IsEp() & 0b0001) << 15)
                           | ((m.IsCastle() & 0b0001) << 16);
    return result;
}

/// Functions for extracting data from TTEntry objects.

Key TTEntry::key() const
{
    return key_;
}

Depth TTEntry::depth() const
{
    return Depth(depth_);
}

std::unique_ptr<IMove> TTEntry::move() const
{
    auto squareTo = static_cast<Square>(data & 0b0000'0000'0000'0011'1111);
    auto squareFrom = static_cast<Square>((data & 0b0000'0000'1111'1100'0000) >> 6);
    auto promotionPieceType = static_cast<PieceType>((data & 0b0000'0111'0000'0000'0000) >> 12);
    auto isEp = static_cast<bool>((data & 0b0000'1000'0000'0000'0000) >> 15);
    auto isCastle = static_cast<bool>((data & 0b0001'0000'0000'0000'0000) >> 16);

    if (promotionPieceType != 0) {
        return MoveFactory::CreatePromotion(squareFrom, squareTo, promotionPieceType);
    } else if (isEp) {
        return MoveFactory::CreateEp(squareFrom, squareTo);
    } else if (isCastle) {
        return MoveFactory::CreateCastle(squareFrom, squareTo);
    } else {
        return MoveFactory::Create(squareFrom, squareTo);
    }
}

Value TTEntry::value() const
{
    return Value(value_);
}

ValueType TTEntry::type() const
{
    return ValueType((data >> 20) & 3);
}

int TTEntry::generation() const
{
    return (data >> 23);
}

} // namespace Glaurung
