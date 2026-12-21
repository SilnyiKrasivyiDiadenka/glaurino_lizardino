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
#include "ttentry/ttentryfactory.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace Glaurung {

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

    void store(const IPosition &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {
        assert(!m.IsNull());
        assert(!m.IsNone());

        const auto posHash{posHasher_->ComputeHash(pos)};
        auto &ttCluster = entries_[HashToIndex(posHash)];

        ITTEntry::packedData *replaceEntryPacked = &ttCluster[0];
        auto replaceEntry = ttEntryHandler_->Unpack(*replaceEntryPacked);
        for (auto &ttClusterEntryPacked : ttCluster) {
            const auto ttClusterEntry{ttEntryHandler_->Unpack(ttClusterEntryPacked)};
            if (ttClusterEntry.key == posHash) {
                ttClusterEntryPacked = ttEntryHandler_->Pack(posHash, v, type, d, m, generation_);
                return;
            }
            if (replaceEntry.generation == generation_) {
                if ((ttClusterEntry.generation != generation_)
                    || (ttClusterEntry.depth < replaceEntry.depth)) {
                    replaceEntryPacked = &ttClusterEntryPacked;
                    replaceEntry = ttClusterEntry;
                }
            } else if ((ttClusterEntry.generation != generation_)
                       && (ttClusterEntry.depth < replaceEntry.depth)) {
                replaceEntryPacked = &ttClusterEntryPacked;
                replaceEntry = ttClusterEntry;
            }
        }
        *replaceEntryPacked = ttEntryHandler_->Pack(posHash, v, type, d, m, generation_);
        writes_++;
    }

    void update_value(const IPosition &pos,
                      const Value v,
                      const Depth d,
                      const ValueType type) override
    {
        const auto posHash{posHasher_->ComputeHash(pos)};
        auto &ttCluster = entries_[HashToIndex(posHash)];

        for (auto &ttClusterEntryPacked : ttCluster) {
            auto ttClusterEntry{ttEntryHandler_->Unpack(ttClusterEntryPacked)};
            if (ttClusterEntry.key == posHash) {
                ttClusterEntry.value = v;
                ttClusterEntry.depth = d;
                ttClusterEntry.valueType = type;
                ttClusterEntry.generation = generation_;
                ttClusterEntryPacked = ttEntryHandler_->Pack(ttClusterEntry);
                return;
            }
        }
        writes_++;
    }

    TranspositionTable::retrieveStructure retrieve(const IPosition &pos) const override
    {
        const auto posHash{posHasher_->ComputeHash(pos)};

        for (const auto &ttClusterEntryPacked : entries_.at(HashToIndex(posHash))) {
            const auto ttClusterEntry{ttEntryHandler_->Unpack(ttClusterEntryPacked)};
            if (ttClusterEntry.key == posHash) {
                return retrieveStructure(true,
                                         ttClusterEntry.value,
                                         ttClusterEntry.depth,
                                         *(ttEntryHandler_->MoveUnpack(ttClusterEntry.movePacked)),
                                         ttClusterEntry.valueType);
            }
        }

        return {};
    }

    void new_search() override
    {
        assert(generation_ < std::numeric_limits<std::uint16_t>::max());
        generation_++;
        writes_ = 0;
    }

    void insert_pv(const IPosition &pos, const MoveList &pv) override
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

    typedef std::array<ITTEntry::packedData, clusterSize_> TTCluster;

    std::size_t size_{0};
    std::uint64_t writes_{0};
    std::vector<TTCluster> entries_{};
    std::uint16_t generation_{0};
    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};
    std::unique_ptr<ITTEntry> ttEntryHandler_{TTEntryFactory::Create(TTEntryFactory::IMPL::CSUM)};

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
