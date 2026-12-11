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

#ifndef TRANSPOSITIONTABLE_HPP
#define TRANSPOSITIONTABLE_HPP

#include "../../positionhash/positionhashfactory.h"
#include "../itranspositiontable.h"
#include <cmath>
#include <cstring>
#include <iostream>

namespace Glaurung {

/// The TTEntry class is the class of transposition table entries.
class TTEntry
{
    friend class TranspositionTable;

public:
    virtual ~TTEntry() = default;

    IPositionHash::Hash key() const { return key_; }

    Depth depth() const { return Depth(depth_); }

    std::unique_ptr<IMove> move() const { return MoveFromUint(data_); }

    Value value() const { return static_cast<Value>(value_); }

    ValueType type() const { return static_cast<ValueType>((data_ >> 20) & 3); }

    std::uint8_t generation() const { return (data_ >> 23); }

private:
    IPositionHash::Hash key_{0};
    std::uint32_t data_{0};
    std::int16_t value_{0};
    std::int16_t depth_{0};

    TTEntry() = default;

    TTEntry(const IPositionHash::Hash k,
            const Value v,
            const ValueType t,
            const Depth d,
            const IMove &m,
            const std::uint8_t generation)
    {
        key_ = k;
        data_ = MoveToUint(m) | (t << 20) | (generation << 23);
        value_ = v;
        depth_ = static_cast<std::int16_t>(d);
    }

    std::uint32_t MoveToUint(const IMove &m) const
    {
        std::uint32_t result = (m.SquareTo() & 0b0011'1111) | ((m.SquareFrom() & 0b0011'1111) << 6)
                               | ((m.PromotionPieceType() & 0b0111) << 12)
                               | ((m.IsEp() & 0b0001) << 15) | ((m.IsCastle() & 0b0001) << 16);
        return result;
    }

    std::unique_ptr<IMove> MoveFromUint(const std::uint32_t mVal) const
    {
        auto squareTo = static_cast<Square>(mVal & 0b0000'0000'0000'0011'1111);
        auto squareFrom = static_cast<Square>((mVal & 0b0000'0000'1111'1100'0000) >> 6);
        auto promotionPieceType = static_cast<PieceType>((mVal & 0b0000'0111'0000'0000'0000) >> 12);
        auto isEp = static_cast<bool>((mVal & 0b0000'1000'0000'0000'0000) >> 15);
        auto isCastle = static_cast<bool>((mVal & 0b0001'0000'0000'0000'0000) >> 16);

        if (squareTo == squareFrom) {
            return MoveFactory::CreateNone();
        } else if (promotionPieceType != 0) {
            return MoveFactory::CreatePromotion(squareFrom, squareTo, promotionPieceType);
        } else if (isEp) {
            return MoveFactory::CreateEp(squareFrom, squareTo);
        } else if (isCastle) {
            return MoveFactory::CreateCastle(squareFrom, squareTo);
        } else {
            return MoveFactory::Create(squareFrom, squareTo);
        }
    }
};

/// The transposition table class.  This is basically just a huge array
/// containing TTEntry objects, and a few methods for writing new entries
/// and reading new ones.
class TranspositionTable final : public ITranspositionTable
{
public:
    virtual ~TranspositionTable() { delete[] entries; }

    void set_size(const std::size_t mbSize) override
    {
        assert(mbSize >= 4 && mbSize <= 1024);

        const std::size_t newSize{
            std::bit_ceil((mbSize * 1024 * 1024) / (clusterSize_ * (sizeof(TTEntry)))) / 2};

        if (newSize != size) {
            size = newSize;
            delete[] entries;
            entries = new TTEntry[size * clusterSize_];
            if (entries == NULL) {
                std::cerr << "Failed to allocate " << mbSize << " MB for transposition table."
                          << std::endl;
                exit(EXIT_FAILURE);
            }
            this->clear();
        }
    }

    void clear() override
    {
        std::memset(static_cast<void *>(entries), 0, size * clusterSize_ * sizeof(TTEntry));
    }

    void store(const Position &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {
        TTEntry *tte, *replace;

        const auto posHash{posHasher_->ComputeHash(pos)};

        tte = replace = entries + int(posHash & (size - 1)) * clusterSize_;
        for (int i = 0; i < clusterSize_; i++) {
            if ((tte + i)->key() == posHash) {
                if (m.IsNone()) {
                    *(tte + i) = TTEntry(posHash, v, type, d, *((tte + i)->move()), generation);
                } else {
                    *(tte + i) = TTEntry(posHash, v, type, d, m, generation);
                }
                return;
            }
            if (replace->generation() == generation) {
                if ((tte + i)->generation() != generation || (tte + i)->depth() < replace->depth()) {
                    replace = tte + i;
                }
            } else if ((tte + i)->generation() != generation
                       && (tte + i)->depth() < replace->depth()) {
                replace = tte + i;
            }
        }
        *replace = TTEntry(posHash, v, type, d, m, generation);
        writes++;
    }

    TranspositionTable::retrieveStructure retrieve(const Position &pos) override
    {
        TTEntry *tte;
        retrieveStructure result{};
        result.found = false;

        const auto posHash{posHasher_->ComputeHash(pos)};

        tte = entries + int(posHash & (size - 1)) * clusterSize_;
        for (int i = 0; i < clusterSize_ && !result.found; i++) {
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

    void new_search() override
    {
        generation++;
        writes = 0;
    }

    void insert_pv(const Position &pos, const MoveList &pv) override
    {
        auto p = pos.clone();
        for (const auto &nextMove : pv) {
            if (!nextMove->IsNone()) {
                store(*p.get(), VALUE_NONE, Depth(0), *nextMove, VALUE_TYPE_NONE);
            }
            p->do_move(*nextMove);
        }
    }

    std::size_t full() override
    {
        double N = double(size) * clusterSize_;
        return static_cast<std::size_t>(1000.0 * (1.0 - std::exp(writes * std::log(1.0 - 1.0 / N))));
    }

private:
    static constexpr std::size_t clusterSize_{4};

    std::size_t size{0};
    std::size_t writes{0};
    TTEntry *entries{nullptr};
    std::uint8_t generation{0};
    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};

    TranspositionTable() = delete;

    TranspositionTable(std::size_t mbSize)
    {
        size = 0;
        generation = 0;
        writes = 0;
        entries = 0;
        set_size(mbSize);
    }

    friend class TranspositionTableFactory;
};

} // namespace Glaurung

#endif // TRANSPOSITIONTABLE_HPP
