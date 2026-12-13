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
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

namespace Glaurung {

/// The TTEntry class is the class of transposition table entries.
class TTEntry
{
    friend class TranspositionTable;
    friend class TranspositionTableSafer;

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
        data_ = MoveToUint(m) | (std::to_underlying(t) << 20) | (generation << 23);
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
    friend class TranspositionTableFactory;

public:
    virtual ~TranspositionTable() = default;

    void set_size(const std::size_t mbSize) override
    {
        assert(mbSize >= 4);

        const std::size_t newSize{[&mbSize]() {
            const std::uint64_t sizeBytes{mbSize * 1024 * 1024};
            const std::uint64_t sizePerVectorItem{sizeof(TTCluster)};
            return std::bit_floor(
                static_cast<std::size_t>(sizeBytes / sizePerVectorItem)); //must be power of 2
        }()};

        if (newSize != size_) {
            size_ = newSize;
            entries_.resize(newSize, {});
            if (entries_.size() != newSize) {
                std::cerr << "Failed to allocate " << mbSize << " MB for transposition table."
                          << std::endl;
                std::abort();
            }
        }
    }

    void clear() override
    {
        std::ranges::for_each(entries_ | std::views::join, [](auto &it) { it = {}; });
    }

    void store(const Position &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {
        assert(!m.IsNull());
        assert(!m.IsNone());

        const auto posHash{posHasher_->ComputeHash(pos)};
        auto &ttCluster = entries_[HashToIndex(posHash)];

        TTEntry *replace = &ttCluster[0];
        for (auto &ttClusterEntry : ttCluster) {
            if (ttClusterEntry.key() == posHash) {
                ttClusterEntry = TTEntry(posHash, v, type, d, m, generation_);
                return;
            }
            if (replace->generation() == generation_) {
                if ((ttClusterEntry.generation() != generation_)
                    || (ttClusterEntry.depth() < replace->depth())) {
                    replace = &ttClusterEntry;
                }
            } else if ((ttClusterEntry.generation() != generation_)
                       && (ttClusterEntry.depth() < replace->depth())) {
                replace = &ttClusterEntry;
            }
        }
        *replace = TTEntry(posHash, v, type, d, m, generation_);
        writes_++;
    }

    void update_value(const Position &pos,
                      const Value v,
                      const Depth d,
                      const ValueType type) override
    {
        const auto posHash{posHasher_->ComputeHash(pos)};
        auto &ttCluster = entries_[HashToIndex(posHash)];

        for (auto &ttClusterEntry : ttCluster) {
            if (ttClusterEntry.key() == posHash) {
                ttClusterEntry = TTEntry(posHash, v, type, d, *(ttClusterEntry.move()), generation_);
                return;
            }
        }
        writes_++;
    }

    TranspositionTable::retrieveStructure retrieve(const Position &pos) const override
    {
        const auto posHash{posHasher_->ComputeHash(pos)};

        for (const auto &ttClusterEntry : entries_.at(HashToIndex(posHash))) {
            if (ttClusterEntry.key() == posHash) {
                return retrieveStructure(true,
                                         ttClusterEntry.value(),
                                         ttClusterEntry.depth(),
                                         *ttClusterEntry.move(),
                                         ttClusterEntry.type());
            }
        }

        return retrieveStructure();
    }

    void new_search() override
    {
        generation_++;
        writes_ = 0;
    }

    void insert_pv(const Position &pos, const MoveList &pv) override
    {
        auto p = pos.clone();
        for (const auto &nextMove : pv) {
            assert(!nextMove->IsNone());
            assert(!nextMove->IsNull());
            store(*p, VALUE_NONE, Depth(0), *nextMove, ValueType::VALUE_TYPE_NONE);
            p->do_move(*nextMove);
        }
    }

    std::size_t full() const override
    {
        const double N{1.0 * size_ * clusterSize_};
        return static_cast<std::size_t>(1000.0
                                        * (1.0 - std::exp(writes_ * std::log(1.0 - 1.0 / N))));
    }

private:
    static constexpr std::size_t clusterSize_{4};

    typedef std::array<TTEntry, clusterSize_> TTCluster;

    std::size_t size_{0};
    std::uint64_t writes_{0};
    std::vector<TTCluster> entries_{};
    std::uint8_t generation_{0};
    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};

    TranspositionTable() = delete;

    TranspositionTable(std::size_t mbSize) { set_size(mbSize); }

    std::size_t HashToIndex(const IPositionHash::Hash hash) const
    {
        assert(size_ == std::bit_ceil(size_));
        const auto indexBitMask = size_ - 1;
        return static_cast<std::size_t>(hash & indexBitMask);
    }
};

} // namespace Glaurung

#endif // TRANSPOSITIONTABLE_HPP
